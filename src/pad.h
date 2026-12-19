#pragma once
// Jump pads ('J' in the level file). Land on one and it bounces you a little.
// Land on pads within PAD_SYNC_WINDOW of your partner and it flings both of
// you high into the air. Time your jumps so you come down together.

#include <vector>

#include "effects.h"
#include "player.h"
#include "raylib.h"

struct JumpPad {
    Vector2 pos;             // center of its tile (the plate sits at the bottom)
    bool    occupied = false;
    float   waiting = 0.0f;  // > 0: someone just landed on it, waiting for the partner
    float   launch = 0.0f;   // > 0: just launched (plate springs up)
};

struct Pads {
    std::vector<JumpPad> pads;
    float clock = 0.0f;
    float lastLanding[2] = { -100.0f, -100.0f };  // when each player last landed on a pad
    bool  wasGrounded[2] = { true, true };        // last step, to spot landings
    float fallSpeed[2] = { 0.0f, 0.0f };          // how fast each was falling while airborne
};

Pads MakePads(const std::vector<Vector2>& spawns);

// Once per gameplay step, before the physics substeps.
void UpdatePads(Pads& pads, Player& p1, Player& p2, Effects& fx, float dt);

void DrawPads(const Pads& pads);
