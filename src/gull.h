#pragma once
// Seagulls. Put an 'M' in the level file to make a lane at that height: every
// now and then a gull flies past along it (when the lane is on screen). When
// it's above a player it drops a fart bomb, timed to land on them. Getting
// hit shoves you and makes you let go of whatever you hold. Arrows and the
// whip shoot gulls down.

#include <vector>

#include "effects.h"
#include "items.h"
#include "level.h"
#include "player.h"
#include "raylib.h"

struct Gull {
    Vector2 pos;
    Vector2 vel;
    float   flap = 0.0f;          // wing animation
    float   dropCooldown = 0.0f;
    bool    shot = false;         // tumbling down
    float   traveled = 0.0f;
    float   z = cfg::DEPTH_MID;   // depth (Bastian): drifts towards the nearest player's
};

struct GullLane {
    float y;
    float timer;                  // until the next gull
};

struct FartBomb {
    Vector2 pos;
    Vector2 vel;
    float   z = cfg::DEPTH_MID;
};

struct Gulls {
    std::vector<GullLane> lanes;
    std::vector<Gull>     gulls;
    std::vector<FartBomb> bombs;
    int spawned = 0, hits = 0;    // counters (tests, debug)
};

Gulls MakeGulls(const Level& level);
Gull  MakeGull(Vector2 pos, int dir);  // dir: -1 flies left, +1 right

// Once per gameplay step. `cam` decides where gulls appear (just off screen).
void UpdateGulls(Gulls& gulls, const PlayerList& players, Items& items, Effects& fx,
                 const Camera2D& cam, const Level& level, float dt);

void DrawGulls(const Gulls& gulls);
