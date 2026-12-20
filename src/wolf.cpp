#include "wolf.h"
#include "sprites.h"  // pixel art (Josefine)
#include "font.h"  // the game's pixel font (Josefine)

#include <cmath>
#include <vector>

#include "raymath.h"

Wolf MakeWolf(Vector2 pos) {
    Wolf w;
    w.pos = pos;
    w.den = pos;
    w.facing = GetRandomValue(0, 1) ? 1 : -1;
    return w;
}

Wolves MakeWolves(const Level& level) {
    Wolves w;
    for (Vector2 c : level.wolfSpawns) {
        // Standing on the floor of its tile.
        w.wolves.push_back(MakeWolf({ c.x, c.y + TILE * 0.5f - cfg::WOLF_H * 0.5f - 1.0f }));
    }
    return w;
}

// Nothing solid on the straight line between the two points?
static bool CanSee(const Level& level, Vector2 from, Vector2 to) {
    float dist = Vector2Distance(from, to);
    for (float d = 8.0f; d < dist; d += 8.0f) {
        if (IsSolidAt(level, Vector2Lerp(from, to, d / dist))) return false;
    }
    return true;
}

static bool Sees(const Wolf& w, const Player& p, const Level& level) {
    Vector2 eye = { w.pos.x + w.facing * 14.0f, w.pos.y - 6.0f };
    return Vector2Distance(eye, p.body.pos) < cfg::WOLF_SIGHT && CanSee(level, eye, p.body.pos);
}

static bool Overlaps(const Wolf& w, const Player& p) {
    float half = PlayerSize(p) * 0.5f;
    return fabsf(p.body.pos.x - w.pos.x) < cfg::WOLF_W * 0.5f + half &&
           fabsf(p.body.pos.y - w.pos.y) < cfg::WOLF_H * 0.5f + half && NearInDepth(w.z, p.body.z);
}

static bool WallAhead(const Level& level, const Wolf& w) {
    Rectangle ahead = { w.pos.x + w.facing * (cfg::WOLF_W * 0.5f) - (w.facing < 0 ? 4.0f : 0.0f),
                        w.pos.y - cfg::WOLF_H * 0.5f, 4.0f, cfg::WOLF_H - 4.0f };
    return RectHitsRock(level, ahead);
}

static void SetState(Wolf& w, WolfState s) {
    w.state = s;
    w.timer = 0.0f;
}

static void Bite(Wolf& w, Player& p, Wolves& wolves) {
    float side = p.body.pos.x >= w.pos.x ? 1.0f : -1.0f;
    p.body.vel = Vector2Add(p.body.vel, { side * cfg::WOLF_BITE_KNOCK, -cfg::WOLF_BITE_KNOCK * 0.6f });
    if (p.gripping) { p.gripping = false; p.regripCooldown = cfg::REGRIP_COOLDOWN; }
    p.swinging = false;
    p.aiming = false;
    wolves.bites++;
    SetState(w, WolfState::BackOff);
}

static float DistToSegment(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float len2 = Vector2DotProduct(ab, ab);
    if (len2 < 1e-6f) return Vector2Distance(p, a);
    float t = Clamp(Vector2DotProduct(Vector2Subtract(p, a), ab) / len2, 0.0f, 1.0f);
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(ab, t)));
}

void UpdateWolves(Wolves& wolves, const PlayerList& ps, Items& items, const Level& level, float dt) {
    std::vector<Player*> players(ps.p, ps.p + ps.count);

    for (Wolf& w : wolves.wolves) {
        w.timer += dt;

        // Who can it see? The nearest one it sees is the prey.
        int prey = -1;
        float best = 1e9f;
        for (int i = 0; i < ps.count; i++) {
            float d = Vector2Distance(w.pos, players[i]->body.pos);
            if (d < best && Sees(w, *players[i], level)) { best = d; prey = i; }
        }
        if (prey >= 0) w.unseen = 0.0f;
        else w.unseen += dt;
        // While hunting, keep after the nearest player even out of sight for a bit.
        int target = 0;
        for (int i = 1; i < ps.count; i++)
            if (Vector2Distance(w.pos, ps[i].body.pos) < Vector2Distance(w.pos, ps[target].body.pos)) target = i;
        if (prey >= 0) target = prey;
        Player& t = *players[target];
        float dx = t.body.pos.x - w.pos.x;
        float dy = t.body.pos.y - w.pos.y;

        float targetVx = 0.0f;
        switch (w.state) {
            case WolfState::Rest:
            case WolfState::Home: {
                if (prey >= 0) {
                    SetState(w, WolfState::Howl);
                    // The pack hears it.
                    for (Wolf& o : wolves.wolves) {
                        if (&o != &w && o.state == WolfState::Rest && Vector2Distance(o.pos, w.pos) < 350.0f) SetState(o, WolfState::Howl);
                    }
                    break;
                }
                if (w.state == WolfState::Home) {
                    float toDen = w.den.x - w.pos.x;
                    if (fabsf(toDen) < 10.0f) { SetState(w, WolfState::Rest); break; }
                    w.facing = toDen > 0.0f ? 1 : -1;
                    targetVx = w.facing * cfg::WOLF_SPEED * 0.5f;
                }
                break;
            }
            case WolfState::Howl:
                if (fabsf(dx) > 4.0f) w.facing = dx > 0.0f ? 1 : -1;
                if (w.timer >= cfg::WOLF_HOWL_TIME) SetState(w, WolfState::Chase);
                break;
            case WolfState::Chase: {
                if (w.unseen > cfg::WOLF_GIVE_UP) { SetState(w, WolfState::Home); break; }
                bool above = dy < -60.0f;
                w.z = ChaseDepth(w.z, t.body.z, cfg::WOLF_SPEED * 0.6f, dt);  // and in depth
                if (fabsf(dx) > 6.0f) w.facing = dx > 0.0f ? 1 : -1;
                // Prey up out of reach (on a wall): wait underneath, hopping.
                targetVx = (above && fabsf(dx) < 24.0f) ? 0.0f : w.facing * cfg::WOLF_SPEED;
                if (w.grounded) {
                    bool closeEnough = fabsf(dx) < cfg::WOLF_POUNCE_RANGE && fabsf(dy) < 70.0f;
                    if (closeEnough) {
                        w.vel = { w.facing * cfg::WOLF_POUNCE_SPEED, -cfg::WOLF_POUNCE_SPEED };  // pounce!
                    } else if (above && fabsf(dx) < 40.0f) {
                        w.vel.y = -cfg::WOLF_JUMP;  // jumping up at you
                    } else if (WallAhead(level, w)) {
                        w.vel.y = -cfg::WOLF_JUMP;  // up the step
                    }
                }
                if (Overlaps(w, t)) Bite(w, t, wolves);
                break;
            }
            case WolfState::BackOff:
                w.facing = dx > 0.0f ? 1 : -1;
                targetVx = -w.facing * cfg::WOLF_SPEED * 0.6f;  // backing away, still facing you
                if (w.timer >= cfg::WOLF_BACK_OFF) SetState(w, WolfState::Chase);
                break;
            case WolfState::Scared: {
                float toDen = w.den.x - w.pos.x;
                if (fabsf(toDen) > 10.0f) {
                    w.facing = toDen > 0.0f ? 1 : -1;
                    targetVx = w.facing * cfg::WOLF_SPEED;
                    if (w.grounded && WallAhead(level, w)) w.vel.y = -cfg::WOLF_JUMP;
                }
                if (w.timer >= cfg::WOLF_SCARED_TIME) SetState(w, WolfState::Home);
                break;
            }
        }

        // At a ledge: leap the gap if it can make it, else wait at the edge.
        if (w.grounded && fabsf(targetVx) > 1.0f && w.vel.y >= 0.0f) {
            int dir = targetVx > 0.0f ? 1 : -1;
            if (!LeapOrStop(level, w.pos, cfg::WOLF_H * 0.5f, cfg::WOLF_W * 0.5f, dir, cfg::WOLF_JUMP, 6, w.vel)) {
                targetVx = 0.0f;
                w.vel.x = 0.0f;
            }
        }
        // Running physics. In the air (a pounce, a leap) it keeps its speed.
        if (w.grounded && w.vel.y >= 0.0f) {
            if (targetVx > w.vel.x) w.vel.x = fminf(w.vel.x + cfg::WOLF_ACCEL * dt, targetVx);
            else w.vel.x = fmaxf(w.vel.x - cfg::WOLF_ACCEL * dt, targetVx);
        }
        w.vel.y += cfg::GRAVITY * dt;
        w.pos = Vector2Add(w.pos, Vector2Scale(w.vel, dt));
        Contact c = CollideBox(level, w.pos, w.vel, { cfg::WOLF_W, cfg::WOLF_H });
        w.grounded = c.grounded;
        w.runPhase += fabsf(w.vel.x) * dt * 0.06f;

        if (w.pos.y > level.height * TILE + 400.0f) w = MakeWolf(w.den);  // fell off: back home
    }

    // Arrows and the whip scare them off home.
    for (size_t i = 0; i < items.arrows.size();) {
        Arrow& a = items.arrows[i];
        bool used = false;
        if (!a.stuck) {
            for (Wolf& w : wolves.wolves) {
                if (fabsf(a.pos.x - w.pos.x) < cfg::WOLF_W * 0.5f && fabsf(a.pos.y - w.pos.y) < cfg::WOLF_H * 0.5f + 4.0f && NearInDepth(a.z, w.z)) {
                    SetState(w, WolfState::Scared);
                    w.vel.y = -250.0f;
                    used = true;
                    break;
                }
            }
        }
        if (used) items.arrows.erase(items.arrows.begin() + (long)i);
        else i++;
    }
    for (int i = 0; i < ps.count; i++) {
        if (items.lash[i].time < 0.15f) continue;
        for (Wolf& w : wolves.wolves) {
            if (DistToSegment(w.pos, players[i]->body.pos, items.lash[i].tip) < cfg::WOLF_W * 0.5f && NearInDepth(w.z, players[i]->body.z)) {
                SetState(w, WolfState::Scared);
                w.vel = { (w.pos.x >= players[i]->body.pos.x ? 1.0f : -1.0f) * 300.0f, -250.0f };
            }
        }
    }
}

void DrawWolves(const Wolves& wolves) {
    const Color fur = { 96, 100, 116, 255 };
    const Color dark = { 50, 52, 64, 255 };
    const Color belly = { 175, 178, 190, 255 };
    const Color outline = { 25, 25, 35, 255 };
    for (const Wolf& w : wolves.wolves) {
        int f = w.facing;
        Vector2 c = w.pos;
        bool running = fabsf(w.vel.x) > 20.0f;
        float step = running ? sinf(w.runPhase * 6.0f) * 6.0f : 0.0f;
        float bottom = c.y + cfg::WOLF_H * 0.5f;
        if (Sprites().loaded) {  // pixel art (Josefine); the shapes below are the fallback
            bool scared = w.state == WolfState::Scared, howling = w.state == WolfState::Howl;
            WolfArt frame = scared ? WolfArt::Scared : howling ? WolfArt::Howl
                          : running ? (sinf(w.runPhase * 6.0f) > 0.0f ? WolfArt::RunA : WolfArt::RunB) : WolfArt::Stand;
            DrawArtFeet(Sprites().wolf[(int)frame], { c.x, bottom }, f);
            Vector2 head = { c.x + 20.0f * f, c.y - 14.0f };
            if (w.state == WolfState::Rest) {  // asleep at the den
                float t = (float)GetTime();
                float k = fmodf(t * 0.5f, 1.0f);  // one calm "z" drifting up at a time
                DrawUI("z", (int)(head.x + 4 + k * 10), (int)(head.y - 6 - k * 22), 18, Fade(RAYWHITE, 1.0f - k));
            }
            if (howling) DrawUI("Awoo!", (int)(head.x - 24), (int)(head.y - 28), 18, RAYWHITE);
            if (scared && w.timer < 0.8f) DrawUI("Yip!", (int)(head.x - 16), (int)(head.y - 24), 18, RAYWHITE);
            continue;
        }

        // Legs (two pairs, moving opposite).
        for (int k = 0; k < 2; k++) {
            float lx = c.x + (k == 0 ? 12.0f : -12.0f) * f;
            float s = (k == 0 ? step : -step);
            DrawLineEx({ lx, c.y + 4.0f }, { lx + s, bottom }, 4.0f, dark);
            DrawLineEx({ lx + 4.0f, c.y + 4.0f }, { lx + 4.0f - s, bottom }, 4.0f, fur);
        }
        // Tail: up and wagging while hunting, down when scared or resting.
        bool tailUp = w.state == WolfState::Chase || w.state == WolfState::Howl;
        Vector2 tailBase = { c.x - 20.0f * f, c.y - 4.0f };
        Vector2 tailTip = tailUp ? Vector2{ tailBase.x - 12.0f * f, tailBase.y - 12.0f + step * 0.5f }
                                 : Vector2{ tailBase.x - 10.0f * f, tailBase.y + 12.0f };
        DrawLineEx(tailBase, tailTip, 6.0f, fur);
        // Body, with a dark outline so it stands out from rock and sky.
        DrawEllipse((int)c.x, (int)c.y, 24, 13, outline);
        DrawEllipse((int)c.x, (int)c.y, 22, 11, fur);
        DrawEllipse((int)c.x, (int)(c.y + 4), 15, 5, belly);
        // Head: up for a howl, forward otherwise.
        bool howling = w.state == WolfState::Howl;
        Vector2 head = howling ? Vector2{ c.x + 18.0f * f, c.y - 16.0f } : Vector2{ c.x + 22.0f * f, c.y - 8.0f };
        DrawCircleV(head, 11.0f, outline);
        DrawCircleV(head, 9.0f, fur);
        // Ears: pointy, flat back when scared.
        bool scared = w.state == WolfState::Scared;
        for (int k = 0; k < 2; k++) {
            float ex = head.x + (k == 0 ? -4.0f : 3.0f) * f;
            Vector2 a = { ex - 3.0f, head.y - 5.0f }, b = { ex + 3.0f, head.y - 5.0f };
            Vector2 tip = scared ? Vector2{ ex - 8.0f * f, head.y - 7.0f } : Vector2{ ex, head.y - 15.0f };
            DrawTriangle(a, b, tip, dark);
            DrawTriangle(b, a, tip, dark);
        }
        // Snout.
        Vector2 snout = howling ? Vector2{ head.x + 6.0f * f, head.y - 9.0f } : Vector2{ head.x + 10.0f * f, head.y + 2.0f };
        DrawLineEx(head, snout, 8.0f, fur);
        DrawCircleV(snout, 2.5f, BLACK);  // nose
        // Eye: yellow, narrowed while hunting.
        Vector2 eye = { head.x + 3.0f * f, head.y - 2.0f };
        DrawCircleV(eye, 2.6f, { 240, 200, 60, 255 });
        DrawCircleV({ eye.x + 0.8f * f, eye.y }, 1.2f, BLACK);
        if (w.state == WolfState::Chase) {
            DrawLineEx({ eye.x - 4.0f * f, eye.y - 5.0f }, { eye.x + 3.0f * f, eye.y - 3.0f }, 2.0f, dark);
        }
        if (w.state == WolfState::Rest) {  // asleep at the den
            float t = (float)GetTime();
            for (int i = 0; i < 3; i++) {
                float k = fmodf(t * 0.6f + i / 3.0f, 1.0f);
                DrawUI("z", (int)(head.x + 6 + k * 14), (int)(head.y - 16 - k * 26), 12 + i * 3, Fade(dark, 1.0f - k));
            }
        }
        if (howling) DrawUI("Awoo!", (int)(head.x - 18), (int)(head.y - 34), 14, dark);
        if (scared && w.timer < 0.8f) DrawUI("Yip!", (int)(head.x - 12), (int)(head.y - 30), 14, dark);
    }
}

void SpawnWolfNear(Wolves& wolves, Vector2 pos, int side, const Level& level) {
    int baseCol = (int)floorf(pos.x / TILE) + side * 5;
    int baseRow = (int)floorf(pos.y / TILE);
    for (int d = 0; d < 8; d++) {
        int col = baseCol + side * d;
        for (int i = 0; i <= 12; i++) {
            int row = baseRow + ((i % 2) ? (i + 1) / 2 : -(i / 2));
            if (!IsSolidTile(level, col, row) && IsSolidTile(level, col, row + 1)) {
                Wolf wolf = MakeWolf({ col * TILE + TILE * 0.5f, (row + 1) * TILE - cfg::WOLF_H * 0.5f - 1.0f });
                wolf.state = WolfState::Howl;
                wolves.wolves.push_back(wolf);
                return;
            }
        }
    }
}
