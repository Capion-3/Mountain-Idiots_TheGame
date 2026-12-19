#pragma once
// Kaboomer: a square on two legs that walks toward the nearest player,
// lights its fuse when it gets close, and explodes, throwing players away.

#include "level.h"
#include "player.h"
#include "raylib.h"

enum class KaboomerState { Walking, Fuse, Exploded };

struct Kaboomer {
    Vector2 pos;
    Vector2 vel;
    Vector2 spawn;
    KaboomerState state = KaboomerState::Walking;
    float timer = 0.0f;      // fuse countdown, or time since it exploded
    float walkPhase = 0.0f;  // drives the leg animation
    int   facing = 1;        // -1 left, +1 right
};

Kaboomer MakeKaboomer(Vector2 pos);

// Walk, light the fuse, explode. Calls LaunchPlayer on both players when it goes off.
void UpdateKaboomer(Kaboomer& k, Player& p1, Player& p2, const Level& level, float dt);

// Push one player away from an explosion at blastCenter.
// YOUR TURN: this one is written by you, at the bottom of enemy.cpp.
void LaunchPlayer(Player& p, Vector2 blastCenter);

void DrawKaboomer(const Kaboomer& k);
