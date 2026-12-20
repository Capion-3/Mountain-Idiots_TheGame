#pragma once
// Bow and whip ('B' / 'W' in the level file). Walk over one to pick it up;
// you carry one item at a time and it runs out after a few uses, then comes
// back at its spot after a while.
//
// Bow: hold the use button to aim (the longer, the higher), release to shoot.
//      An arrow stuck in a wall is a little platform you can land and jump on
//      (one-way: jump up through it from below). An arrow stuck in a ceiling
//      has a rope hanging from it: either player can grab the rope (grip
//      button) and swing on it. Arrows blow up Kaboomers.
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

enum class ArrowStuck { Flying, Wall, Ceiling, Floor };

struct Arrow {
    Vector2 pos;             // the tip while flying; once stuck, the point just outside the rock
    Vector2 vel;
    bool    stuck = false;
    ArrowStuck where = ArrowStuck::Flying;
    int     wallSide = 0;    // Wall: +1 the rock is to the right of the tip, -1 to the left
    float   angle = 0.0f;    // radians, for drawing
    float   sway = 0.0f;     // rope sway phase
    float   z = cfg::DEPTH_MID;  // depth (Bastian): where the shooter stood
};

struct WhipLash {            // the crack of the whip, for drawing
    float   time = 0.0f;
    Vector2 tip = {};
};

struct Items {
    std::vector<ItemSpawn> spawns;
    std::vector<Arrow>     arrows;
    WhipLash lash[MAX_PLAYERS];  // per player
};

Items MakeItems(const Level& level);

// Once per gameplay step, before PlayerPreStep: pickups, aiming, shooting,
// whipping, grabbing and letting go of ropes, arrows in flight.
void UpdateItems(Items& items, const PlayerList& players, std::vector<Kaboomer>& kaboomers,
                 const Level& level, float dt);

// Inside each substep, after the chain: keeps a swinging player on the rope.
void SolveSwing(Player& p);

// Inside each substep, with the other collisions: land on arrows stuck in walls.
void CollideArrowPlatforms(Player& p, const Items& items);

// The platform an arrow stuck in a wall makes: its top edge, from x0 to x1.
static constexpr float ARROW_PLATFORM_LENGTH = 30.0f;

void DrawItems(const Items& items, const PlayerList& players);
