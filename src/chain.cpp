#include "chain.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

void ResetChain(Chain& c, Vector2 a, Vector2 b, float za, float zb) {
    const int interior = cfg::CHAIN_SEGMENTS - 1;
    const float invMass = interior / cfg::CHAIN_MASS;
    c.links.assign(interior, Body{});
    c.length = cfg::CHAIN_LENGTH;
    for (int i = 0; i < interior; i++) {
        Vector2 p = Vector2Lerp(a, b, (float)(i + 1) / cfg::CHAIN_SEGMENTS);
        float z = za + (zb - za) * (float)(i + 1) / cfg::CHAIN_SEGMENTS;
        c.links[i] = { p, p, { 0.0f, 0.0f }, invMass, z, z, 0.0f };
    }
}

void IntegrateChain(Chain& c, float h) {
    for (Body& link : c.links) IntegrateBody(link, h);
}

// Body i along the whole chain: 0 = a, 1..N-1 = links, N = b.
static Body& At(Chain& c, Body& a, Body& b, int i) {
    if (i == 0) return a;
    if (i == cfg::CHAIN_SEGMENTS) return b;
    return c.links[i - 1];
}

// One XPBD distance constraint that only resists stretching (a chain goes slack).
static void SolveLink(Body& p, Body& q, float restLength, float alphaTilde) {
    float w = p.invMass + q.invMass;
    if (w <= 0.0f) return;
    Vector2 d = Vector2Subtract(p.pos, q.pos);
    float dz = p.z - q.z;
    float len = sqrtf(d.x * d.x + d.y * d.y + dz * dz);
    float C = len - restLength;
    if (C <= 0.0f || len < 1e-6f) return;

    float dLambda = -C / (w + alphaTilde);
    Vector2 n = Vector2Scale(d, 1.0f / len);
    float nz = dz / len;
    p.pos = Vector2Add(p.pos, Vector2Scale(n, dLambda * p.invMass));
    q.pos = Vector2Subtract(q.pos, Vector2Scale(n, dLambda * q.invMass));
    p.z += nz * dLambda * p.invMass;
    q.z -= nz * dLambda * q.invMass;
}

void SolveChain(Chain& c, Body& a, Body& b, float h) {
    // Shorter links are stiffer, like a real rope: a reeled-in chain stretches
    // by the same fraction under a hanging partner as a full one.
    const float alphaTilde = cfg::CHAIN_COMPLIANCE * (c.length / cfg::CHAIN_LENGTH) / (h * h);
    const int N = cfg::CHAIN_SEGMENTS;
    const float segment = c.length / N;

    for (int iter = 0; iter < cfg::CHAIN_ITERATIONS; iter++) {
        // Alternate direction so neither end is favoured.
        if (iter % 2 == 0) {
            for (int i = 0; i < N; i++) SolveLink(At(c, a, b, i), At(c, a, b, i + 1), segment, alphaTilde);
        } else {
            for (int i = N - 1; i >= 0; i--) SolveLink(At(c, a, b, i), At(c, a, b, i + 1), segment, alphaTilde);
        }
    }

    // Hard cap: the players can never be further apart than the max stretch.
    // Always of the full length: shrinking it while hauling would make it
    // snap tight like a whip.
    SolveLink(a, b, cfg::CHAIN_LENGTH * (1.0f + cfg::CHAIN_MAX_STRETCH), 0.0f);
}

void CollideChain(Chain& c, const Level& level) {
    for (Body& link : c.links) {
        link.z = ClampDepth(link.z, 0.0f);
        Vector2 n;
        float depth;
        {
            if (!ResolvePointVsRock(level, link.pos, cfg::CHAIN_LINK_RADIUS, &n, &depth)) continue;
            // Coulomb friction: the harder the link is pressed in (depth), the more
            // of its sliding along the surface we cancel. Never more than all of it.
            Vector2 moved = Vector2Subtract(link.pos, link.prev);
            Vector2 slide = Vector2Subtract(moved, Vector2Scale(n, Vector2DotProduct(moved, n)));
            float slideLen = Vector2Length(slide);
            if (slideLen < 1e-6f) continue;
            float cancel = fminf(1.0f, cfg::CHAIN_FRICTION * depth / slideLen);
            link.pos = Vector2Subtract(link.pos, Vector2Scale(slide, cancel));
        }
    }
}

void UpdateChainVelocities(Chain& c, Body& a, Body& b, float h) {
    const float drag = fmaxf(0.0f, 1.0f - cfg::CHAIN_LINK_DRAG * h);
    for (Body& link : c.links) {
        UpdateBodyVelocity(link, h);
        link.vel = Vector2Scale(link.vel, drag);
        link.vz *= drag;
    }

    // Damping between the players while the chain is taut, so a fall ends in a
    // couple of soft bounces instead of bungee-ing forever.
    float w = a.invMass + b.invMass;
    Vector2 d = Vector2Subtract(b.pos, a.pos);
    float dz = b.z - a.z;
    float dist = BodyDistance(a, b);
    if (w <= 0.0f || dist < c.length) return;

    Vector2 n = Vector2Scale(d, 1.0f / dist);
    float nz = dz / dist;
    float relVel = Vector2DotProduct(Vector2Subtract(b.vel, a.vel), n) + (b.vz - a.vz) * nz;
    float impulse = relVel * fminf(1.0f, cfg::CHAIN_DAMPING * h);
    a.vel = Vector2Add(a.vel, Vector2Scale(n, impulse * a.invMass / w));
    b.vel = Vector2Subtract(b.vel, Vector2Scale(n, impulse * b.invMass / w));
    a.vz += nz * impulse * a.invMass / w;
    b.vz -= nz * impulse * b.invMass / w;
}

float ChainPathLength(const Chain& c, const Body& a, const Body& b) {
    float total = 0.0f;
    const Body* prev = &a;
    for (const Body& link : c.links) {
        total += BodyDistance(*prev, link);
        prev = &link;
    }
    return total + BodyDistance(*prev, b);
}

float ChainStretch(const Chain& c, const Body& a, const Body& b) {
    return ChainPathLength(c, a, b) / c.length;
}

void DrawChain(const Chain& c, const Body& a, const Body& b) {
    // Tint the chain red as it stretches past its rest length.
    float t = Clamp((ChainStretch(c, a, b) - 1.0f) / cfg::CHAIN_MAX_STRETCH, 0.0f, 1.0f);
    Color base  = ColorLerp({ 70, 70, 80, 255 }, { 200, 60, 50, 255 }, t);
    Color light = ColorLerp(GRAY, { 235, 120, 100, 255 }, t);

    Vector2 prev = a.pos;
    for (const Body& link : c.links) {
        DrawLineEx(prev, link.pos, 4.0f, base);
        prev = link.pos;
    }
    DrawLineEx(prev, b.pos, 4.0f, base);
    for (size_t i = 0; i < c.links.size(); i++) {
        DrawCircleV(c.links[i].pos, cfg::CHAIN_LINK_RADIUS + 0.5f, (i % 2) ? light : base);
    }
}
