#pragma once
// The expedition van (Bastian): when a level starts it drives in, stops at the
// start, the players hop out, and it drives off again. While it's arriving the
// players are inside and the game waits.

#include "raylib.h"

enum class VanState : int { Gone, Arriving, Dropping, Leaving };

struct Van {
    VanState state = VanState::Gone;
    float timer = 0.0f;    // time in the current state
    float x = 0.0f;        // middle of the van
    float stopX = 0.0f;    // where it stops (the start)
    float groundY = 0.0f;  // the road: the floor of the start tile
    int facing = 1;        // +1 driving right, -1 left
};

constexpr float VAN_ARRIVE_TIME = 1.8f;
constexpr float VAN_DROP_TIME   = 0.6f;
constexpr float VAN_LEAVE_TIME  = 2.0f;
constexpr float VAN_DRIVE       = 900.0f;  // how far away it comes from / goes to

// Start the drop-off at the level's start (the middle of the S tile).
void StartVan(Van& v, Vector2 start);
// True while the players are still in the van (the game waits).
bool VanHoldsPlayers(const Van& v);
// True while the players are inside and shouldn't be drawn.
bool VanHidesPlayers(const Van& v);
void UpdateVan(Van& v, float dt);
void DrawVan(const Van& v);
