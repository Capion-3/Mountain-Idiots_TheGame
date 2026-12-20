#pragma once

#include <vector>

#include "chain.h"
#include "effects.h"
#include "enemy.h"
#include "mountain.h"
#include "gull.h"
#include "items.h"
#include "pad.h"
#include "wolf.h"
#include "yeti.h"
#include "plant.h"
#include "player.h"

struct Game {
    Mountain mountain;  // Josefine: level tiles, camera, checkpoints, goal, timer
    Player   p1, p2;
    Chain    chain;
    std::vector<Kaboomer> kaboomers;
    std::vector<Plant> plants;  // cabbage: eat it for fart double jumps
    Pads     pads;      // jump pads: land on one to get launched
    Items    items;     // bow and whip pickups, arrows
    Gulls    gulls;     // seagulls flying past, dropping fart bombs
    Wolves   wolves;    // wolves ('w') that hunt you when they see you
    Yetis    yetis;     // a yeti shows up now and then and yeets you
    Effects  effects;   // fart clouds (visual only)
    float    accumulator = 0.0f;
    bool     debug = false;
    bool     showControls = true;  // controls hint at the top (Settings)
    // Network play (netplay.*): P2 is a player on another computer/window.
    bool        remoteP2 = false;
    PlayerInput remoteP2Input;     // their latest input; presses gathered until used
};

void InitGame(Game& g, const char* levelPath);
void InitGameFromLevel(Game& g, const Level& level);  // for tests

// Puts both players (and the enemies) back at the current respawn point.
void ResetGame(Game& g);

// One fixed gameplay step (cfg::FIXED_DT). No window needed, so tests can run it.
void StepGame(Game& g);

// Per rendered frame: reads input, runs as many fixed steps as needed, then
// lets the mountain update the camera, checkpoints and falls.
void UpdateGame(Game& g, float frameTime);

// The remote P2's input for this frame; clears the gathered presses (jump,
// grab, use) so each press counts once.
PlayerInput TakeRemoteInput(Game& g);
void DrawGame(const Game& g);
