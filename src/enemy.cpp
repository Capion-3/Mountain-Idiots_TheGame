#include "enemy.h"
#include "sprites.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

static const Vector2 HALF = { cfg::KABOOMER_SIZE * 0.5f, cfg::KABOOMER_SIZE * 0.5f };

Kaboomer MakeKaboomer(Vector2 pos) {
    Kaboomer k;
    k.pos = pos;
    k.vel = { 0.0f, 0.0f };
    k.spawn = pos;
    k.lookAt = { pos.x + 100.0f, pos.y };
    return k;
}

// Is there ground just ahead of the feet in this direction?
static bool GroundAhead(const Level& level, Vector2 pos, int dir) {
    return IsSolidAt(level, { pos.x + dir * (HALF.x + 4.0f), pos.y + HALF.y + 4.0f });
}

static bool WallAhead(const Level& level, Vector2 pos, int dir) {
    return IsSolidAt(level, { pos.x + dir * (HALF.x + 3.0f), pos.y });
}

// Can it see this point? Range check plus no rock in between.
static bool CanSee(const Level& level, Vector2 from, Vector2 to) {
    float dist = Vector2Distance(from, to);
    if (dist > cfg::KABOOMER_SIGHT_RANGE) return false;
    int steps = (int)(dist / 8.0f);
    for (int i = 1; i < steps; i++) {
        if (IsSolidAt(level, Vector2Lerp(from, to, (float)i / steps))) return false;
    }
    return true;
}

static bool Touching(const Kaboomer& k, const Player& p) {
    float reachX = (cfg::KABOOMER_SIZE + PlayerSize(p)) * 0.5f + 2.0f;
    float reachY = reachX;
    return fabsf(k.pos.x - p.body.pos.x) < reachX && fabsf(k.pos.y - p.body.pos.y) < reachY && NearInDepth(k.z, p.body.z);
}

static float Approach(float value, float target, float maxDelta) {
    if (value < target) return fminf(value + maxDelta, target);
    return fmaxf(value - maxDelta, target);
}

static void Explode(Kaboomer& k, const PlayerList& ps) {
    k.state = KaboomerState::Exploded;
    k.timer = 0.0f;
    k.blasted = true;
    for (int i = 0; i < ps.count; i++) LaunchPlayer(ps[i], k.pos, k.z);
}

void IgniteKaboomer(Kaboomer& k) {
    if (k.state == KaboomerState::Exploded || k.state == KaboomerState::Fuse) return;
    k.state = KaboomerState::Fuse;
    k.timer = cfg::KABOOMER_FUSE_TIME - 0.12f;  // almost no fuse left
}

static void SetState(Kaboomer& k, KaboomerState s) {
    k.state = s;
    k.timer = 0.0f;
}

void UpdateKaboomer(Kaboomer& k, const PlayerList& ps, const Level& level, float dt) {
    if (k.state == KaboomerState::Exploded) {
        k.timer += dt;
        if (k.timer > cfg::KABOOMER_RESPAWN_TIME) k = MakeKaboomer(k.spawn);
        return;
    }
    k.timer += dt;

    // Who can it see? The nearest visible player is the target.
    Vector2 eye = { k.pos.x, k.pos.y - 6.0f };
    // The nearest player it can see is the target.
    const Player* target = nullptr;
    for (int i = 0; i < ps.count; i++) {
        if (!CanSee(level, eye, ps[i].body.pos)) continue;
        if (!target || Vector2Distance(k.pos, ps[i].body.pos) < Vector2Distance(k.pos, target->body.pos)) target = &ps[i];
    }
    if (target) { k.unseenTime = 0.0f; k.lookAt = target->body.pos; }
    else        { k.unseenTime += dt; }

    float targetSpeed = 0.0f;
    float accel = cfg::KABOOMER_RUSH_ACCEL;

    switch (k.state) {
        case KaboomerState::Calm:
            // Stroll, turning around at ledges and walls.
            if (!GroundAhead(level, k.pos, k.facing) || WallAhead(level, k.pos, k.facing)) k.facing = -k.facing;
            targetSpeed = k.facing * cfg::KABOOMER_PATROL_SPEED;
            accel = 400.0f;
            k.lookAt = { k.pos.x + k.facing * 100.0f, k.pos.y };
            if (target) SetState(k, KaboomerState::Alert);
            break;

        case KaboomerState::Alert:
            // Freeze and glare (gives you a moment to react).
            targetSpeed = 0.0f;
            if (target) k.facing = (target->body.pos.x < k.pos.x) ? -1 : 1;
            if (k.timer >= cfg::KABOOMER_ALERT_TIME) SetState(k, KaboomerState::Rush);
            break;

        case KaboomerState::Rush:
            if (k.unseenTime > cfg::KABOOMER_FORGET_TIME) { SetState(k, KaboomerState::Calm); break; }
            if (target) {
                // A charging bull: when you dodge it keeps going for a moment
                // before it brakes and turns around.
                int toTarget = (target->body.pos.x < k.pos.x) ? -1 : 1;
                bool charging = fabsf(k.vel.x) > 60.0f;
                if (toTarget != k.facing && charging) {
                    k.overshoot += dt;
                    if (k.overshoot >= cfg::KABOOMER_OVERSHOOT_TIME) k.facing = toTarget;
                } else {
                    k.facing = toTarget;
                    k.overshoot = 0.0f;
                }
            }
            if (target) k.z = ChaseDepth(k.z, target->body.z, cfg::KABOOMER_RUSH_SPEED * 0.5f, dt);  // and in depth
            // Charge, but brake for ledges: momentum can still carry it over.
            targetSpeed = GroundAhead(level, k.pos, k.facing) ? k.facing * cfg::KABOOMER_RUSH_SPEED : 0.0f;
            for (int i = 0; i < ps.count; i++)
                if (Touching(k, ps[i])) { SetState(k, KaboomerState::Fuse); break; }
            break;

        case KaboomerState::Fuse:
            targetSpeed = 0.0f;  // skids to a stop while blinking
            if (k.timer >= cfg::KABOOMER_FUSE_TIME) { Explode(k, ps); return; }
            break;

        case KaboomerState::Exploded:
            break;
    }

    // Anger eases in and out (drives the eye size and the brow).
    bool angry = k.state == KaboomerState::Alert || k.state == KaboomerState::Rush || k.state == KaboomerState::Fuse;
    k.anger = Approach(k.anger, angry ? 1.0f : 0.0f, dt * 6.0f);

    // Movement: speeding up and braking take time, so it skids.
    k.vel.x = Approach(k.vel.x, targetSpeed, accel * dt);
    k.walkPhase += dt * fabsf(k.vel.x) * 0.12f;
    k.vel.y += cfg::GRAVITY * dt;
    k.pos = Vector2Add(k.pos, Vector2Scale(k.vel, dt));
    CollideBox(level, k.pos, k.vel, { cfg::KABOOMER_SIZE, cfg::KABOOMER_SIZE });

    // Skidded off the mountain: gone until it respawns.
    if (k.pos.y > (level.height + 10) * TILE) {
        SetState(k, KaboomerState::Exploded);
        k.blasted = false;
    }
}

void DrawKaboomer(const Kaboomer& k) {
    if (k.state == KaboomerState::Exploded) {
        if (!k.blasted) return;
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
    bool blinkWhite = false;  // while the fuse burns it blinks, faster and faster
    if (k.state == KaboomerState::Fuse) {
        float blinkRate = 6.0f + 20.0f * (k.timer / cfg::KABOOMER_FUSE_TIME);
        blinkWhite = fmodf(k.timer * blinkRate, 1.0f) < 0.5f;
    }

    if (Sprites().loaded) {
        // Pixel art (Josefine): 20x16 face + 20x4 legs, drawn 2x, feet on the ground.
        // The mood (anger) picks the face; the pupil is drawn here so it can look at you.
        const SpriteSet& art = Sprites();
        float footY = k.pos.y + s * 0.5f;
        Vector2 faceTL = { k.pos.x - 20.0f, footY - 40.0f };
        bool flip = k.facing < 0;
        bool stepping = fabsf(k.vel.x) > 5.0f && sinf(k.walkPhase) < 0.0f;
        DrawArt(art.kaboomerLegs[stepping ? 1 : 0], { faceTL.x, footY - 8.0f }, flip);
        KaboomerFace face = KaboomerFaceFor(k.anger, blinkWhite);
        DrawArt(art.kaboomer[(int)face], faceTL, flip);
        bool angry = face == KaboomerFace::Angry || face == KaboomerFace::AngryFlash;
        int size = angry ? 3 : 2;                    // art pixels
        int col = flip ? 19 - 9 - (size - 1) : 9;    // pupil column in the sprite
        Vector2 eye = { faceTL.x + 20.0f, faceTL.y + 17.0f };
        Vector2 off = KaboomerPupilOffset(eye, k.lookAt, k.anger);
        DrawRectangle((int)(faceTL.x + col * ART_SCALE + off.x), (int)(faceTL.y + 8 * ART_SCALE + off.y),
                      (int)(size * ART_SCALE), (int)(size * ART_SCALE), { 42, 34, 48, 255 });
        return;
    }

    const Color body = ColorLerp({ 150, 80, 170, 255 }, { 190, 60, 110, 255 }, k.anger);

    // Two legs: swing back and forth while walking.
    float swing = sinf(k.walkPhase) * 7.0f;
    Vector2 hipL = { k.pos.x - s * 0.22f, k.pos.y + s * 0.3f };
    Vector2 hipR = { k.pos.x + s * 0.22f, k.pos.y + s * 0.3f };
    float footY = k.pos.y + s * 0.5f;
    DrawLineEx(hipL, { hipL.x + swing, footY }, 5.0f, DARKGRAY);
    DrawLineEx(hipR, { hipR.x - swing, footY }, 5.0f, DARKGRAY);

    // Body sits on the legs. While the fuse burns it blinks, faster and faster.
    Rectangle r = { k.pos.x - s * 0.5f, k.pos.y - s * 0.5f - 4.0f, s, s * 0.8f };
    Color c = blinkWhite ? WHITE : body;
    DrawRectangleRec(r, c);
    DrawRectangleLinesEx(r, 2.0f, ColorBrightness(body, -0.4f));

    // One big eye. It grows when angry and the pupil looks at its target.
    float eyeR = 7.0f + 4.0f * k.anger;
    Vector2 eye = { k.pos.x + k.facing * s * 0.12f, r.y + r.height * 0.45f };
    Vector2 look = Vector2Subtract(k.lookAt, eye);
    if (Vector2Length(look) > 0.01f) look = Vector2Scale(Vector2Normalize(look), eyeR * 0.45f);
    DrawCircleV(eye, eyeR, WHITE);
    DrawCircleV(Vector2Add(eye, look), 2.5f + 1.0f * k.anger, BLACK);

    // Angry brow: slants down toward the middle, slides in as anger rises.
    if (k.anger > 0.05f) {
        float lift = eyeR + 3.0f;
        Vector2 outer = { eye.x - k.facing * (eyeR + 2.0f), eye.y - lift - 4.0f * k.anger };
        Vector2 inner = { eye.x + k.facing * (eyeR + 2.0f), eye.y - lift + 3.0f * k.anger };
        DrawLineEx(outer, inner, 4.0f, Fade(BLACK, k.anger));
    }
}

void LaunchPlayer(Player& p, Vector2 blastCenter, float blastZ) {
    // Arrow from the bomb to the player, and how long it is (depth included).
    Vector2 offset = Vector2Subtract(p.body.pos, blastCenter);
    float dz = p.body.z - blastZ;
    float distance = sqrtf(offset.x * offset.x + offset.y * offset.y + dz * dz);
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
    if (distance > 0.001f) p.body.vz += dz / distance * strength * 0.5f;  // and away in depth
}
