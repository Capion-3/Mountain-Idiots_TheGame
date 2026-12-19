// The mountain: a grid of tiles loaded from a text file (Josefine).
//   '#' rock   '.' air   'S' start   'C' checkpoint   'G' goal   ';' comment line
#pragma once

#include "raylib.h"

#include <string>
#include <vector>

constexpr float TILE = 40.0f;  // tile size in pixels

struct Level {
    int width = 0, height = 0;          // in tiles
    std::vector<char> tiles;            // width*height, '#' or '.'
    Vector2 start = { 0, 0 };           // center of the S tile, in pixels
    std::vector<Vector2> checkpoints;   // centers of C tiles, top to bottom as written
    Rectangle goal = { 0, 0, 0, 0 };    // the G tile, in pixels
    bool hasGoal = false;
};

// Parses level text. Returns false (level unchanged) unless there is exactly one 'S'.
bool ParseLevel(Level& level, const std::string& text);

// Reads and parses a level file. On failure logs a warning, loads a small
// built-in fallback level and returns false.
bool LoadLevel(Level& level, const char* path);

// Outside the level: the sides and the bottom are rock, above the top is air.
bool IsSolidTile(const Level& level, int col, int row);
bool IsSolidAt(const Level& level, Vector2 point);
