#include "gull.h"
#include "sprites.h"  // pixel art (Josefine)

#include <cmath>
#include <vector>

#include "config.h"
#include "raymath.h"

static float RandomInterval() {
    float t = (float)GetRandomValue(0, 1000) / 1000.0f;
    return cfg::GULL_MIN_INTERVAL + t * (cfg::GULL_MAX_INTERVAL - cfg::GULL_MIN_INTERVAL);
}

Gulls MakeGulls(const Level& level) {
    Gulls g;
    for (Vector2 p : level.gullLanes) g.lanes.push_back({ p.y, 2.0f + RandomInterval() * 0.5f });
    return g;
}

Gull MakeGull(Vector2 pos, int dir) {
    Gull g;
    g.pos = pos;
    g.vel = { dir * cfg::GULL_SPEED, 0.0f };
    g.flap = (float)GetRandomValue(0, 628) / 100.0f;
    return g;
}

// The part of the world the camera shows.
static Rectangle View(const Camera2D& cam) {
    float zoom = cam.zoom > 0.0f ? cam.zoom : 1.0f;
    float left = cam.target.x - cam.offset.x / zoom;
    float top = cam.target.y - cam.offset.y / zoom;
    return { left, top, cfg::SCREEN_W / zoom, cfg::SCREEN_H / zoom };
}

static void HitPlayer(Player& p, Vector2 from, Effects& fx) {
    SpawnFart(fx, p.body.pos, { 0.0f, -1.0f });
    float side = (p.body.pos.x >= from.x) ? 1.0f : -1.0f;
    p.body.vel = Vector2Add(p.body.vel, { side * cfg::BOMB_KNOCKBACK, cfg::BOMB_KNOCKBACK * 0.5f });
    if (p.gripping) { p.gripping = false; p.regripCooldown = cfg::REGRIP_COOLDOWN; }
    p.swinging = false;
    p.aiming = false;
}

// Would a bomb dropped now land on this player?
static bool WouldHit(const Gull& g, const Player& p) {
    float dy = p.body.pos.y - (g.pos.y + 10.0f);  // the bomb starts just under the gull
    if (dy < 40.0f || dy > 900.0f) return false;
    float t = sqrtf(2.0f * dy / cfg::BOMB_GRAVITY);
    float landX = g.pos.x + g.vel.x * 0.6f * t;
    return fabsf(landX - p.body.pos.x) < cfg::GULL_AIM_SLACK && NearInDepth(g.z, p.body.z);
}

static void Shoot(Gull& g, Effects& fx) {
    g.shot = true;
    g.vel = { g.vel.x * 0.3f, -120.0f };
    SpawnFeathers(fx, g.pos);
}

static float DistToSegment(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float len2 = Vector2DotProduct(ab, ab);
    if (len2 < 1e-6f) return Vector2Distance(p, a);
    float t = Clamp(Vector2DotProduct(Vector2Subtract(p, a), ab) / len2, 0.0f, 1.0f);
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(ab, t)));
}

void UpdateGulls(Gulls& gulls, const PlayerList& ps, Items& items, Effects& fx,
                 const Camera2D& cam, const Level& level, float dt) {
    Rectangle view = View(cam);

    // Lanes send a gull past now and then, from just off one side of the screen.
    for (GullLane& lane : gulls.lanes) {
        lane.timer -= dt;
        if (lane.timer > 0.0f) continue;
        lane.timer = RandomInterval();
        bool onScreen = lane.y > view.y - 100.0f && lane.y < view.y + view.height;
        if (!onScreen) continue;
        int dir = GetRandomValue(0, 1) ? 1 : -1;
        float x = dir > 0 ? view.x - 60.0f : view.x + view.width + 60.0f;
        gulls.gulls.push_back(MakeGull({ x, lane.y }, dir));
        gulls.spawned++;
    }

    std::vector<Player*> players(ps.p, ps.p + ps.count);
    for (Gull& g : gulls.gulls) {
        g.flap += dt * (g.shot ? 25.0f : 9.0f);
        if (g.shot) {
            g.vel.y += cfg::BOMB_GRAVITY * dt;
        } else {
            g.vel.y = sinf(g.flap * 0.5f) * 20.0f;  // a little bob
            g.dropCooldown = fmaxf(g.dropCooldown - dt, 0.0f);
            // Drifts in depth towards the nearest player, slowly enough to dodge.
            const Player* closest = nullptr;
            for (Player* p : players)
                if (!closest || fabsf(p->body.pos.x - g.pos.x) < fabsf(closest->body.pos.x - g.pos.x)) closest = p;
            if (closest) g.z = ChaseDepth(g.z, closest->body.z, 40.0f, dt);
            for (Player* p : players) {
                if (g.dropCooldown <= 0.0f && WouldHit(g, *p)) {
                    gulls.bombs.push_back({ { g.pos.x, g.pos.y + 10.0f }, { g.vel.x * 0.6f, 0.0f }, g.z });
                    g.dropCooldown = cfg::GULL_DROP_COOLDOWN;
                }
            }
        }
        g.pos = Vector2Add(g.pos, Vector2Scale(g.vel, dt));
        g.traveled += fabsf(g.vel.x) * dt;
    }

    // Arrows in flight and fresh whip cracks shoot gulls down.
    for (size_t i = 0; i < items.arrows.size();) {
        Arrow& a = items.arrows[i];
        bool used = false;
        if (!a.stuck) {
            for (Gull& g : gulls.gulls) {
                if (!g.shot && Vector2Distance(a.pos, g.pos) < cfg::GULL_HIT_RADIUS && NearInDepth(a.z, g.z)) {
                    Shoot(g, fx);
                    used = true;
                    break;
                }
            }
        }
        if (used) items.arrows.erase(items.arrows.begin() + (long)i);
        else i++;
    }
    for (int i = 0; i < ps.count; i++) {
        if (items.lash[i].time < 0.15f) continue;  // only right as it cracks
        for (Gull& g : gulls.gulls) {
            if (!g.shot && DistToSegment(g.pos, players[i]->body.pos, items.lash[i].tip) < cfg::GULL_HIT_RADIUS && NearInDepth(g.z, players[i]->body.z)) Shoot(g, fx);
        }
    }

    // Fart bombs fall, and burst on rock or on a player.
    for (size_t i = 0; i < gulls.bombs.size();) {
        FartBomb& b = gulls.bombs[i];
        b.vel.y += cfg::BOMB_GRAVITY * dt;
        b.pos = Vector2Add(b.pos, Vector2Scale(b.vel, dt));
        bool burst = false;
        for (Player* p : players) {
            float reach = PlayerSize(*p) * 0.5f + 7.0f;  // the player's box plus the bomb
            if (fabsf(b.pos.x - p->body.pos.x) < reach && fabsf(b.pos.y - p->body.pos.y) < reach && NearInDepth(b.z, p->body.z)) {
                HitPlayer(*p, b.pos, fx);
                gulls.hits++;
                burst = true;
                break;
            }
        }
        if (!burst && IsSolidAt(level, b.pos)) {
            SpawnFart(fx, b.pos, { 0.0f, -1.0f });
            burst = true;
        }
        if (b.pos.y > level.height * TILE + 400.0f) burst = true;
        if (burst) gulls.bombs.erase(gulls.bombs.begin() + (long)i);
        else i++;
    }

    // Gone: flew far past the screen, or fell out of sight.
    for (size_t i = 0; i < gulls.gulls.size();) {
        const Gull& g = gulls.gulls[i];
        bool gone = g.traveled > view.width + 400.0f || g.pos.y > view.y + view.height + 200.0f;
        if (gone) gulls.gulls.erase(gulls.gulls.begin() + (long)i);
        else i++;
    }
}

// raylib only draws counter-clockwise triangles; this works for both, so a
// shape can be mirrored with `dir`.
static void Tri(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

void DrawGulls(const Gulls& gulls) {
    for (const FartBomb& b : gulls.bombs) {
        if (Sprites().loaded) {
            DrawArtFeet(Sprites().fartBomb, { b.pos.x, b.pos.y + 10.0f }, 1);
        } else {
            DrawCircleV(b.pos, 7.0f, { 120, 150, 50, 255 });
            DrawCircleV({ b.pos.x - 2.0f, b.pos.y - 2.0f }, 3.0f, { 170, 200, 90, 255 });
        }
        // Stink lines trailing above it.
        for (int k = -1; k <= 1; k++) {
            float wob = sinf((float)GetTime() * 12.0f + k) * 2.0f;
            DrawLineEx({ b.pos.x + k * 4.0f, b.pos.y - 9.0f }, { b.pos.x + k * 4.0f + wob, b.pos.y - 17.0f }, 1.5f,
                       Fade({ 120, 150, 50, 255 }, 0.7f));
        }
    }

    for (const Gull& g : gulls.gulls) {
        int dir = g.vel.x >= 0.0f ? 1 : -1;
        Vector2 c = g.pos;
        if (Sprites().loaded) {  // pixel art (Josefine); the shapes below are the fallback
            int frame = g.shot ? 2 : (sinf(g.flap) > 0.0f ? 0 : 1);
            DrawArtFeet(Sprites().gull[frame], { c.x, c.y + 14.0f }, dir);
            continue;
        }
        float wing = sinf(g.flap) * 10.0f;
        Color wingColor = { 170, 175, 185, 255 };
        // Wings (behind and in front of the body), flapping up and down.
        DrawLineEx({ c.x - 2.0f, c.y - 2.0f }, { c.x - 16.0f * dir, c.y - 4.0f - wing }, 5.0f, wingColor);
        DrawEllipse((int)c.x, (int)c.y, 13, 7, RAYWHITE);                          // body
        Tri({ c.x - 12.0f * dir, c.y - 3.0f }, { c.x - 20.0f * dir, c.y }, { c.x - 12.0f * dir, c.y + 3.0f },
            wingColor);                                                              // tail
        Vector2 head = { c.x + 11.0f * dir, c.y - 5.0f };
        DrawCircleV(head, 6.0f, RAYWHITE);
        Vector2 b0 = { head.x + 5.0f * dir, head.y - 1.0f }, b1 = { head.x + 13.0f * dir, head.y + 1.0f },
                b2 = { head.x + 5.0f * dir, head.y + 3.0f };
        Tri(b0, b1, b2, ORANGE);                                                     // beak
        if (g.shot) {  // knocked out: X eye
            DrawLineEx({ head.x - 2.0f, head.y - 4.0f }, { head.x + 2.0f, head.y }, 1.5f, BLACK);
            DrawLineEx({ head.x + 2.0f, head.y - 4.0f }, { head.x - 2.0f, head.y }, 1.5f, BLACK);
        } else {
            DrawCircleV({ head.x + 2.0f * dir, head.y - 2.0f }, 1.6f, BLACK);
        }
        DrawLineEx({ c.x + 2.0f, c.y - 2.0f }, { c.x - 10.0f * dir, c.y - 6.0f + wing }, 5.0f, wingColor);  // near wing
    }
}
