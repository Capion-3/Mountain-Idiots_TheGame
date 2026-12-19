#pragma once
// Bow and whip ('B' / 'W' in the level file). Walk over one to pick it up;
// you carry one item at a time and it runs out after a few uses, then comes
// back at its spot after a while.
//
// Bow: hold the use button to aim (the longer, the higher), release to shoot.
//      The arrow sticks in rock with a rope hanging from it: either player can
//      grab the rope (grip button) and swing on it. Arrows blow up Kaboomers.
// Whip: press use and it hooks onto the nearest rock up ahead; you swing on it
//      while you hold the button. It knocks Kaboomers away and pulls an
//      airborne partner to you.

#include <vector>

#include "enemy.h"
#include "level.h"
#include "player.h"
#include "raylib.h"

struct ItemSpawn {
    Vector2  pos;
    ItemKind kind;
    float    regrow = 0.0f;  // > 0: taken, comes back when it reaches 0
};

struct Arrow {
    Vector2 pos;             // the tip while flying; where the rope hangs from once stuck
    Vector2 vel;
    bool    stuck = false;
    float   angle = 0.0f;    // radians, for drawing
    float   sway = 0.0f;     // rope sway phase
};

struct WhipLash {            // the crack of the whip, for drawing
    float   time = 0.0f;
    Vector2 tip = {};
};

struct Items {
    std::vector<ItemSpawn> spawns;
    std::vector<Arrow>     arrows;
    WhipLash lash[2];
};

Items MakeItems(const Level& level);

// Once per gameplay step, before PlayerPreStep: pickups, aiming, shooting,
// whipping, grabbing and letting go of ropes, arrows in flight.
void UpdateItems(Items& items, Player& p1, Player& p2, std::vector<Kaboomer>& kaboomers,
                 const Level& level, float dt);

// Inside each substep, after the chain: keeps a swinging player on the rope.
void SolveSwing(Player& p);

void DrawItems(const Items& items, const Player& p1, const Player& p2);
