#pragma once
// The Yeti. Every now and then one shows up just off screen, on the ground
// near the players, and plods slowly toward the nearest one. If it catches
// you it lifts you over its head, and then (at random) either YEETS you sky
// high, or slams you down and STOMPS on you, squishing you to a third of your
// size for 15 seconds. Then it roars for a bit before coming after you again.
// An arrow stuns it, the whip shoves it back. After a while it wanders off.

#include <vector>

#include "config.h"
#include "effects.h"
#include "items.h"
#include "level.h"
#include "player.h"
#include "raylib.h"

enum class YetiState { Walk, Hold, Stomp, Roar, Stunned };
enum class YetiAttack { Random, Throw, Stomp };

struct Yeti {
    Vector2   pos;
    Vector2   vel = { 0.0f, 0.0f };
    YetiState state = YetiState::Walk;
    float     timer = 0.0f;       // time in the current state
    float     life = 0.0f;
    int       facing = 1;
    int       held = -1;          // which player it holds (0 / 1), -1 none
    float     walkPhase = 0.0f;
    bool      grounded = false;
    YetiAttack attack = YetiAttack::Random;  // what it does after a catch (tests can pick one)
    int       stompTarget = -1;   // the player it's about to stomp
    bool      jumped = false;     // Stomp: has it jumped yet
    float     z = cfg::DEPTH_MID; // depth (Bastian)
};

struct Yetis {
    std::vector<Yeti> yetis;
    float timer = cfg::YETI_FIRST_SPAWN;  // until the next one shows up
    int   yeets = 0, stomps = 0;          // counters (tests, debug)
};

Yeti MakeYeti(Vector2 pos);

// Once per gameplay step, AFTER PlayerPreStep (a held player is pinned over
// the yeti's head for the physics substeps).
void UpdateYetis(Yetis& yetis, const PlayerList& players, Items& items, Effects& fx,
                 const Camera2D& cam, const Level& level, float dt);

void DrawYetis(const Yetis& yetis);

// Debug (F1 + Y): a yeti on the ground a few tiles to one side (-1 left, +1 right) of pos.
void SpawnYetiNear(Yetis& yetis, Vector2 pos, int side, const Level& level);
