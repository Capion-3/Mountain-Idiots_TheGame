#pragma once
// Drawing the world with depth (Bastian): we look at the mountain from the
// side and a little from above, so every ledge shows its top as a floor, and
// things further back (bigger z) are drawn higher up. See Projected() in physics.h.

#include "level.h"
#include "raylib.h"

// The tops of the ledges: a floor on every rock tile with open air above it.
// Call before the players and monsters (they stand on it).
void DrawFloorTops(const Level& level, Camera2D cam, int screenW, int screenH);

// A soft shadow on the ground below something at `pos` (world, not projected)
// and depth z: shows how far back it is, also in the air.
void DrawDepthShadow(const Level& level, Vector2 pos, float z, float width);
