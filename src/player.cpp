#include "player.h"

#include "sprites.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

// Half the player's box, for the rock checks below.
static Vector2 HalfOf(const Player& p) { return { PlayerSize(p) * 0.5f, PlayerSize(p) * 0.5f }; }

// Is there grippable rock (not ice) within `margin` pixels of the player's box?
static bool TouchingRock(const Level& level, Vector2 c, Vector2 half, float margin) {
    return RectHitsGrippable(level, { c.x - half.x - margin, c.y - half.y - margin,
                                 2.0f * (half.x + margin), 2.0f * (half.y + margin) });
}

// Is there rock right under the player's feet?
static bool RockBelow(const Level& level, Vector2 c, Vector2 half) {
    return RectHitsRock(level, { c.x - half.x + 2.0f, c.y + half.y, 2.0f * half.x - 4.0f, cfg::GRIP_REACH });
}

// -1 if there's a wall just left of the player, +1 if just right, 0 if neither.
// The probes are a bit shorter than the box so floors and ceilings don't count.
static int WallSide(const Level& level, Vector2 c, Vector2 half, float margin) {
    float y = c.y - half.y + 4.0f, h = 2.0f * half.y - 8.0f;
    if (RectHitsGrippable(level, { c.x - half.x - margin, y, margin, h })) return -1;  // ice walls can't be climbed
    if (RectHitsGrippable(level, { c.x + half.x, y, margin, h })) return 1;
    return 0;
}

PlayerInput ReadPlayerInput(const PlayerControls& c) {
    PlayerInput in;
    if (IsKeyDown(c.left))  in.move -= 1.0f;
    if (IsKeyDown(c.right)) in.move += 1.0f;
    in.jumpPressed = IsKeyPressed(c.jump);
    in.gripHeld    = IsKeyDown(c.grip);
    in.interactPressed = IsKeyPressed(c.interact);
    in.interactHeld    = IsKeyDown(c.interact);
    in.usePressed = c.use != KEY_NULL && IsKeyPressed(c.use);
    in.useHeld    = c.use != KEY_NULL && IsKeyDown(c.use);
    if (c.back != KEY_NULL && IsKeyDown(c.back))   in.depth += 1.0f;
    if (c.front != KEY_NULL && IsKeyDown(c.front)) in.depth -= 1.0f;

    if (IsGamepadAvailable(c.gamepad)) {
        const int g = c.gamepad;
        float stick = GetGamepadAxisMovement(g, GAMEPAD_AXIS_LEFT_X);
        if (fabsf(stick) > 0.2f) in.move += stick;
        if (IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  in.move -= 1.0f;
        if (IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) in.move += 1.0f;
        float stickY = GetGamepadAxisMovement(g, GAMEPAD_AXIS_LEFT_Y);  // up = further back
        if (fabsf(stickY) > 0.2f) in.depth -= stickY;
        if (IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_FACE_UP))   in.depth += 1.0f;
        if (IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_FACE_DOWN)) in.depth -= 1.0f;
        in.jumpPressed |= IsGamepadButtonPressed(g, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        in.interactPressed |= IsGamepadButtonPressed(g, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT) ||
                              IsGamepadButtonPressed(g, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
        in.interactHeld    |= IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT) ||
                              IsGamepadButtonDown(g, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
        in.usePressed |= IsGamepadButtonPressed(g, GAMEPAD_BUTTON_RIGHT_FACE_UP);
        in.useHeld    |= IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_FACE_UP);
        in.gripHeld    |= IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_TRIGGER_1) ||
                          IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_TRIGGER_2) ||
                          IsGamepadButtonDown(g, GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
    }
    in.move = Clamp(in.move, -1.0f, 1.0f);
    in.depth = Clamp(in.depth, -1.0f, 1.0f);
    return in;
}

void ResetPlayer(Player& p, Vector2 pos) {
    float z = ClampDepth(p.body.z, cfg::DEPTH_PAD);  // keeps its depth (ResetPlayerAt sets one)
    p.body = { pos, pos, { 0.0f, 0.0f }, 1.0f / cfg::PLAYER_MASS, z, z, 0.0f };
    p.contacts = {};
    p.gripping = false;
    p.jumpBuffer = 0.0f;
    p.regripCooldown = 0.0f;
    p.stamina = 1.0f;
    p.climbing = false;
    p.needGripRelease = false;
    p.farts = p.gear.startFarts;  // cabbage backpack (Josefine)
    p.item = ItemKind::None;
    p.itemUses = 0;
    p.usePending = false;
    p.aiming = false;
    p.swinging = false;
    p.airJumpUsed = false;
    p.justFarted = false;
    p.interactPending = false;
    p.interactArmed = false;
    p.interactHeldTime = 0.0f;
    p.grabbing = false;
    p.input = {};
}

void SetPlayerInput(Player& p, const PlayerInput& in) {
    p.input.move = in.move;
    p.input.depth = in.depth;
    if (in.move < -0.1f) p.facing = -1;
    if (in.move > 0.1f) p.facing = 1;
    p.input.gripHeld = in.gripHeld;
    p.input.interactHeld = in.interactHeld;
    p.input.useHeld = in.useHeld;
    if (in.usePressed) p.usePending = true;
    if (in.jumpPressed) p.jumpBuffer = cfg::JUMP_BUFFER;
    if (in.interactPressed) p.interactPending = true;
}

static float Approach(float value, float target, float maxDelta) {
    if (value < target) return fminf(value + maxDelta, target);
    return fmaxf(value - maxDelta, target);
}

void PlayerPreStep(Player& p, const Level& level, bool chainTaut, float dt) {
    const PlayerInput& in = p.input;

    // Squished by a yeti stomp: shrink, and grow back when it runs out (feet stay put).
    p.squishTime = fmaxf(p.squishTime - dt, 0.0f);
    float targetScale = p.squishTime > 0.0f ? cfg::SQUISH_SCALE : 1.0f;
    float oldHalf = PlayerSize(p) * 0.5f;
    p.scale = targetScale > p.scale ? fminf(p.scale + 1.5f * dt, targetScale) : fmaxf(p.scale - 6.0f * dt, targetScale);
    p.body.pos.y -= PlayerSize(p) * 0.5f - oldHalf;
    const Vector2 HALF = HalfOf(p);

    p.justFarted     = false;
    p.jumpBuffer     = fmaxf(p.jumpBuffer - dt, 0.0f);
    p.regripCooldown = fmaxf(p.regripCooldown - dt, 0.0f);

    // --- Grip: hold the button while touching any surface to lock in place.
    // In the air it needs a bit of stamina; on the ground (as an anchor) it's free.
    bool touching = TouchingRock(level, p.body.pos, HALF, cfg::GRIP_REACH);
    bool onGround = RockBelow(level, p.body.pos, HALF);
    if (!in.gripHeld) p.needGripRelease = false;
    bool canGrip = (onGround || p.stamina >= cfg::STAMINA_TO_REGRIP) && !p.needGripRelease;
    if (in.gripHeld && !p.gripping && touching && canGrip && p.regripCooldown <= 0.0f) {
        p.gripping = true;
        p.gripPos = p.body.pos;
        p.swinging = false;  // got hold of the rock itself
    }
    if (!in.gripHeld && p.gripping) {
        p.gripping = false;
        p.body.vel = { 0.0f, 0.0f };
    }

    // --- Climb: gripping a wall and pushing into it moves you up the wall.
    p.climbing = false;
    if (p.gripping) {
        int wall = WallSide(level, p.gripPos, HALF, cfg::GRIP_REACH);
        if (wall != 0 && in.move * wall > 0.5f) {
            Vector2 next = { p.gripPos.x, p.gripPos.y - cfg::CLIMB_SPEED * dt };
            Rectangle box = { next.x - HALF.x, next.y - HALF.y, 2.0f * HALF.x, 2.0f * HALF.y };
            if (WallSide(level, next, HALF, cfg::GRIP_REACH) == 0) {
                // Reached the top of the wall: swing up over the edge.
                p.gripping = false;
                p.needGripRelease = true;  // don't grab the top you just climbed onto
                p.body.vel = { wall * cfg::MANTLE_HOP_SIDE, -cfg::MANTLE_HOP_UP };
            } else if (!RectHitsRock(level, box)) {  // not blocked by an overhang
                p.gripPos = next;
                p.climbing = true;
            }
        }
    }

    // --- Stamina: hanging and climbing off the ground wear you out, more so
    // with your partner hanging on the chain. Standing on the ground recovers it.
    if ((p.gripping || p.swinging) && !onGround) {
        float drain = (p.climbing ? cfg::STAMINA_CLIMB_DRAIN : cfg::STAMINA_HANG_DRAIN) * p.gear.staminaDrain;  // gloves (Josefine)
        if (chainTaut) drain *= cfg::STAMINA_LOAD_FACTOR;
        p.stamina = fmaxf(p.stamina - drain * dt, 0.0f);
        if (p.stamina <= 0.0f) {  // arms give out
            p.gripping = false;
            p.climbing = false;
            p.swinging = false;
            p.body.vel = { 0.0f, 0.0f };
        }
    } else if (p.contacts.ground) {
        p.stamina = fminf(p.stamina + cfg::STAMINA_REGEN * dt, 1.0f);
    }

    // --- Jump: from the ground, or off a grip (kicks away from walls).
    if (p.jumpBuffer > 0.0f && (p.contacts.ground || p.gripping)) {
        if (p.gripping) {
            int wall = WallSide(level, p.body.pos, HALF, cfg::GRIP_REACH);
            p.gripping = false;
            p.regripCooldown = cfg::REGRIP_COOLDOWN;
            p.body.vel.x = -wall * cfg::WALL_JUMP_PUSH;
        }
        // Carrying your partner on your head makes the jump lower.
        float jump = ((p.contacts.carrying && !p.gripping) ? cfg::JUMP_SPEED * cfg::CARRY_JUMP_FACTOR : cfg::JUMP_SPEED) * p.gear.jump;
        p.body.vel.y = -jump;
        p.jumpBuffer = 0.0f;
        p.contacts.ground = false;
    } else if (p.jumpBuffer > 0.0f && p.swinging) {
        // --- Jump off a rope / the whip: keep the swing's momentum, plus a boost up.
        p.swinging = false;
        if (p.itemUses <= 0) p.item = ItemKind::None;
        p.body.vel.y = fminf(p.body.vel.y, 0.0f) - cfg::SWING_JUMP_BOOST;
        p.regripCooldown = cfg::REGRIP_COOLDOWN;
        p.jumpBuffer = 0.0f;
    } else if (p.jumpBuffer > 0.0f && p.farts > 0 && !p.airJumpUsed) {
        // --- Double jump in the air, powered by a cabbage fart.
        p.body.vel.y = -cfg::FART_JUMP_SPEED;
        p.farts--;
        p.airJumpUsed = true;
        p.justFarted = true;
        p.jumpBuffer = 0.0f;
    }
    if (p.contacts.ground || p.gripping || p.swinging) p.airJumpUsed = false;

    if (p.gripping) {
        p.body.invMass = 0.0f;  // an anchor: the chain can't move us
        p.body.pos = p.gripPos;
        p.body.vel = { 0.0f, 0.0f };
        return;
    }
    p.body.invMass = 1.0f / cfg::PLAYER_MASS;

    // --- Walking / air steering. Acceleration-based, so the chain can still
    // drag you around and swings keep their momentum.
    // --- In and out of the screen: walk on the ground, a little steering in the air.
    float targetZ = in.depth * cfg::DEPTH_SPEED;
    if (p.contacts.ground) {
        float base = p.contacts.onPartner ? p.contacts.platformVz : 0.0f;
        p.body.vz = Approach(p.body.vz, base + targetZ, cfg::DEPTH_ACCEL * dt);
    } else if (in.depth != 0.0f) {
        p.body.vz = Approach(p.body.vz, targetZ, cfg::DEPTH_AIR_ACCEL * dt);
    }

    float& vx = p.body.vel.x;
    if (p.contacts.ground) {
        // On your partner's head you walk relative to them.
        float base = p.contacts.onPartner ? p.contacts.platformVx : 0.0f;
        float target = base + in.move * cfg::GROUND_SPEED;
        float accel = (in.move != 0.0f) ? cfg::GROUND_ACCEL : cfg::GROUND_FRICTION;
        // Ice (Josefine): hard to get going and even harder to stop.
        if (!p.contacts.onPartner && RectHitsIce(level, { p.body.pos.x - HALF.x + 2.0f, p.body.pos.y + HALF.y, 2.0f * HALF.x - 4.0f, cfg::GRIP_REACH }))
        {
            float slip = (in.move != 0.0f) ? cfg::ICE_ACCEL_FACTOR : cfg::ICE_FRICTION_FACTOR;
            accel *= slip + (1.0f - slip) * p.gear.iceGrip;  // spiked boots pull it back towards normal
        }
        vx = Approach(vx, target, accel * dt);
    } else if (in.move != 0.0f) {
        // Hanging on a taut chain you can pump a swing much harder than you
        // can steer a normal jump.
        // The same on a rope arrow or the whip.
        bool ropeTaut = p.swinging && Vector2Distance(p.body.pos, p.swingAnchor) >= p.swingLength * 0.97f;
        bool swing = chainTaut || ropeTaut;
        float accel = swing ? cfg::SWING_ACCEL : cfg::AIR_ACCEL;
        float maxSpeed = swing ? cfg::SWING_MAX_SPEED : cfg::AIR_MAX_SPEED;
        if (vx * in.move < maxSpeed) {
            vx += in.move * accel * dt;
            if (vx * in.move > maxSpeed) vx = in.move * maxSpeed;
        }
    }
}

void CollidePlayer(Player& p, const Level& level) {
    if (p.gripping) return;
    // Josefine's tile collision. It also zeroes velocity into rock, but our
    // velocity is rebuilt from positions after each substep, so a copy will do.
    Vector2 velCopy = p.body.vel;
    Contact c = CollideBox(level, p.body.pos, velCopy, { PlayerSize(p), PlayerSize(p) });
    p.contacts.ground    |= c.grounded;
    p.contacts.ceiling   |= c.ceiling;
    p.contacts.wallLeft  |= c.wallLeft;
    p.contacts.wallRight |= c.wallRight;
    p.body.z = ClampDepth(p.body.z, cfg::DEPTH_PAD);  // the front and back edge of the floor
}

void DrawPlayer(const Player& p) {
    const Vector2 HALF = HalfOf(p);
    Rectangle r = { p.body.pos.x - HALF.x, p.body.pos.y - HALF.y, PlayerSize(p), PlayerSize(p) };
    const SpriteSet& art = Sprites();
    if (art.loaded && p.skin >= 0 && p.skin < SKIN_COUNT) {
        // Pixel art (Josefine): 20x24 drawn 2x, feet on the bottom of the box, head sticking up.
        const SkinTextures& sk = art.skins[p.skin];
        // Gripping a wall or ceiling: arms-up jump pose. Each skin blinks at its own moment.
        PlayerFrame f = p.gripping ? PlayerFrame::Jump
                                   : PlayerFrameFor(p.contacts.ground, p.body.vel.x, p.body.vel.y, GetTime(), p.skin * 1.37);
        Texture2D tex = sk.frames[(int)f];
        if (p.scale > 0.999f) {
            DrawArt(tex, { r.x, r.y + r.height - tex.height * ART_SCALE }, p.facing < 0);
        } else {  // squished: the same picture, smaller
            float s = ART_SCALE * p.scale;
            Rectangle src = { 0, 0, (float)tex.width * (p.facing < 0 ? -1.0f : 1.0f), (float)tex.height };
            Rectangle dst = { r.x, r.y + r.height - tex.height * s, tex.width * s, tex.height * s };
            DrawTexturePro(tex, src, dst, { 0, 0 }, 0.0f, WHITE);
        }
        r.y -= 8.0f * p.scale;  // fart dots and grip marker go above the taller sprite
    } else {
        DrawRectangleRec(r, p.color);
        DrawRectangleLinesEx(r, 3.0f, ColorBrightness(p.color, -0.4f));
    }
    if (p.gripping) {
        DrawRectangleLinesEx({ r.x - 4, r.y - 4, r.width + 8, r.height + 8 }, 2.0f, WHITE);
    }
    // Stamina bar above the head while it's not full.
    if (p.stamina < 0.999f) {
        float w = cfg::PLAYER_SIZE;
        r.x = p.body.pos.x - w * 0.5f;  // full width, even when squished
        Rectangle back = { r.x, r.y - 20.0f, w, 5.0f };
        DrawRectangleRec(back, Fade(BLACK, 0.4f));
        Color c = ColorLerp({ 220, 60, 50, 255 }, { 90, 200, 80, 255 }, p.stamina);
        DrawRectangleRec({ back.x, back.y, w * p.stamina, back.height }, c);
    }
    // Farts left: little green dots above the head.
    for (int i = 0; i < p.farts; i++) {
        float x = p.body.pos.x + (i - (p.farts - 1) * 0.5f) * 9.0f;
        DrawCircleV({ x, r.y - 9.0f }, 3.5f, { 120, 170, 60, 255 });
    }
}
