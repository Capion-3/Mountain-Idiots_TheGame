// Everything about the mountain besides the tiles: camera, checkpoints,
// big falls, the goal and the timer (Josefine). main.cpp only calls
// InitMountain, UpdateMountain, RespawnPoint and the two Draw functions.
#pragma once

#include "level.h"

#include <string>
#include <vector>

// Falling this far below the bottom of the level = back to the checkpoint.
// Deeper than the chain, so hanging under a partner on the lowest ledge is safe.
constexpr float FALL_OUT_DEPTH = 8 * TILE;

// Our own background layers (art/backgrounds.py), used by every level unless it sets @background.
inline const char* DEFAULT_BACKGROUND = "backgrounds/mountains";

struct PlayerView { Vector2 pos; bool grounded; };

constexpr float CRUMBLE_SHAKE_TIME  = 0.7f;  // standing on '%': it shakes this long, then falls
constexpr float CRUMBLE_RETURN_TIME = 4.0f;  // and comes back after this, once nobody is in the way

struct Crumble {
    int col, row;
    float shake = -1.0f;   // >= 0 while shaking (seconds so far)
    bool gone = false;
    float goneFor = 0.0f;
};

struct Mountain {
    Level level;
    std::string path;           // level file, reloaded with L
    Camera2D cam = {};
    int screenW = 0, screenH = 0;
    int activeCheckpoint = -1;  // -1 = the start (S)
    float time = 0.0f;
    bool won = false;
    bool showTimer = true;      // timer in the corner (Settings)
    std::vector<Crumble> crumbles;   // every '%' tile
    std::vector<bool> gemTaken;      // per level.gems
    int gemsCollected = 0, gemsTotal = 0;
    int respawns = 0;                // times sent back this run (safety bonus)
};

void InitMountain(Mountain& m, const char* path, int screenW, int screenH);
void InitMountainFromLevel(Mountain& m, const Level& level, int screenW, int screenH);

// Pure logic, one call per frame. Returns true when the players must be put
// back at RespawnPoint (R, L, a big fall, or R after winning).
bool StepMountain(Mountain& m, PlayerView p1, PlayerView p2, float frameTime,
                  bool resetPressed, bool reloadPressed);

// Same as StepMountain, but reads R and L from the keyboard.
bool UpdateMountain(Mountain& m, Vector2 p1, bool p1Grounded, Vector2 p2, bool p2Grounded, float frameTime);

// The same for 2..4 players (Bastian): camera on their middle, "both" means "all".
bool StepMountainN(Mountain& m, const PlayerView* players, int n, float frameTime,
                   bool resetPressed, bool reloadPressed);
bool UpdateMountainN(Mountain& m, const PlayerView* players, int n, float frameTime);

Vector2 RespawnPoint(const Mountain& m);
const char* FormatTime(float seconds);     // "01:04" (minutes:seconds)
// The camera to draw with: the smooth camera snapped to whole pixels, so tile edges
// never land between two screen pixels (that showed thin lines between tiles).
Camera2D PixelCamera(const Mountain& m);
// The cave (Josefine): "@theme cave" is dark - you only see near lights.
bool IsDarkTheme(const std::string& theme);
// Night, cave and storm have a dark sky: text on top of the level is light there.
bool HasDarkSky(const std::string& theme);
struct LightSpot { Vector2 pos; float radius; };
// Lights in a dark level: the two players (both the same, small), every
// glowing crystal 'c', and the goal (the film set's lights).
std::vector<LightSpot> CaveLights(const Mountain& m, const std::vector<Vector2>& players);
std::vector<LightSpot> CaveLights(const Mountain& m, Vector2 p1, Vector2 p2);  // two players
// Darkness over the whole screen with holes around the lights, in chunky pixel steps.
void DrawCaveDarkness(const Mountain& m, const std::vector<LightSpot>& lights);

// The storm (@theme storm): snow blowing across the screen, in front of everything.
void DrawStormSnow(const Mountain& m);

// The job's cargo (@cargo) on the carrier's back, until it is delivered at the summit.
void DrawCarriedCargo(const Mountain& m, Vector2 carrierPos, int facing);
void RestoreCrumbles(Mountain& m);        // every crumbled '%' rock back (on respawn)  // active checkpoint, or S

void DrawMountainBackground(const Mountain& m);                // sky + distant mountains, before BeginMode2D
void DrawMountainWorld(const Mountain& m);                     // inside BeginMode2D
void DrawMountainHud(const Mountain& m, int screenW, int screenH);  // after EndMode2D
