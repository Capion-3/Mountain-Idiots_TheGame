#include "enemy.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

static const Vector2 HALF = { cfg::KABOOMER_SIZE * 0.5f, cfg::KABOOMER_SIZE * 0.5f };

Kaboomer MakeKaboomer(Vector2 pos) {
    Kaboomer k;
    k.pos = pos;
    k.vel = { 0.0f, 0.0f };
    k.spawn = pos;
    return k;
}

// Is there ground just ahead of the feet in this direction? (So it doesn't walk off ledges.)
static bool GroundAhead(const Level& level, Vector2 pos, int dir) {
    Vector2 probe = { pos.x + dir * (HALF.x + 4.0f), pos.y + HALF.y + 4.0f };
    return IsSolidAt(level, probe);
}

static void Explode(Kaboomer& k, Player& p1, Player& p2) {
    k.state = KaboomerState::Exploded;
    k.timer = 0.0f;
    LaunchPlayer(p1, k.pos);
    LaunchPlayer(p2, k.pos);
}

void UpdateKaboomer(Kaboomer& k, Player& p1, Player& p2, const Level& level, float dt) {
    // Find the nearest player.
    float d1 = Vector2Distance(k.pos, p1.body.pos);
    float d2 = Vector2Distance(k.pos, p2.body.pos);
    const Player& target = (d1 < d2) ? p1 : p2;
    float dist = fminf(d1, d2);

    switch (k.state) {
        case KaboomerState::Walking: {
            k.vel.x = 0.0f;
            if (dist < cfg::KABOOMER_NOTICE_RANGE) {
                k.facing = (target.body.pos.x < k.pos.x) ? -1 : 1;
                if (GroundAhead(level, k.pos, k.facing)) {
                    k.vel.x = k.facing * cfg::KABOOMER_SPEED;
                    k.walkPhase += dt * 12.0f;
                }
            }
            if (dist < cfg::KABOOMER_TRIGGER_RANGE) {
                k.state = KaboomerState::Fuse;
                k.timer = cfg::KABOOMER_FUSE_TIME;
            }
            break;
        }
        case KaboomerState::Fuse:
            k.vel.x = 0.0f;
            k.timer -= dt;
            if (k.timer <= 0.0f) Explode(k, p1, p2);
            break;

        case KaboomerState::Exploded:
            k.timer += dt;
            if (k.timer > cfg::KABOOMER_RESPAWN_TIME) k = MakeKaboomer(k.spawn);
            return;  // nothing to move or collide while it's gone
    }

    // Simple gravity + collision with the level.
    k.vel.y += cfg::GRAVITY * dt;
    k.pos = Vector2Add(k.pos, Vector2Scale(k.vel, dt));
    CollideBox(level, k.pos, k.vel, { cfg::KABOOMER_SIZE, cfg::KABOOMER_SIZE });
}

void DrawKaboomer(const Kaboomer& k) {
    if (k.state == KaboomerState::Exploded) {
        // Expanding, fading blast ring for a moment after the bang.
        float t = k.timer / 0.35f;
        if (t < 1.0f) {
            float radius = cfg::KABOOMER_BLAST_RADIUS * (0.3f + 0.7f * t);
            DrawCircleV(k.pos, radius, Fade(ORANGE, 0.5f * (1.0f - t)));
            DrawCircleLinesV(k.pos, radius, Fade(RED, 1.0f - t));
        }
        return;
    }

    const float s = cfg::KABOOMER_SIZE;
    const Color body = { 150, 80, 170, 255 };

    // Two legs: swing back and forth while walking.
    float swing = sinf(k.walkPhase) * 7.0f;
    Vector2 hipL = { k.pos.x - s * 0.22f, k.pos.y + s * 0.3f };
    Vector2 hipR = { k.pos.x + s * 0.22f, k.pos.y + s * 0.3f };
    float footY = k.pos.y + s * 0.5f;
    DrawLineEx(hipL, { hipL.x + swing, footY }, 5.0f, DARKGRAY);
    DrawLineEx(hipR, { hipR.x - swing, footY }, 5.0f, DARKGRAY);

    // Body sits on the legs. While the fuse burns it blinks, faster and faster.
    Rectangle r = { k.pos.x - s * 0.5f, k.pos.y - s * 0.5f - 4.0f, s, s * 0.8f };
    Color c = body;
    if (k.state == KaboomerState::Fuse) {
        float blinkRate = 4.0f + 16.0f * (1.0f - k.timer / cfg::KABOOMER_FUSE_TIME);
        if (fmodf(k.timer * blinkRate, 1.0f) < 0.5f) c = WHITE;
    }
    DrawRectangleRec(r, c);
    DrawRectangleLinesEx(r, 2.0f, ColorBrightness(body, -0.4f));

    // One big eye looking where it walks.
    Vector2 eye = { k.pos.x + k.facing * s * 0.18f, r.y + r.height * 0.4f };
    DrawCircleV(eye, 5.0f, WHITE);
    DrawCircleV(eye, 7.0f, WHITE);

    DrawCircleV({ eye.x + k.facing * 2.0f, eye.y }, 2.5f, BLACK);
    DrawCircleV({ eye.x + k.facing * 2.0f, eye.y }, 2.5f, BLACK);
        

    
}

void LaunchPlayer(Player& p, Vector2 blastCenter) {
    // Arrow from the bomb to the player, and how long it is.
    Vector2 offset = Vector2Subtract(p.body.pos, blastCenter);
    float distance = Vector2Length(offset);
    if (distance > cfg::KABOOMER_BLAST_RADIUS) return;  // out of range

    // The blast knocks you off whatever you were holding on to.
    if (p.gripping) {
        p.gripping = false;
        p.regripCooldown = cfg::REGRIP_COOLDOWN;
    }

    // Direction away from the bomb, tilted upward so you fly into the air.
    Vector2 direction = Vector2Normalize(offset);
    direction.y -= 1.0f;
    direction = Vector2Normalize(direction);

    // Full power right at the bomb, fading to nothing at the edge of the blast.
    float strength = cfg::KABOOMER_BLAST_POWER * (1.0f - distance / cfg::KABOOMER_BLAST_RADIUS);
    p.body.vel = Vector2Add(p.body.vel, Vector2Scale(direction, strength));
}
