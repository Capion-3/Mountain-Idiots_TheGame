#include "yeti.h"
#include "sprites.h"  // pixel art (Josefine)
#include "font.h"  // the game's pixel font (Josefine)

#include <cmath>
#include <vector>

#include "raymath.h"

static constexpr float DEG = PI / 180.0f;

static float RandomRange(float lo, float hi) {
    return lo + (hi - lo) * (float)GetRandomValue(0, 1000) / 1000.0f;
}

Yeti MakeYeti(Vector2 pos) {
    Yeti y;
    y.pos = pos;
    y.facing = GetRandomValue(0, 1) ? 1 : -1;
    return y;
}

// The part of the world the camera shows.
static Rectangle View(const Camera2D& cam) {
    float zoom = cam.zoom > 0.0f ? cam.zoom : 1.0f;
    return { cam.target.x - cam.offset.x / zoom, cam.target.y - cam.offset.y / zoom,
             cfg::SCREEN_W / zoom, cfg::SCREEN_H / zoom };
}

// Ground to stand on at this column, near row baseRow? (Searching up and down.)
static bool GroundAt(const Level& level, int col, int baseRow, Vector2* out) {
    for (int i = 0; i <= 20; i++) {
        int row = baseRow + ((i % 2) ? (i + 1) / 2 : -(i / 2));  // 0, +1, -1, +2, -2...
        bool room = !IsSolidTile(level, col, row) && !IsSolidTile(level, col, row - 1);
        bool floor = IsSolidTile(level, col, row + 1);
        if (room && floor && row >= 0 && row < level.height) {
            *out = { col * TILE + TILE * 0.5f, (row + 1) * TILE - cfg::YETI_H * 0.5f - 1.0f };
            return true;
        }
    }
    return false;
}

// A spot on the ground off one side of the screen, near the players' height:
// the first column with ground, going outward from just past the edge.
static bool FindSpawn(const Level& level, Rectangle view, float nearY, Vector2* out) {
    int first = GetRandomValue(0, 1);
    int baseRow = (int)floorf(nearY / TILE);
    for (int k = 0; k < 2; k++) {
        bool right = (first + k) % 2 == 1;
        int edge = (int)floorf((right ? view.x + view.width + 40.0f : view.x - 40.0f) / TILE);
        for (int d = 0; d < 16; d++) {
            int col = right ? edge + d : edge - d;
            if (col < 0 || col >= level.width) break;
            if (GroundAt(level, col, baseRow, out)) return true;
        }
    }
    return false;
}

void SpawnYetiNear(Yetis& yetis, Vector2 pos, int side, const Level& level) {
    int col = (int)floorf(pos.x / TILE) + side * 4;
    Vector2 spot;
    for (int d = 0; d < 8; d++) {
        if (GroundAt(level, col + side * d, (int)floorf(pos.y / TILE), &spot)) {
            yetis.yetis.push_back(MakeYeti(spot));
            return;
        }
    }
}

static bool Overlaps(const Yeti& y, const Player& p) {
    float half = PlayerSize(p) * 0.5f;
    return fabsf(p.body.pos.x - y.pos.x) < cfg::YETI_W * 0.5f + half - 4.0f &&
           fabsf(p.body.pos.y - y.pos.y) < cfg::YETI_H * 0.5f + half && NearInDepth(y.z, p.body.z);
}

static Vector2 HoldPoint(const Yeti& y) {
    return { y.pos.x, y.pos.y - cfg::YETI_H * 0.5f - cfg::PLAYER_SIZE * 0.5f - 6.0f };
}

static void LetGoOfEverything(Player& p) {
    p.gripping = false;
    p.swinging = false;
    p.aiming = false;
    p.grabbing = false;
    p.regripCooldown = cfg::YETI_HOLD_TIME + 0.3f;
}

static void Release(Yeti& y, Player& p) {
    p.body.invMass = 1.0f / cfg::PLAYER_MASS;
    p.regripCooldown = 0.3f;
    y.held = -1;
}

static void Yeet(Yeti& y, Player& p, Yetis& yetis) {
    // Sky high: about straight up, tilted a bit to a random side.
    float angle = (90.0f + RandomRange(-cfg::YETI_YEET_SPREAD, cfg::YETI_YEET_SPREAD)) * DEG;
    p.body.vel = { cosf(angle) * cfg::YETI_YEET_SPEED, -sinf(angle) * cfg::YETI_YEET_SPEED };
    Release(y, p);
    y.state = YetiState::Roar;
    y.timer = 0.0f;
    yetis.yeets++;
}

static void StartStomp(Yeti& y, Player& p) {
    // Slam the player down on the ground in front of it, then hop onto them.
    y.stompTarget = y.held;
    p.body.vel = { y.facing * 160.0f, 500.0f };
    Release(y, p);
    p.regripCooldown = 0.8f;
    y.state = YetiState::Stomp;
    y.timer = 0.0f;
    y.jumped = false;
}

static float DistToSegment(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float len2 = Vector2DotProduct(ab, ab);
    if (len2 < 1e-6f) return Vector2Distance(p, a);
    float t = Clamp(Vector2DotProduct(Vector2Subtract(p, a), ab) / len2, 0.0f, 1.0f);
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(ab, t)));
}

static void Stun(Yeti& y, const std::vector<Player*>& players) {
    if (y.held >= 0) {  // drops whoever it held
        players[y.held]->body.invMass = 1.0f / cfg::PLAYER_MASS;
        y.held = -1;
    }
    y.state = YetiState::Stunned;
    y.timer = 0.0f;
}

void UpdateYetis(Yetis& yetis, const PlayerList& ps, Items& items, Effects& fx,
                 const Camera2D& cam, const Level& level, float dt) {
    std::vector<Player*> players(ps.p, ps.p + ps.count);
    Rectangle view = View(cam);

    // Now and then a new one shows up (one at a time).
    yetis.timer -= dt;
    if (yetis.timer <= 0.0f && level.yetiOff) {
        yetis.timer = 5.0f;  // "@yeti off" in the level file: none here (Josefine)
    } else if (yetis.timer <= 0.0f) {
        Vector2 spot;
        float nearY = 0.0f;
        for (int i = 0; i < ps.count; i++) nearY += ps[i].body.pos.y / ps.count;
        if (!yetis.yetis.empty()) {
            yetis.timer = 5.0f;  // still one around: check again later
        } else if (FindSpawn(level, view, nearY, &spot)) {
            yetis.yetis.push_back(MakeYeti(spot));
            yetis.timer = RandomRange(cfg::YETI_MIN_INTERVAL, cfg::YETI_MAX_INTERVAL);
        } else {
            yetis.timer = 3.0f;  // no ground off screen right now
        }
    }

    for (Yeti& y : yetis.yetis) {
        y.timer += dt;
        y.life += dt;

        // The nearest player is the target.
        int target = 0;
        for (int i = 1; i < ps.count; i++)
            if (Vector2Distance(y.pos, ps[i].body.pos) < Vector2Distance(y.pos, ps[target].body.pos)) target = i;
        Player& t = *players[target];
        float targetVx = 0.0f;

        switch (y.state) {
            case YetiState::Walk: {
                float dx = t.body.pos.x - y.pos.x;
                if (fabsf(dx) > 6.0f) y.facing = dx > 0.0f ? 1 : -1;
                targetVx = fabsf(dx) > 6.0f ? y.facing * cfg::YETI_SPEED : 0.0f;
                y.z = ChaseDepth(y.z, t.body.z, cfg::YETI_SPEED, dt);  // and in depth
                // A step or wall in the way: hop up.
                Rectangle ahead = { y.pos.x + y.facing * (cfg::YETI_W * 0.5f) - (y.facing < 0 ? 4.0f : 0.0f),
                                    y.pos.y - 4.0f, 4.0f, cfg::YETI_H * 0.5f };
                if (y.grounded && RectHitsRock(level, ahead)) y.vel.y = -cfg::YETI_JUMP;
                for (int i = 0; i < ps.count; i++) {
                    if (Overlaps(y, *players[i])) {  // caught one!
                        y.state = YetiState::Hold;
                        y.timer = 0.0f;
                        y.held = i;
                        LetGoOfEverything(*players[i]);
                        break;
                    }
                }
                break;
            }
            case YetiState::Hold:
                if (y.timer >= cfg::YETI_HOLD_TIME) {
                    YetiAttack a = y.attack;
                    if (a == YetiAttack::Random) a = GetRandomValue(0, 1) ? YetiAttack::Throw : YetiAttack::Stomp;
                    if (a == YetiAttack::Throw) Yeet(y, *players[y.held], yetis);
                    else StartStomp(y, *players[y.held]);
                }
                break;
            case YetiState::Stomp: {
                Player& v = *players[y.stompTarget];
                if (!y.jumped && y.timer >= 0.3f && y.grounded) {  // up it goes, aiming for the victim
                    y.jumped = true;
                    y.vel.y = -520.0f;
                    y.vel.x = Clamp((v.body.pos.x - y.pos.x) / 0.55f, -320.0f, 320.0f);
                    y.z = v.body.z;  // lands right on them, depth too
                } else if (y.jumped && y.timer >= 0.4f && y.grounded) {  // landed: STOMP
                    bool under = fabsf(v.body.pos.x - y.pos.x) < cfg::YETI_W * 0.5f + 12.0f &&
                                 fabsf(v.body.pos.y - (y.pos.y + cfg::YETI_H * 0.5f)) < cfg::PLAYER_SIZE + 10.0f;
                    if (under) {
                        v.squishTime = cfg::SQUISH_TIME;
                        v.gripping = false;
                        v.swinging = false;
                        yetis.stomps++;
                    }
                    SpawnFeathers(fx, { y.pos.x, y.pos.y + cfg::YETI_H * 0.5f });  // snow dust
                    y.state = YetiState::Roar;
                    y.timer = 0.0f;
                }
                break;
            }
            case YetiState::Roar:
                if (y.timer >= cfg::YETI_ROAR_TIME) { y.state = YetiState::Walk; y.timer = 0.0f; }
                break;
            case YetiState::Stunned:
                if (y.timer >= cfg::YETI_STUN_TIME) { y.state = YetiState::Walk; y.timer = 0.0f; }
                break;
        }

        // At a ledge: a big leap if it can make it across, else it waits at the edge.
        bool leaping = false;
        if (y.grounded && fabsf(targetVx) > 1.0f && y.vel.y >= 0.0f) {
            int dir = targetVx > 0.0f ? 1 : -1;
            float vyBefore = y.vel.y;
            if (!LeapOrStop(level, y.pos, cfg::YETI_H * 0.5f, cfg::YETI_W * 0.5f, dir, cfg::YETI_JUMP, 6, y.vel)) targetVx = 0.0f;
            leaping = y.vel.y < vyBefore;
        }
        // Walking physics: slow to speed up and to stop (mid-stomp or mid-leap it flies freely).
        if ((y.state == YetiState::Stomp && y.jumped) || leaping || !y.grounded) targetVx = y.vel.x;
        if (targetVx > y.vel.x) y.vel.x = fminf(y.vel.x + cfg::YETI_ACCEL * dt, targetVx);
        else y.vel.x = fmaxf(y.vel.x - cfg::YETI_ACCEL * dt, targetVx);
        y.vel.y += cfg::GRAVITY * dt;
        y.pos = Vector2Add(y.pos, Vector2Scale(y.vel, dt));
        Contact c = CollideBox(level, y.pos, y.vel, { cfg::YETI_W, cfg::YETI_H });
        y.grounded = c.grounded;
        y.walkPhase += fabsf(y.vel.x) * dt * 0.08f;

        // Held player: pinned over its head for this step's physics.
        if (y.held >= 0) {
            Player& h = *players[y.held];
            h.body.pos = h.body.prev = HoldPoint(y);
            h.body.z = h.body.prevZ = y.z;
            h.body.vel = { 0.0f, 0.0f };
            h.body.invMass = 0.0f;
            h.gripping = false;
            h.swinging = false;
        }
    }

    // Arrows stun it; a fresh whip crack shoves it back.
    for (size_t i = 0; i < items.arrows.size();) {
        Arrow& a = items.arrows[i];
        bool used = false;
        if (!a.stuck) {
            for (Yeti& y : yetis.yetis) {
                bool hit = fabsf(a.pos.x - y.pos.x) < cfg::YETI_W * 0.5f && fabsf(a.pos.y - y.pos.y) < cfg::YETI_H * 0.5f && NearInDepth(a.z, y.z);
                if (hit) { Stun(y, players); used = true; break; }
            }
        }
        if (used) items.arrows.erase(items.arrows.begin() + (long)i);
        else i++;
    }
    for (int i = 0; i < ps.count; i++) {
        if (items.lash[i].time < 0.15f) continue;
        for (Yeti& y : yetis.yetis) {
            if (DistToSegment(y.pos, players[i]->body.pos, items.lash[i].tip) < cfg::YETI_W * 0.5f && NearInDepth(y.z, players[i]->body.z)) {
                float side = y.pos.x >= players[i]->body.pos.x ? 1.0f : -1.0f;
                y.vel = { side * 350.0f, -200.0f };
            }
        }
    }

    // Wanders off after a while (when out of sight), or fell out of the level.
    for (size_t i = 0; i < yetis.yetis.size();) {
        const Yeti& y = yetis.yetis[i];
        bool offScreen = !CheckCollisionPointRec(y.pos, { view.x - 100.0f, view.y - 100.0f, view.width + 200.0f,
                                                          view.height + 200.0f });
        bool gone = (y.life > cfg::YETI_LIFETIME && offScreen && y.held < 0) ||
                    y.pos.y > level.height * TILE + 400.0f;
        if (gone) yetis.yetis.erase(yetis.yetis.begin() + (long)i);
        else i++;
    }
}

void DrawYetis(const Yetis& yetis) {
    const Color fur = { 236, 242, 250, 255 };
    const Color shade = { 190, 205, 225, 255 };
    const Color face = { 150, 175, 205, 255 };
    for (const Yeti& y : yetis.yetis) {
        float w = cfg::YETI_W, h = cfg::YETI_H;
        float x0 = y.pos.x - w * 0.5f, y0 = y.pos.y - h * 0.5f;
        if (Sprites().loaded) {  // pixel art (Josefine); the shapes below are the fallback
            const SpriteSet& art = Sprites();
            YetiArt frame = y.state == YetiState::Stunned ? YetiArt::Stunned
                          : (y.state == YetiState::Hold || y.state == YetiState::Roar || y.state == YetiState::Stomp) ? YetiArt::ArmsUp
                          : (sinf(y.walkPhase * 6.0f) > 0.0f ? YetiArt::WalkA : YetiArt::WalkB);
            DrawArtFeet(art.yeti[(int)frame], { y.pos.x, y0 + h }, y.facing);
            if (y.state == YetiState::Stunned) {  // little stars circling its head
                float t = (float)GetTime() * 4.0f;
                for (int i = 0; i < 3; i++) {
                    float a = t + i * 2.1f;
                    Vector2 c = { roundf(y.pos.x + cosf(a) * 20.0f), roundf(y0 - 6.0f + sinf(a) * 5.0f) };
                    DrawRectangle((int)c.x - 2, (int)c.y - 2, 4, 4, { 246, 196, 83, 255 });
                }
            }
            if (y.state == YetiState::Roar && y.timer < 0.8f)
                DrawUI("ROAR!", (int)(y.pos.x - MeasureUI("ROAR!", 18) / 2), (int)(y0 - 30), 18, RAYWHITE);
            continue;
        }
        float step = sinf(y.walkPhase * 6.0f) * 5.0f;

        // Legs.
        DrawRectangleRounded({ y.pos.x - 18.0f, y0 + h - 16.0f + fmaxf(step, 0.0f) * -0.5f, 14.0f, 16.0f }, 0.5f, 4, shade);
        DrawRectangleRounded({ y.pos.x + 4.0f, y0 + h - 16.0f + fminf(step, 0.0f) * 0.5f, 14.0f, 16.0f }, 0.5f, 4, shade);
        // Body.
        DrawRectangleRounded({ x0, y0, w, h - 10.0f }, 0.45f, 8, fur);
        DrawRectangleRoundedLinesEx({ x0, y0, w, h - 10.0f }, 0.45f, 8, 2.0f, shade);
        // Arms: up while holding or roaring, swinging while walking.
        bool armsUp = y.state == YetiState::Hold || y.state == YetiState::Roar || y.state == YetiState::Stomp;
        for (int s = -1; s <= 1; s += 2) {
            Vector2 shoulder = { y.pos.x + s * (w * 0.5f - 4.0f), y0 + 22.0f };
            Vector2 hand = armsUp ? Vector2{ shoulder.x + s * 4.0f, shoulder.y - 34.0f }
                                  : Vector2{ shoulder.x + s * 8.0f, shoulder.y + 24.0f + s * step };
            DrawLineEx(shoulder, hand, 11.0f, fur);
            DrawCircleV(hand, 6.0f, shade);
        }
        // Face.
        Vector2 fc = { y.pos.x + y.facing * 4.0f, y0 + 20.0f };
        DrawEllipse((int)fc.x, (int)fc.y, 15, 12, face);
        bool dizzy = y.state == YetiState::Stunned;
        for (int s = -1; s <= 1; s += 2) {
            Vector2 eye = { fc.x + s * 6.0f, fc.y - 3.0f };
            if (dizzy) {  // spiral-ish: X eyes
                DrawLineEx({ eye.x - 3, eye.y - 3 }, { eye.x + 3, eye.y + 3 }, 2.0f, BLACK);
                DrawLineEx({ eye.x + 3, eye.y - 3 }, { eye.x - 3, eye.y + 3 }, 2.0f, BLACK);
            } else {
                DrawCircleV(eye, 3.0f, WHITE);
                DrawCircleV({ eye.x + y.facing * 1.0f, eye.y }, 1.6f, BLACK);
                // Grumpy brows slanting down to the middle.
                DrawLineEx({ eye.x - s * 5.0f, eye.y - 7.0f }, { eye.x + s * 1.0f, eye.y - 4.0f }, 2.5f, { 70, 90, 120, 255 });
            }
        }
        // Mouth: wide open with teeth when roaring or holding, a frown otherwise.
        if (armsUp) {
            DrawEllipse((int)fc.x, (int)(fc.y + 6), 8, 5, { 120, 30, 40, 255 });
            DrawTriangle({ fc.x - 6, fc.y + 2 }, { fc.x - 4, fc.y + 6 }, { fc.x - 2, fc.y + 2 }, WHITE);
            DrawTriangle({ fc.x + 2, fc.y + 2 }, { fc.x + 4, fc.y + 6 }, { fc.x + 6, fc.y + 2 }, WHITE);
        } else {
            DrawLineEx({ fc.x - 5, fc.y + 7 }, { fc.x + 5, fc.y + 7 }, 2.0f, { 70, 90, 120, 255 });
        }
        // Stunned: stars circling its head.
        if (dizzy) {
            float t = (float)GetTime() * 4.0f;
            for (int i = 0; i < 3; i++) {
                float a = t + i * 2.1f;
                DrawCircleV({ y.pos.x + cosf(a) * 20.0f, y0 - 6.0f + sinf(a) * 5.0f }, 3.5f, YELLOW);
            }
        }
        if (y.state == YetiState::Roar && y.timer < 0.8f) {
            DrawUI("ROAR!", (int)(y.pos.x - 24), (int)(y0 - 28), 16, { 70, 90, 120, 255 });
        }
    }
}
