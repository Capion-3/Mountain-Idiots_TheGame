#pragma once
// Purely visual effects (no gameplay): the fart clouds the players jump on.

#include <vector>

#include "raylib.h"

struct Puff {
    Vector2 pos;
    Vector2 vel;
    float   radius;
    float   growth;   // radius gained per second
    float   life;     // seconds left
    float   maxLife;
    Color   color;
};

struct Effects {
    std::vector<Puff> puffs;
};

// A cloud of puffs blasting out from `origin` in direction `dir` (length 1).
void SpawnFart(Effects& fx, Vector2 origin, Vector2 dir);

// A burst of yellow sparkles flying up from `origin` (jump pad launch).
void SpawnSparkles(Effects& fx, Vector2 origin);

// White feathers flying out (a seagull got hit).
void SpawnFeathers(Effects& fx, Vector2 origin);

void UpdateEffects(Effects& fx, float dt);
void DrawEffects(const Effects& fx);
