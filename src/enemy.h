#pragma once
// Kaboomer: a square on two legs. Calm, it strolls back and forth. When it
// sees a player its eye grows, an angry brow appears, and it rushes at them.
// It speeds up and brakes slowly, so jumping over it makes it skid past.
// If it touches a player it lights its fuse and explodes, throwing players away.

#include "level.h"
#include "player.h"
#include "raylib.h"

enum class KaboomerState {
    Calm,      // strolling, hasn't seen anyone
    Alert,     // just spotted you: freezes and glares
    Rush,      // angry: charging at you
    Fuse,      // touched you: blinking, about to blow
    Exploded,  // gone (blast, or fell off the mountain), respawns after a while
};

struct Kaboomer {
    Vector2 pos;
    Vector2 vel;
    Vector2 spawn;
    KaboomerState state = KaboomerState::Calm;
    float timer = 0.0f;       // time in the current state (fuse: time left)
    float unseenTime = 0.0f;  // how long since it last saw a player
    float walkPhase = 0.0f;   // drives the leg animation
    float anger = 0.0f;       // 0 calm .. 1 angry, eases in/out (eye size, brow)
    float overshoot = 0.0f;   // how long it's been charging with the target behind it
    int   facing = 1;         // -1 left, +1 right
    Vector2 lookAt = {};      // where the eye looks
    bool  blasted = false;    // exploded (draw the blast) vs fell off
    float z = cfg::DEPTH_MID; // depth (Bastian)
};

Kaboomer MakeKaboomer(Vector2 pos);

// Think, move, light the fuse, explode. Calls LaunchPlayer on both players when it goes off.
void UpdateKaboomer(Kaboomer& k, const PlayerList& players, const Level& level, float dt);

// Push one player away from an explosion at blastCenter. (Written by Bastian.)
void LaunchPlayer(Player& p, Vector2 blastCenter, float blastZ = cfg::DEPTH_MID);

// Light the fuse right away (hit by an arrow): it blows up a moment later.
void IgniteKaboomer(Kaboomer& k);

void DrawKaboomer(const Kaboomer& k);
