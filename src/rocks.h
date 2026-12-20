#pragma once 

#include "level.h"
#include "raylib.h"



struct Rock {
	Vector2 pos; 
	Vector2 vel; 
		
};

Rock MakeRock(Vector2 pos); 

void UpdateRock(Rock& rock, const Level& level, float dt);
void DrawRock(const Rock& rock);
