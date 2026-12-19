#pragma once

#include <vector>

#include "chain.h"
#include "enemy.h"
#include "level.h"
#include "player.h"

struct Game {
    Level  level;
    Player p1, p2;
    Chain  chain;
    std::vector<Kaboomer> kaboomers;
    float  accumulator = 0.0f;
    bool   debug = false;
};

void InitGame(Game& g);
void ResetGame(Game& g);

// One fixed gameplay step (cfg::FIXED_DT). No window needed, so tests can run it.
void StepGame(Game& g);

// Per rendered frame: reads input, runs as many fixed steps as needed.
void UpdateGame(Game& g, float frameTime);
void DrawGame(const Game& g);
