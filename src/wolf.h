#pragma once
// Wolves ('w' in the level file; a few together make a pack). They rest at
// their den until one sees a player, then it howls and hunts: runs almost as
// fast as you, hops up steps and over small gaps, and pounces when close. A
// bite shoves you and makes you let go of what you hold; then it backs off for
// a moment. Wolves can't climb, so high up on a wall you're safe. They give
// up when they haven't seen anyone for a bit and go home. An arrow or the
// whip scares one off home for a while.

#include <vector>

#include "config.h"
#include "effects.h"
#include "items.h"
#include "level.h"
#include "player.h"
#include "raylib.h"

enum class WolfState { Rest, Howl, Chase, BackOff, Home, Scared };

struct Wolf {
    Vector2   pos;
    Vector2   vel = { 0.0f, 0.0f };
    Vector2   den;
    WolfState state = WolfState::Rest;
    float     timer = 0.0f;
    float     unseen = 0.0f;      // how long since it last saw a player
    int       facing = 1;
    float     runPhase = 0.0f;
    bool      grounded = false;
    float     z = cfg::DEPTH_MID;  // depth (Bastian)
};

struct Wolves {
    std::vector<Wolf> wolves;
    int bites = 0;                // counter (tests, debug)
};

Wolves MakeWolves(const Level& level);
Wolf   MakeWolf(Vector2 pos);

// Once per gameplay step, before the physics substeps.
void UpdateWolves(Wolves& wolves, const PlayerList& players, Items& items, const Level& level, float dt);

void DrawWolves(const Wolves& wolves);

// Debug (F1 + U): a wolf a few tiles to one side (-1 left, +1 right) of pos,
// already hunting. It stays (its den is where it appeared).
void SpawnWolfNear(Wolves& wolves, Vector2 pos, int side, const Level& level);
