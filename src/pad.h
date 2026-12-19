#pragma once
// Jump pads ('J' in the level file; J tiles next to each other make one wide
// pad). Land on a pad and it launches you high. Walking onto it does nothing.
// Land on it together, or the chain yanks whoever stayed behind.

#include <vector>

#include "effects.h"
#include "player.h"
#include "raylib.h"

struct JumpPad {
    float left, right;       // x range in pixels
    float y;                 // center line of its tile row (the plate sits at the bottom)
    bool  occupied = false;
    float launch = 0.0f;     // > 0: just launched (plate springs up)
};

struct Pads {
    std::vector<JumpPad> pads;
    bool  wasGrounded[2] = { true, true };  // last step, to spot landings
    float fallSpeed[2] = { 0.0f, 0.0f };    // how fast each was falling while airborne
};

Pads MakePads(const std::vector<Vector2>& spawns);

// Once per gameplay step, before the physics substeps.
void UpdatePads(Pads& pads, Player& p1, Player& p2, Effects& fx, float dt);

void DrawPads(const Pads& pads);
