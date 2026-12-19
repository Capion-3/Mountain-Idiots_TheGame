#include "physics.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

void IntegrateBody(Body& b, float h) {
    b.prev = b.pos;
    if (b.invMass <= 0.0f) return;
    b.vel.y += cfg::GRAVITY * h;
    b.pos = Vector2Add(b.pos, Vector2Scale(b.vel, h));
}

void UpdateBodyVelocity(Body& b, float h) {
    if (b.invMass <= 0.0f) {
        b.vel = { 0.0f, 0.0f };
        return;
    }
    b.vel = Vector2Scale(Vector2Subtract(b.pos, b.prev), 1.0f / h);
}

bool ResolveBoxVsRect(Vector2& c, Vector2 half, const Rectangle& r, Contacts& contacts) {
    float overlapX = fminf(c.x + half.x, r.x + r.width) - fmaxf(c.x - half.x, r.x);
    float overlapY = fminf(c.y + half.y, r.y + r.height) - fmaxf(c.y - half.y, r.y);
    if (overlapX <= 0.0f || overlapY <= 0.0f) return false;

    // Push out along the axis of least penetration.
    if (overlapX < overlapY) {
        if (c.x < r.x + r.width * 0.5f) { c.x -= overlapX; contacts.wallRight = true; }
        else                            { c.x += overlapX; contacts.wallLeft  = true; }
    } else {
        if (c.y < r.y + r.height * 0.5f) { c.y -= overlapY; contacts.ground  = true; }
        else                             { c.y += overlapY; contacts.ceiling = true; }
    }
    return true;
}

bool ResolvePointVsRect(Vector2& p, float radius, const Rectangle& r, Vector2* normal, float* depth) {
    float left   = r.x - radius;
    float right  = r.x + r.width + radius;
    float top    = r.y - radius;
    float bottom = r.y + r.height + radius;
    if (p.x <= left || p.x >= right || p.y <= top || p.y >= bottom) return false;

    float dl = p.x - left, dr = right - p.x, dt = p.y - top, db = bottom - p.y;
    float m = fminf(fminf(dl, dr), fminf(dt, db));
    *depth = m;
    if      (m == dt) { p.y = top;    *normal = {  0.0f, -1.0f }; }
    else if (m == db) { p.y = bottom; *normal = {  0.0f,  1.0f }; }
    else if (m == dl) { p.x = left;   *normal = { -1.0f,  0.0f }; }
    else              { p.x = right;  *normal = {  1.0f,  0.0f }; }
    return true;
}
