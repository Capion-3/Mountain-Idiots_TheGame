#include "items.h"
#include "sprites.h"  // pixel art (Josefine)
#include "font.h"  // the game's pixel font (Josefine)

#include <cmath>

#include "config.h"
#include "raymath.h"

static constexpr float DEG = PI / 180.0f;

Items MakeItems(const Level& level) {
    Items items;
    for (Vector2 p : level.bowSpawns) items.spawns.push_back({ p, ItemKind::Bow });
    for (Vector2 p : level.whipSpawns) items.spawns.push_back({ p, ItemKind::Whip });
    return items;
}

static int MaxUses(ItemKind kind) { return kind == ItemKind::Bow ? cfg::BOW_ARROWS : cfg::WHIP_USES; }

// Direction `degrees` above horizontal, toward where the player faces.
static Vector2 Aim(const Player& p, float degrees) {
    return { p.facing * cosf(degrees * DEG), -sinf(degrees * DEG) };
}

static float BowAngle(const Player& p) {
    float t = fminf(p.aimTime / cfg::BOW_AIM_TIME, 1.0f);
    return cfg::BOW_MIN_ANGLE + t * (cfg::BOW_MAX_ANGLE - cfg::BOW_MIN_ANGLE);
}

// March along a ray until it hits rock. Returns the last open point before
// the rock, or false if nothing within `range`.
static bool RayToRock(const Level& level, Vector2 from, Vector2 dir, float range, Vector2* hit) {
    Vector2 prev = from;
    for (float d = 4.0f; d <= range; d += 4.0f) {
        Vector2 p = Vector2Add(from, Vector2Scale(dir, d));
        if (IsSolidAt(level, p)) {
            *hit = prev;
            return true;
        }
        prev = p;
    }
    return false;
}

static void StartSwing(Player& p, Vector2 anchor, bool fromWhip) {
    p.swinging = true;
    p.swingFromWhip = fromWhip;
    p.swingAnchor = anchor;
    p.swingLength = fmaxf(Vector2Distance(p.body.pos, anchor), 30.0f);
}

static void UseUp(Player& p) {
    p.itemUses--;
    if (p.itemUses <= 0 && !p.swinging) p.item = ItemKind::None;
}

static void ShootArrow(Items& items, Player& p) {
    Vector2 dir = Aim(p, BowAngle(p));
    Arrow a;
    a.pos = Vector2Add(p.body.pos, Vector2Scale(dir, cfg::PLAYER_SIZE * 0.6f));
    a.vel = Vector2Scale(dir, cfg::ARROW_SPEED);
    a.z = p.body.z;
    a.angle = atan2f(dir.y, dir.x);
    a.sway = (float)GetRandomValue(0, 628) / 100.0f;
    items.arrows.push_back(a);
    UseUp(p);
}

static void CrackWhip(Items& items, int who, Player& me, Player& other, std::vector<Kaboomer>& kaboomers,
                      const Level& level) {
    WhipLash& lash = items.lash[who];
    lash.time = 0.18f;
    UseUp(me);

    // A Kaboomer in front of you, at about your height: knocked away.
    for (Kaboomer& k : kaboomers) {
        if (k.state == KaboomerState::Exploded) continue;
        float dx = k.pos.x - me.body.pos.x;
        if (dx * me.facing > 0.0f && fabsf(dx) < cfg::WHIP_RANGE && fabsf(k.pos.y - me.body.pos.y) < 60.0f && NearInDepth(k.z, me.body.z)) {
            k.vel = { me.facing * cfg::WHIP_KNOCKBACK, -250.0f };
            lash.tip = k.pos;
            return;
        }
    }

    // Your partner in the air (falling, dangling) in front of you: pulled to you.
    float partnerDist = Vector2Distance(me.body.pos, other.body.pos);
    bool partnerAirborne = !other.contacts.ground && !other.gripping && !other.swinging;
    bool partnerInFront = (other.body.pos.x - me.body.pos.x) * me.facing >= 0.0f;
    if (partnerAirborne && partnerInFront && partnerDist < cfg::WHIP_RANGE && partnerDist > cfg::INTERACT_REACH) {
        Vector2 toMe = Vector2Normalize(Vector2Subtract(me.body.pos, other.body.pos));
        other.body.vel = Vector2Add(Vector2Scale(toMe, cfg::WHIP_PULL), { 0.0f, -150.0f });
        lash.tip = other.body.pos;
        return;
    }

    // Otherwise: hook the nearest rock up ahead, preferring about 55 degrees.
    static const float angles[] = { 55.0f, 45.0f, 65.0f, 35.0f, 75.0f, 90.0f, 25.0f };
    for (float a : angles) {
        Vector2 hook;
        if (RayToRock(level, me.body.pos, Aim(me, a), cfg::WHIP_RANGE, &hook)) {
            StartSwing(me, hook, true);
            me.gripping = false;
            lash.tip = hook;
            return;
        }
    }
    lash.tip = Vector2Add(me.body.pos, Vector2Scale(Aim(me, 55.0f), cfg::WHIP_RANGE));  // missed
}

static float DistToSegment(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float t = Clamp(Vector2DotProduct(Vector2Subtract(p, a), ab) / Vector2DotProduct(ab, ab), 0.0f, 1.0f);
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(ab, t)));
}

static bool Holds(const Player& p, const Arrow& a) {
    return p.swinging && !p.swingFromWhip && Vector2Distance(p.swingAnchor, a.pos) < 0.5f;
}

// The x range of the platform an arrow stuck in a wall makes.
static void PlatformSpan(const Arrow& a, float* x0, float* x1) {
    *x0 = a.wallSide > 0 ? a.pos.x - ARROW_PLATFORM_LENGTH : a.pos.x;
    *x1 = a.wallSide > 0 ? a.pos.x : a.pos.x + ARROW_PLATFORM_LENGTH;
}

void CollideArrowPlatforms(Player& p, const Items& items) {
    if (p.body.invMass <= 0.0f) return;
    const float half = PlayerSize(p) * 0.5f;
    float feet = p.body.pos.y + half;
    float prevFeet = p.body.prev.y + half;
    for (const Arrow& a : items.arrows) {
        if (a.where != ArrowStuck::Wall || !NearInDepth(a.z, p.body.z)) continue;
        float x0, x1;
        PlatformSpan(a, &x0, &x1);
        bool over = p.body.pos.x + half > x0 && p.body.pos.x - half < x1;
        // One-way: only when coming down onto it from above.
        if (over && prevFeet <= a.pos.y + 0.5f && feet > a.pos.y) {
            p.body.pos.y = a.pos.y - half;
            p.contacts.ground = true;
        }
    }
}

static bool AnyoneHolds(const PlayerList& ps, const Arrow& a) {
    for (int i = 0; i < ps.count; i++)
        if (Holds(ps[i], a)) return true;
    return false;
}

static void UpdateArrows(Items& items, const PlayerList& ps, std::vector<Kaboomer>& kaboomers,
                         const Level& level, float dt) {
    const float bottom = level.height * TILE + 400.0f;
    for (size_t i = 0; i < items.arrows.size();) {
        Arrow& a = items.arrows[i];
        bool remove = false;
        if (!a.stuck) {
            a.vel.y += cfg::ARROW_GRAVITY * dt;
            Vector2 move = Vector2Scale(a.vel, dt);
            float len = Vector2Length(move);
            Vector2 dir = Vector2Scale(move, 1.0f / len);
            a.angle = atan2f(dir.y, dir.x);
            // Move in small steps so it can't skip through a thin wall or a Kaboomer.
            for (float d = 0.0f; d < len && !a.stuck && !remove; d += 4.0f) {
                Vector2 next = Vector2Add(a.pos, Vector2Scale(dir, fminf(4.0f, len - d)));
                if (IsSolidAt(level, next)) {
                    a.stuck = true;  // stays at the last open point
                    // What did it hit? A wall to the side becomes a platform,
                    // a ceiling gets a rope, the floor is just an arrow.
                    Vector2 side = { a.pos.x + (dir.x > 0.0f ? 5.0f : -5.0f), a.pos.y };
                    Vector2 vert = { a.pos.x, a.pos.y + (dir.y > 0.0f ? 5.0f : -5.0f) };
                    if (fabsf(dir.x) > 0.2f && IsSolidAt(level, side)) {
                        a.where = ArrowStuck::Wall;
                        a.wallSide = dir.x > 0.0f ? 1 : -1;
                        a.angle = dir.x > 0.0f ? 0.0f : PI;  // sticks straight out
                    } else if (IsSolidAt(level, vert) && dir.y > 0.0f) {
                        a.where = ArrowStuck::Floor;
                    } else {
                        a.where = ArrowStuck::Ceiling;
                    }
                    break;
                }
                a.pos = next;
                for (Kaboomer& k : kaboomers) {
                    if (k.state == KaboomerState::Exploded) continue;
                    if (Vector2Distance(a.pos, k.pos) < cfg::KABOOMER_SIZE * 0.5f + 6.0f && NearInDepth(a.z, k.z)) {
                        IgniteKaboomer(k);
                        remove = true;
                        break;
                    }
                }
            }
            if (a.pos.y > bottom || a.pos.x < -2000.0f || a.pos.x > level.width * TILE + 2000.0f) remove = true;
        }
        if (remove) items.arrows.erase(items.arrows.begin() + (long)i);
        else i++;
    }

    // Too many stuck arrows: the oldest one nobody is hanging on goes away.
    int stuck = 0;
    for (const Arrow& a : items.arrows) stuck += a.stuck ? 1 : 0;
    for (size_t i = 0; i < items.arrows.size() && stuck > cfg::MAX_ARROWS;) {
        const Arrow& a = items.arrows[i];
        if (a.stuck && !AnyoneHolds(ps, a)) {
            items.arrows.erase(items.arrows.begin() + (long)i);
            stuck--;
        } else {
            i++;
        }
    }
}

// Who the whip can pull: the nearest airborne player in front of me, else just the nearest.
static Player& WhipPartner(const PlayerList& ps, int me) {
    const Player& m = ps[me];
    int best = -1, nearest = -1;
    for (int j = 0; j < ps.count; j++) {
        if (j == me) continue;
        const Player& o = ps[j];
        float d = Vector2Distance(m.body.pos, o.body.pos);
        if (nearest < 0 || d < Vector2Distance(m.body.pos, ps[nearest].body.pos)) nearest = j;
        bool candidate = !o.contacts.ground && !o.gripping && !o.swinging && (o.body.pos.x - m.body.pos.x) * m.facing >= 0.0f;
        if (candidate && (best < 0 || d < Vector2Distance(m.body.pos, ps[best].body.pos))) best = j;
    }
    return ps[best >= 0 ? best : nearest];
}

void UpdateItems(Items& items, const PlayerList& ps, std::vector<Kaboomer>& kaboomers,
                 const Level& level, float dt) {
    for (ItemSpawn& s : items.spawns) s.regrow = fmaxf(s.regrow - dt, 0.0f);
    for (WhipLash& l : items.lash) l.time = fmaxf(l.time - dt, 0.0f);

    for (int i = 0; i < ps.count; i++) {
        Player& me = ps[i];
        Player& other = WhipPartner(ps, i);

        // Pick up: hands empty, or the same kind and not full.
        for (ItemSpawn& s : items.spawns) {
            if (s.regrow > 0.0f || Vector2Distance(me.body.pos, s.pos) > 30.0f) continue;
            bool canTake = me.item == ItemKind::None || (me.item == s.kind && me.itemUses < MaxUses(s.kind));
            if (!canTake) continue;
            me.item = s.kind;
            me.itemUses = MaxUses(s.kind);
            s.regrow = cfg::ITEM_RESPAWN_TIME;
        }

        // Use the item.
        bool pressed = me.usePending;
        me.usePending = false;
        if (me.item == ItemKind::Bow) {
            if (pressed) { me.aiming = true; me.aimTime = 0.0f; }
            if (me.aiming) {
                me.aimTime += dt;
                if (!me.input.useHeld) {  // released: shoot
                    me.aiming = false;
                    ShootArrow(items, me);
                }
            }
        } else {
            me.aiming = false;
            if (me.item == ItemKind::Whip && pressed && !me.swinging) CrackWhip(items, i, me, other, kaboomers, level);
        }

        // Grab a rope hanging from a stuck arrow.
        if (me.input.gripHeld && !me.gripping && !me.swinging && me.regripCooldown <= 0.0f) {
            for (const Arrow& a : items.arrows) {
                if (a.where != ArrowStuck::Ceiling) continue;
                Vector2 ropeEnd = { a.pos.x, a.pos.y + cfg::ROPE_LENGTH };
                if (DistToSegment(me.body.pos, a.pos, ropeEnd) < cfg::ROPE_GRAB_REACH && NearInDepth(me.body.z, a.z)) {
                    StartSwing(me, a.pos, false);
                    break;
                }
            }
        }

        // Let go: rope when you release grip, whip when you release use.
        if (me.swinging) {
            bool holding = me.swingFromWhip ? me.input.useHeld : me.input.gripHeld;
            if (!holding) {
                me.swinging = false;
                if (me.itemUses <= 0) me.item = ItemKind::None;
            }
        }
    }

    UpdateArrows(items, ps, kaboomers, level, dt);
}

void SolveSwing(Player& p) {
    if (!p.swinging || p.body.invMass <= 0.0f) return;
    Vector2 d = Vector2Subtract(p.body.pos, p.swingAnchor);
    float len = Vector2Length(d);
    if (len <= p.swingLength || len < 1e-4f) return;  // a rope only pulls, never pushes
    p.body.pos = Vector2Add(p.swingAnchor, Vector2Scale(d, p.swingLength / len));
}

// --- Drawing ---------------------------------------------------------------

// Colours from the pixel-art palette (Josefine), so lines match the sprites.
static const Color WOOD = { 168, 112, 63, 255 };
static const Color WOOD_LIGHT = { 217, 166, 107, 255 };
static const Color ROPE = { 239, 228, 207, 255 };
static const Color LEATHER = { 138, 90, 58, 255 };

// A sprite at ART_SCALE centred on c (flipped when facing left).
static bool DrawArtCentered(Texture2D tex, Vector2 c, bool flipX) {
    if (!Sprites().loaded || tex.id == 0) return false;
    DrawArt(tex, { roundf(c.x - tex.width * ART_SCALE * 0.5f), roundf(c.y - tex.height * ART_SCALE * 0.5f) }, flipX);
    return true;
}

static void DrawBowShape(Vector2 c, float size, int facing, float scale = 1.0f) {
    if (DrawArtCentered(Sprites().bow, c, facing > 0)) return;  // the art's limb points left
    // A "D": the curved limb toward `facing`, the string straight.
    const int n = 8;
    Vector2 prev = {};
    for (int i = 0; i <= n; i++) {
        float a = (-70.0f + 140.0f * i / n) * DEG;
        Vector2 p = { c.x + facing * cosf(a) * size * 0.45f * scale, c.y + sinf(a) * size * scale };
        if (i > 0) DrawLineEx(prev, p, 3.0f * scale, WOOD);
        prev = p;
    }
    float endX = c.x + facing * cosf(70.0f * DEG) * size * 0.45f * scale;
    DrawLineEx({ endX, c.y - sinf(70.0f * DEG) * size * scale }, { endX, c.y + sinf(70.0f * DEG) * size * scale },
               1.0f, RAYWHITE);
}

static void DrawWhipCoil(Vector2 c, float scale = 1.0f) {
    if (DrawArtCentered(Sprites().whip, c, false)) return;
    DrawRing(c, 6.0f * scale, 9.0f * scale, 0.0f, 360.0f, 16, LEATHER);
    DrawRectangleV({ c.x + 6.0f * scale, c.y - 2.0f * scale }, { 9.0f * scale, 4.0f * scale }, WOOD);  // handle
}

static void DrawArrowShape(Vector2 tip, float angle) {
    if (Sprites().loaded && Sprites().arrow.id) {  // the art points right, tip at its right end
        Texture2D t = Sprites().arrow;
        float w = t.width * ART_SCALE, h = t.height * ART_SCALE;
        DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { roundf(tip.x), roundf(tip.y), w, h },
                       { w, h * 0.5f }, angle * RAD2DEG, WHITE);
        return;
    }
    Vector2 dir = { cosf(angle), sinf(angle) };
    Vector2 tail = Vector2Subtract(tip, Vector2Scale(dir, 22.0f));
    DrawLineEx(tail, tip, 2.0f, WOOD);
    Vector2 side = { -dir.y, dir.x };
    Vector2 back = Vector2Subtract(tip, Vector2Scale(dir, 6.0f));
    DrawTriangle(tip, Vector2Add(back, Vector2Scale(side, 3.5f)), Vector2Subtract(back, Vector2Scale(side, 3.5f)), GRAY);
    DrawTriangle(Vector2Add(tip, Vector2Scale(side, 3.5f)), tip, Vector2Subtract(tip, Vector2Scale(side, 3.5f)), GRAY);
    DrawLineEx(tail, Vector2Add(tail, Vector2Add(Vector2Scale(dir, 5.0f), Vector2Scale(side, 4.0f))), 2.0f, RED);
    DrawLineEx(tail, Vector2Add(tail, Vector2Subtract(Vector2Scale(dir, 5.0f), Vector2Scale(side, 4.0f))), 2.0f, RED);
}

// A slightly wavy line, for the whip.
static void DrawWavy(Vector2 a, Vector2 b, float amplitude, float thick, Color c) {
    const int n = 10;
    Vector2 d = Vector2Subtract(b, a);
    Vector2 side = Vector2Normalize({ -d.y, d.x });
    Vector2 prev = a;
    for (int i = 1; i <= n; i++) {
        float t = (float)i / n;
        float wave = sinf(t * PI * 3.0f + (float)GetTime() * 20.0f) * amplitude * sinf(t * PI);
        Vector2 p = Vector2Add(Vector2Add(a, Vector2Scale(d, t)), Vector2Scale(side, wave));
        DrawLineEx(prev, p, thick, c);
        prev = p;
    }
}

static void DrawHeld(const Player& p, const Items& items, int who) {
    Vector2 hand = { p.body.pos.x + p.facing * (PlayerSize(p) * 0.5f + 2.0f), p.body.pos.y + 2.0f };
    if (p.item == ItemKind::Bow) {
        DrawBowShape(hand, 14.0f, p.facing, 1.0f);
        if (p.aiming) {  // dotted aim line
            Vector2 dir = Aim(p, BowAngle(p));
            for (int i = 1; i <= 7; i++) DrawCircleV(Vector2Add(hand, Vector2Scale(dir, 14.0f * i)), 2.0f, Fade(WHITE, 0.8f));
        }
    } else if (p.item == ItemKind::Whip && !p.swinging) {
        DrawWhipCoil({ hand.x, hand.y + 6.0f }, 0.8f);
    }
    if (p.item != ItemKind::None) {
        DrawUI(TextFormat("%d", p.itemUses), (int)(hand.x - 3), (int)(hand.y + 14), 10, RAYWHITE);
    }
    // The whip: taut to the hook while swinging, or a quick crack.
    if (p.swinging && p.swingFromWhip) {
        DrawWavy(hand, p.swingAnchor, 1.5f, 3.0f, LEATHER);
    } else if (items.lash[who].time > 0.0f) {
        float a = items.lash[who].time / 0.18f;
        DrawWavy(hand, items.lash[who].tip, 8.0f * a, 3.0f, Fade(LEATHER, a));
    }
}

void DrawItems(const Items& items, const PlayerList& ps) {
    float t = (float)GetTime();
    for (const ItemSpawn& s : items.spawns) {
        if (s.regrow > 0.0f) continue;
        Vector2 c = { s.pos.x, s.pos.y + sinf(t * 3.0f + s.pos.x) * 3.0f };
        for (int k = 0; k < 4; k++) {  // four little sparkles going round it
            float a = t * 2.0f + k * PI * 0.5f;
            DrawRectangle((int)roundf(c.x + cosf(a) * 18.0f) - 2, (int)roundf(c.y + sinf(a) * 18.0f) - 2, 4, 4,
                          Fade({ 255, 240, 160, 255 }, 0.8f));
        }
        if (s.kind == ItemKind::Bow) DrawBowShape(c, 15.0f, 1, 1.0f);
        else DrawWhipCoil(c, 1.1f);
    }

    for (const Arrow& a : items.arrows) {
        if (!a.stuck) {
            DrawArrowShape(a.pos, a.angle);
            continue;
        }
        if (a.where == ArrowStuck::Wall) {  // a longer shaft sticking straight out: stand on it
            float x0, x1;
            PlatformSpan(a, &x0, &x1);
            DrawRectangle((int)roundf(x0), (int)roundf(a.pos.y) - 1, (int)roundf(x1 - x0), 2, WOOD_LIGHT);  // pixel shaft
            DrawRectangle((int)roundf(x0), (int)roundf(a.pos.y) + 1, (int)roundf(x1 - x0), 2, WOOD);
            float tail = a.wallSide > 0 ? x0 : x1;
            DrawLineEx({ tail, a.pos.y + 1.5f }, { tail - a.wallSide * 5.0f, a.pos.y - 3.0f }, 2.0f, RED);
            DrawLineEx({ tail, a.pos.y + 1.5f }, { tail - a.wallSide * 5.0f, a.pos.y + 6.0f }, 2.0f, RED);
            continue;
        }
        DrawArrowShape(a.pos, a.angle);
        if (a.where != ArrowStuck::Ceiling) continue;
        // The rope: to whoever hangs on it, otherwise hanging and swaying a little.
        const Player* holder = nullptr;
        for (int k = 0; k < ps.count && !holder; k++)
            if (Holds(ps[k], a)) holder = &ps[k];
        if (holder) {
            DrawLineEx(a.pos, holder->body.pos, 3.0f, ROPE);
        } else {
            Vector2 prev = a.pos;
            for (int i = 1; i <= 8; i++) {
                float f = (float)i / 8;
                Vector2 p = { a.pos.x + sinf(t * 2.0f + a.sway) * 5.0f * f, a.pos.y + cfg::ROPE_LENGTH * f };
                DrawLineEx(prev, p, 3.0f, ROPE);
                prev = p;
            }
            DrawCircleV(prev, 3.0f, ROPE);  // knot at the end
        }
    }

    for (int k = 0; k < ps.count; k++) DrawHeld(ps[k], items, k);
}
