#pragma once
// Jump pads ('J' in the level file). On your own a pad is just floor, but if
// both players jump off pads within PAD_SYNC_WINDOW of each other, the pads
// fling both of them high into the air. Timing is everything.

#include <vector>

#include "effects.h"
#include "player.h"
#include "raylib.h"

struct JumpPad {
    Vector2 pos;           // center of its tile (the plate sits at the bottom)
    bool    occupied = false;
    float   waiting = 0.0f;  // > 0: someone just jumped off it, waiting for the partner
    float   launch = 0.0f;   // > 0: just launched (plate springs up)
};

struct Pads {
    std::vector<JumpPad> pads;
    float clock = 0.0f;
    float lastPadJump[2] = { -100.0f, -100.0f };  // when each player last jumped off a pad
};

Pads MakePads(const std::vector<Vector2>& spawns);

// Once per gameplay step, right after the players have decided to jump.
// Launches both players when their pad jumps line up.
void UpdatePads(Pads& pads, Player& p1, Player& p2, Effects& fx, float dt);

void DrawPads(const Pads& pads);
