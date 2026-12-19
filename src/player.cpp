#include "player.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

static const Vector2 HALF = { cfg::PLAYER_SIZE * 0.5f, cfg::PLAYER_SIZE * 0.5f };

PlayerInput ReadPlayerInput(const PlayerControls& c) {
    PlayerInput in;
    if (IsKeyDown(c.left))  in.move -= 1.0f;
    if (IsKeyDown(c.right)) in.move += 1.0f;
    in.jumpPressed = IsKeyPressed(c.jump);
    in.gripHeld    = IsKeyDown(c.grip);

    if (IsGamepadAvailable(c.gamepad)) {
        const int g = c.gamepad;
        float stick = GetGamepadAxisMovement(g, GAMEPAD_AXIS_LEFT_X);
        if (fabsf(stick) > 0.2f) in.move += stick;
        if (IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  in.move -= 1.0f;
        if (IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) in.move += 1.0f;
        in.jumpPressed |= IsGamepadButtonPressed(g, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        in.gripHeld    |= IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_TRIGGER_1) ||
                          IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_TRIGGER_2) ||
                          IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
    }
    in.move = Clamp(in.move, -1.0f, 1.0f);
    return in;
}

void ResetPlayer(Player& p, Vector2 pos) {
    p.body = { pos, pos, { 0.0f, 0.0f }, 1.0f / cfg::PLAYER_MASS };
    p.contacts = {};
    p.gripping = false;
    p.jumpBuffer = 0.0f;
    p.regripCooldown = 0.0f;
    p.input = {};
}

void SetPlayerInput(Player& p, const PlayerInput& in) {
    p.input.move = in.move;
    p.input.gripHeld = in.gripHeld;
    if (in.jumpPressed) p.jumpBuffer = cfg::JUMP_BUFFER;
}

static float Approach(float value, float target, float maxDelta) {
    if (value < target) return fminf(value + maxDelta, target);
    return fmaxf(value - maxDelta, target);
}

void PlayerPreStep(Player& p, const Level& level, bool chainTaut, float dt) {
    const PlayerInput& in = p.input;
    p.jumpBuffer     = fmaxf(p.jumpBuffer - dt, 0.0f);
    p.regripCooldown = fmaxf(p.regripCooldown - dt, 0.0f);

    // --- Grip: hold the button while touching any surface to lock in place.
    bool touching = TouchingSolid(level, p.body.pos, HALF, cfg::GRIP_REACH);
    if (in.gripHeld && !p.gripping && touching && p.regripCooldown <= 0.0f) {
        p.gripping = true;
        p.gripPos = p.body.pos;
    }
    if (!in.gripHeld && p.gripping) {
        p.gripping = false;
        p.body.vel = { 0.0f, 0.0f };
    }

    // --- Jump: from the ground, or off a grip (kicks away from walls).
    if (p.jumpBuffer > 0.0f && (p.contacts.ground || p.gripping)) {
        if (p.gripping) {
            int wall = WallSide(level, p.body.pos, HALF, cfg::GRIP_REACH);
            p.gripping = false;
            p.regripCooldown = cfg::REGRIP_COOLDOWN;
            p.body.vel.x = -wall * cfg::WALL_JUMP_PUSH;
        }
        p.body.vel.y = -cfg::JUMP_SPEED;
        p.jumpBuffer = 0.0f;
        p.contacts.ground = false;
    }

    if (p.gripping) {
        p.body.invMass = 0.0f;  // an anchor: the chain can't move us
        p.body.pos = p.gripPos;
        p.body.vel = { 0.0f, 0.0f };
        return;
    }
    p.body.invMass = 1.0f / cfg::PLAYER_MASS;

    // --- Walking / air steering. Acceleration-based, so the chain can still
    // drag you around and swings keep their momentum.
    float& vx = p.body.vel.x;
    if (p.contacts.ground) {
        float target = in.move * cfg::GROUND_SPEED;
        float accel = (in.move != 0.0f) ? cfg::GROUND_ACCEL : cfg::GROUND_FRICTION;
        vx = Approach(vx, target, accel * dt);
    } else if (in.move != 0.0f) {
        // Hanging on a taut chain you can pump a swing much harder than you
        // can steer a normal jump.
        float accel = chainTaut ? cfg::SWING_ACCEL : cfg::AIR_ACCEL;
        float maxSpeed = chainTaut ? cfg::SWING_MAX_SPEED : cfg::AIR_MAX_SPEED;
        if (vx * in.move < maxSpeed) {
            vx += in.move * accel * dt;
            if (vx * in.move > maxSpeed) vx = in.move * maxSpeed;
        }
    }
}

void CollidePlayer(Player& p, const Level& level) {
    if (p.gripping) return;
    for (const Rectangle& r : level.solids) {
        ResolveBoxVsRect(p.body.pos, HALF, r, p.contacts);
    }
}

void DrawPlayer(const Player& p) {
    Rectangle r = { p.body.pos.x - HALF.x, p.body.pos.y - HALF.y, cfg::PLAYER_SIZE, cfg::PLAYER_SIZE };
    DrawRectangleRec(r, p.color);
    DrawRectangleLinesEx(r, 3.0f, ColorBrightness(p.color, -0.4f));
    if (p.gripping) {
        DrawRectangleLinesEx({ r.x - 4, r.y - 4, r.width + 8, r.height + 8 }, 2.0f, WHITE);
    }
}
