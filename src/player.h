#pragma once

#include "level.h"
#include "physics.h"
#include "raylib.h"

// What a player wants to do this frame (from keyboard/gamepad, or a test script).
struct PlayerInput {
    float move        = 0.0f;   // -1 .. 1
    bool  jumpPressed = false;  // pressed this frame
    bool  gripHeld    = false;
};

struct PlayerControls {
    KeyboardKey left, right, jump, grip;
    int gamepad;  // used if a gamepad with this index is connected
};

struct Player {
    Body     body;
    Contacts contacts;           // from the last physics step
    bool     gripping = false;
    Vector2  gripPos  = {};
    float    jumpBuffer = 0.0f;
    float    regripCooldown = 0.0f;
    PlayerInput    input;        // latest input
    PlayerControls controls;
    Color    color;
};

PlayerInput ReadPlayerInput(const PlayerControls& controls);

void ResetPlayer(Player& p, Vector2 pos);

// Feed this frame's input in (jumps are buffered until a step can use them).
void SetPlayerInput(Player& p, const PlayerInput& in);

// Once per gameplay step, before the physics substeps: grip, jump, walk/steer.
// chainTaut: the chain is pulled tight, so in the air we're swinging on it.
void PlayerPreStep(Player& p, const Level& level, bool chainTaut, float dt);

// Inside each substep, after the chain solve.
void CollidePlayer(Player& p, const Level& level);

void DrawPlayer(const Player& p);
