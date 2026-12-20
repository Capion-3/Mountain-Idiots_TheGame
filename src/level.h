// The mountain: a grid of tiles loaded from a text file (Josefine).
//   '#' rock   '.' air   'S' start   'C' checkpoint   'G' goal   ';' comment line
//   'K' Kaboomer enemy spawn, 'P' cabbage plant, 'J' jump pad, 'B' bow, 'W' whip, 'M' seagull lane, 'w' wolf (Bastian)
#pragma once

#include "raylib.h"

#include <string>
#include <vector>

constexpr float TILE = 40.0f;  // tile size in pixels

struct Decoration {
    char kind;
    Vector2 pos;  // centre of its tile
};

struct Level {
    int width = 0, height = 0;          // in tiles
    std::vector<char> tiles;            // width*height, '#' or '.'
    Vector2 start = { 0, 0 };           // center of the S tile, in pixels
    std::vector<Vector2> checkpoints;   // centers of C tiles, top to bottom as written
    Rectangle goal = { 0, 0, 0, 0 };    // the G tile, in pixels
    bool hasGoal = false;
    std::vector<Vector2> kaboomerSpawns;  // centers of K tiles
    std::vector<Vector2> plantSpawns;     // centers of P tiles
    std::vector<Vector2> padSpawns;       // centers of J tiles
    std::vector<Vector2> bowSpawns;       // centers of B tiles (Bastian)
    std::vector<Vector2> whipSpawns;      // centers of W tiles (Bastian)
    std::vector<Vector2> wolfSpawns;      // centers of w tiles: wolves (Bastian)
    std::vector<Vector2> gullLanes;       // centers of M tiles: seagulls fly past at this height (Bastian)
    // Decorations (Josefine): only drawn, not solid. kind is the level character:
    // 'T' pine, 'b' bush, 'o' boulder, '>' sign, 'm' snowman, 'g' mountain goat,
    // cave: 'c' glowing crystal (lights up the dark), 'i' stalactite (hangs from the rock above),
    // 'f' a yeti footprint in the snow.
    std::vector<Decoration> decorations;
    std::vector<Vector2> gems;            // centers of * tiles (collectibles)
    std::string theme = "day";            // from an "@theme day|dusk|night" line
    std::string background;               // "@background <folder in assets/packs> [layer numbers]": parallax layers
    std::vector<int> backgroundLayers;    // which N.png to use (empty = all); drawn over our own themed sky
    // Idiot Expeditions job info (Josefine), from "@" lines in the level file:
    int pay = 100;                        // @pay 150       - paid for reaching the summit
    float parTime = 120.0f;               // @par 90        - gold time in seconds (silver = 1.5x)
    int starsNeeded = 0;                  // @stars 3       - stars needed to unlock the job
    std::string job = "Climb the mountain";  // @job ...    - what the client wants
    std::string client = "A tourist";        // @client ...
    // The story (Josefine, docs/historie-og-jobs.md):
    std::string quote;                    // @quote ...     - the client's words on the job card
    std::string review[3];                // @review1/2/3   - the client's review on Payday (0-1, 2, 3 stars)
    bool yetiOff = false;                 // @yeti off      - no random yetis here (e.g. the first jobs)
    std::string cargo;                    // @cargo pizza   - what you deliver (pizza, selfie, flag, cocoa)
    // Hints (Bastian, for the tutorial): "@hint <col> <row> <text>" shows the text
    // above that tile while a player is near it. col/row as in the map, from 0.
    struct Hint { Vector2 pos; std::string text; };
    std::vector<Hint> hints;
};

// Parses level text. Returns false (level unchanged) unless there is exactly one 'S'.
bool ParseLevel(Level& level, const std::string& text);

// Reads and parses a level file. On failure logs a warning, loads a small
// built-in fallback level and returns false.
bool LoadLevel(Level& level, const char* path);

// Outside the level there is only air (falling off an edge is a real fall).
// Solid tiles: '#' rock, '~' ice, '%' crumbling rock (until it crumbles).
bool IsSolidTile(const Level& level, int col, int row);
// '^' spikes and 'v' icicles: not solid, touching one sends you back.
bool IsHazardTile(const Level& level, int col, int row);
// '~' ice: slippery to walk on, can't be gripped or climbed.
bool IsIceTile(const Level& level, int col, int row);
char TileAt(const Level& level, int col, int row);  // '.' outside the level
bool IsSolidAt(const Level& level, Vector2 point);

// Which sides of a box touch rock (within 1 pixel) after collision.
struct Contact { bool grounded, wallLeft, wallRight, ceiling; };

// Pushes a box (center pos, full size) out of rock along the shortest open
// direction, zeroes the velocity component pointing into rock, and reports
// which sides touch rock.
Contact CollideBox(const Level& level, Vector2& pos, Vector2& vel, Vector2 size);
