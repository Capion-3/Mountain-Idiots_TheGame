#pragma once
// Cabbage plants ('P' in the level file). Walk into one to eat it and get
// farts: each fart is a mid-air double jump. Eaten plants grow back.

#include <vector>

#include "player.h"
#include "raylib.h"

struct Plant {
    Vector2 pos;           // center of its tile
    float   regrow = 0.0f; // > 0 while eaten: seconds until it's back
    float   bob = 0.0f;    // idle wobble animation
};

std::vector<Plant> MakePlants(const std::vector<Vector2>& spawns);

// Players touching a plant eat it.
void UpdatePlants(std::vector<Plant>& plants, const PlayerList& players, float dt);

void DrawPlants(const std::vector<Plant>& plants);
