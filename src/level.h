#pragma once
// PLACEHOLDER test room for the player/chain work.
// The mountain team will replace this with the real level, keeping the same
// small interface: solid rectangles + spawn points + TouchingSolid/WallSide.

#include <vector>

#include "raylib.h"

struct Level {
    std::vector<Rectangle> solids;
    Vector2 spawn1;
    Vector2 spawn2;
    float   killY;  // falling below this resets the players
    std::vector<Vector2> kaboomerSpawns;
};

Level MakeTestLevel();
void  DrawLevel(const Level& level);

// Is a box (center, half size) within `margin` pixels of any solid?
bool TouchingSolid(const Level& level, Vector2 center, Vector2 half, float margin);

// -1 if there's a wall just left of the box, +1 if just right, 0 if neither.
int WallSide(const Level& level, Vector2 center, Vector2 half, float margin);
