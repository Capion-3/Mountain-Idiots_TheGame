#include "rocks.h"
#include "config.h"

Rock MakeRock(Vector2 pos) {
	Rock rock; 
	rock.pos = pos; 
	rock.vel = {0,0}; 
	return rock; 

}

void UpdateRock(Rock& rock, const Level& level, float dt){
	rock.vel.y += cfg::GRAVITY * dt; 
	rock.pos.x += rock.vel.x * dt; 
	rock.pos.y += rock.vel.y * dt; 

	CollideBox(level, rock.pos, rock.vel, {36,36});
}

void DrawRock(const Rock& rock) {
	DrawCircleV(rock.pos, 18, GRAY); 
}
