#include "physics.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

void IntegrateBody(Body& b, float h) {
    b.prev = b.pos;
    b.prevZ = b.z;
    if (b.invMass <= 0.0f) return;
    b.vel.y += cfg::GRAVITY * h;
    b.pos = Vector2Add(b.pos, Vector2Scale(b.vel, h));
    b.z += b.vz * h;
}

float BodyDistance(const Body& a, const Body& b) {
    float dx = b.pos.x - a.pos.x, dy = b.pos.y - a.pos.y, dz = b.z - a.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

float ClampDepth(float z, float pad) { return fminf(fmaxf(z, pad), cfg::DEPTH - pad); }

float ChaseDepth(float z, float targetZ, float speed, float dt) {
    float step = speed * dt;
    float next = z < targetZ ? fminf(z + step, targetZ) : fmaxf(z - step, targetZ);
    return ClampDepth(next, cfg::DEPTH_PAD);
}

void LimitPushOutSpeed(Body& b, Vector2 before, Vector2 stepVel, float maxSpeed) {
    Vector2 push = Vector2Subtract(b.pos, before);
    float len = Vector2Length(push);
    if (len < 1e-6f) return;
    Vector2 n = Vector2Scale(push, 1.0f / len);
    float limit = fmaxf(Vector2DotProduct(stepVel, n), 0.0f) + maxSpeed;
    float vn = Vector2DotProduct(b.vel, n);
    if (vn > limit) b.vel = Vector2Subtract(b.vel, Vector2Scale(n, vn - limit));
}

void UpdateBodyVelocity(Body& b, float h) {
    if (b.invMass <= 0.0f) {
        b.vel = { 0.0f, 0.0f };
        b.vz = 0.0f;
        return;
    }
    b.vel = Vector2Scale(Vector2Subtract(b.pos, b.prev), 1.0f / h);
    b.vz = (b.z - b.prevZ) / h;
}

static bool RectHitsTile(const Level& level, Rectangle r, bool (*test)(const Level&, int, int)) {
    const float eps = 0.001f;
    int c0 = (int)floorf(r.x / TILE), c1 = (int)floorf((r.x + r.width - eps) / TILE);
    int r0 = (int)floorf(r.y / TILE), r1 = (int)floorf((r.y + r.height - eps) / TILE);
    for (int row = r0; row <= r1; row++)
        for (int col = c0; col <= c1; col++)
            if (test(level, col, row)) return true;
    return false;
}

bool RectHitsGrippable(const Level& level, Rectangle r) {
    return RectHitsTile(level, r, [](const Level& l, int c, int w) { return IsSolidTile(l, c, w) && !IsIceTile(l, c, w); });
}

bool RectHitsIce(const Level& level, Rectangle r) { return RectHitsTile(level, r, IsIceTile); }

bool RectHitsRock(const Level& level, Rectangle r) {
    const float eps = 0.001f;
    int c0 = (int)floorf(r.x / TILE), c1 = (int)floorf((r.x + r.width - eps) / TILE);
    int r0 = (int)floorf(r.y / TILE), r1 = (int)floorf((r.y + r.height - eps) / TILE);
    for (int row = r0; row <= r1; row++) {
        for (int col = c0; col <= c1; col++) {
            if (IsSolidTile(level, col, row)) return true;
        }
    }
    return false;
}

// One push out of the first rock tile the circle overlaps. False if none.
static bool PushOutOnce(const Level& level, Vector2& p, float radius, Vector2* normal, float* depth) {
    int c0 = (int)floorf((p.x - radius) / TILE), c1 = (int)floorf((p.x + radius) / TILE);
    int r0 = (int)floorf((p.y - radius) / TILE), r1 = (int)floorf((p.y + radius) / TILE);
    for (int row = r0; row <= r1; row++) {
        for (int col = c0; col <= c1; col++) {
            if (!IsSolidTile(level, col, row)) continue;
            float left = col * TILE - radius, right = (col + 1) * TILE + radius;
            float top = row * TILE - radius, bottom = (row + 1) * TILE + radius;
            if (p.x <= left || p.x >= right || p.y <= top || p.y >= bottom) continue;

            float best = INFINITY;
            Vector2 n = { 0.0f, -1.0f };
            auto consider = [&](bool open, float dist, Vector2 dir) {
                if (open && dist < best) { best = dist; n = dir; }
            };
            consider(!IsSolidTile(level, col, row - 1), p.y - top,    {  0.0f, -1.0f });
            consider(!IsSolidTile(level, col, row + 1), bottom - p.y, {  0.0f,  1.0f });
            consider(!IsSolidTile(level, col - 1, row), p.x - left,   { -1.0f,  0.0f });
            consider(!IsSolidTile(level, col + 1, row), right - p.x,  {  1.0f,  0.0f });
            if (best == INFINITY) best = p.y - top;  // buried: push up

            p = Vector2Add(p, Vector2Scale(n, best));
            *normal = n;
            *depth = best;
            return true;
        }
    }
    return false;
}

bool ResolvePointVsRock(const Level& level, Vector2& p, float radius, Vector2* normal, float* depth) {
    bool hit = false;
    for (int iter = 0; iter < 3; iter++) {  // a few passes for inside corners
        if (!PushOutOnce(level, p, radius, normal, depth)) break;
        hit = true;
    }
    return hit;
}

bool GroundAheadOf(const Level& level, Vector2 feet, float halfW, int dir) {
    return IsSolidAt(level, { feet.x + dir * (halfW + 6.0f), feet.y + 6.0f });
}

bool FindLanding(const Level& level, Vector2 feet, int dir, int maxTiles, float* landX, float* landY) {
    int col = (int)floorf(feet.x / TILE);
    int floorRow = (int)floorf((feet.y + 4.0f) / TILE);
    for (int d = 1; d <= maxTiles; d++) {
        int c = col + dir * d;
        for (int row = floorRow - 1; row <= floorRow + 6; row++) {  // a step up, or down to 6 tiles
            if (IsSolidTile(level, c, row) && !IsSolidTile(level, c, row - 1) && !IsSolidTile(level, c, row - 2)) {
                // Land a tile in, not on the very edge.
                int landCol = IsSolidTile(level, c + dir, row) ? c + dir : c;
                *landX = landCol * TILE + TILE * 0.5f;
                *landY = row * TILE;  // floor top
                return true;
            }
        }
    }
    return false;
}

bool LeapOrStop(const Level& level, Vector2 pos, float halfH, float halfW, int dir, float jumpSpeed, int maxTiles, Vector2& vel) {
    Vector2 feet = { pos.x, pos.y + halfH };
    if (GroundAheadOf(level, feet, halfW, dir)) return true;  // no ledge: walk on
    float landX, landY;
    if (!FindLanding(level, feet, dir, maxTiles, &landX, &landY)) return false;
    // Time until it comes back down to the landing height (lower = longer flight).
    float drop = landY - feet.y;
    float disc = jumpSpeed * jumpSpeed + 2.0f * cfg::GRAVITY * drop;
    if (disc < 0.0f) return false;  // too high up to reach
    float flight = (jumpSpeed + sqrtf(disc)) / cfg::GRAVITY;
    vel = { (landX - pos.x) / flight, -jumpSpeed };
    return true;
}
