// Everything about the mountain besides the tiles: camera, checkpoints,
// big falls, the goal and the timer (Josefine). main.cpp only calls
// InitMountain, UpdateMountain, RespawnPoint and the two Draw functions.
#pragma once

#include "level.h"

#include <string>

constexpr float BIG_FALL = 8 * TILE;  // falling further than this below where you last stood = back to checkpoint

struct PlayerView { Vector2 pos; bool grounded; };

struct Mountain {
    Level level;
    std::string path;           // level file, reloaded with L
    Camera2D cam = {};
    int screenW = 0, screenH = 0;
    int activeCheckpoint = -1;  // -1 = the start (S)
    float time = 0.0f;
    bool won = false;
    bool showTimer = true;      // timer in the corner (Settings)
    float lastGroundY[2] = { 0, 0 };
};

void InitMountain(Mountain& m, const char* path, int screenW, int screenH);
void InitMountainFromLevel(Mountain& m, const Level& level, int screenW, int screenH);

// Pure logic, one call per frame. Returns true when the players must be put
// back at RespawnPoint (R, L, a big fall, or R after winning).
bool StepMountain(Mountain& m, PlayerView p1, PlayerView p2, float frameTime,
                  bool resetPressed, bool reloadPressed);

// Same as StepMountain, but reads R and L from the keyboard.
bool UpdateMountain(Mountain& m, Vector2 p1, bool p1Grounded, Vector2 p2, bool p2Grounded, float frameTime);

Vector2 RespawnPoint(const Mountain& m);  // active checkpoint, or S

void DrawMountainWorld(const Mountain& m);                     // inside BeginMode2D
void DrawMountainHud(const Mountain& m, int screenW, int screenH);  // after EndMode2D
