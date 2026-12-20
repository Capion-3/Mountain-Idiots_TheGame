#include "plant.h"
#include "sprites.h"

#include <algorithm>
#include <cmath>

#include "config.h"
#include "raymath.h"

std::vector<Plant> MakePlants(const std::vector<Vector2>& spawns) {
    std::vector<Plant> plants;
    for (size_t i = 0; i < spawns.size(); i++) {
        Plant p;
        p.pos = spawns[i];
        p.bob = (float)i * 1.7f;  // so they don't all wobble in sync
        plants.push_back(p);
    }
    return plants;
}

static bool Touches(const Plant& plant, const Player& p) {
    float reach = PlayerSize(p) * 0.5f + 12.0f;
    return fabsf(plant.pos.x - p.body.pos.x) < reach && fabsf(plant.pos.y - p.body.pos.y) < reach;
}

static void TryEat(Plant& plant, Player& p) {
    if (plant.regrow > 0.0f || !Touches(plant, p)) return;
    p.farts = std::min(p.farts + cfg::CABBAGE_FARTS, cfg::MAX_FARTS);
    plant.regrow = cfg::PLANT_REGROW_TIME;
}

void UpdatePlants(std::vector<Plant>& plants, const PlayerList& ps, float dt) {
    for (Plant& plant : plants) {
        plant.bob += dt;
        if (plant.regrow > 0.0f) {
            plant.regrow = fmaxf(plant.regrow - dt, 0.0f);
            continue;
        }
        for (int i = 0; i < ps.count; i++) TryEat(plant, ps[i]);
    }
}

void DrawPlants(const std::vector<Plant>& plants) {
    const Color leafDark  = { 70, 130, 50, 255 };
    const Color leafLight = { 130, 190, 80, 255 };
    for (const Plant& plant : plants) {
        // Sits on the ground at the bottom of its tile.
        Vector2 base = { plant.pos.x, plant.pos.y + 20.0f };
        if (plant.regrow > 0.0f) {
            // Just a little sprout while it grows back.
            float grown = 1.0f - plant.regrow / cfg::PLANT_REGROW_TIME;
            DrawLineEx(base, { base.x, base.y - 4.0f - 6.0f * grown }, 2.0f, leafDark);
            continue;
        }
        float wobble = sinf(plant.bob * 2.5f) * 1.5f;
        if (Sprites().loaded) {
            // Pixel art (Josefine): 20x20 cabbage in its pot of soil, wobbling a little.
            DrawArt(Sprites().cabbage, { base.x - 20.0f + roundf(wobble), base.y - 34.0f });
            continue;
        }
        Vector2 head = { base.x + wobble, base.y - 13.0f };
        DrawCircleV({ head.x - 8.0f, head.y + 4.0f }, 7.0f, leafDark);   // outer leaves
        DrawCircleV({ head.x + 8.0f, head.y + 4.0f }, 7.0f, leafDark);
        DrawCircleV(head, 10.0f, leafLight);                            // the cabbage head
        DrawCircleLinesV(head, 10.0f, leafDark);
        DrawLineEx({ head.x, head.y - 9.0f }, { head.x, head.y + 8.0f }, 1.5f, leafDark);  // leaf vein
    }
}
