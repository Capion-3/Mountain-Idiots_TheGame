#include "level.h"

#include "config.h"

Level MakeTestLevel() {
    Level level;
    const float W = (float)cfg::SCREEN_W;
    const float H = (float)cfg::SCREEN_H;

    level.solids = {
        { 0.0f,   360.0f, 460.0f, H - 360.0f },  // left cliff
        { 720.0f, 360.0f, W - 720.0f, H - 360.0f },  // right cliff
        { 560.0f, 250.0f, 100.0f, 18.0f },        // small ledge above the pit
        { 160.0f, 250.0f, 120.0f, 18.0f },        // ledge on the left
        { -100.0f, -2000.0f, 100.0f, 4000.0f },   // screen edge walls
        { W,       -2000.0f, 100.0f, 4000.0f },
    };
    level.spawn1 = { 300.0f, 360.0f - cfg::PLAYER_SIZE * 0.5f };
    level.spawn2 = { 380.0f, 360.0f - cfg::PLAYER_SIZE * 0.5f };
    level.killY  = H + 400.0f;
    level.kaboomerSpawns = { { 60.0f, 360.0f - cfg::KABOOMER_SIZE * 0.5f } };
    return level;
}

void DrawLevel(const Level& level) {
    const Color rock = { 105, 96, 88, 255 };
    const Color rockEdge = { 80, 72, 66, 255 };
    const Color snow = { 240, 245, 250, 255 };
    for (const Rectangle& r : level.solids) {
        DrawRectangleRec(r, rock);
        DrawRectangleLinesEx(r, 2.0f, rockEdge);
        DrawRectangleRec({ r.x, r.y, r.width, 6.0f }, snow);
    }
}

static bool Overlaps(const Rectangle& a, const Rectangle& b) {
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}

bool TouchingSolid(const Level& level, Vector2 c, Vector2 half, float margin) {
    Rectangle probe = { c.x - half.x - margin, c.y - half.y - margin,
                        2.0f * (half.x + margin), 2.0f * (half.y + margin) };
    for (const Rectangle& r : level.solids) {
        if (Overlaps(probe, r)) return true;
    }
    return false;
}

int WallSide(const Level& level, Vector2 c, Vector2 half, float margin) {
    // Thin probes beside the box, slightly shorter than it so floors don't count.
    Rectangle leftProbe  = { c.x - half.x - margin, c.y - half.y + 4.0f, margin, 2.0f * half.y - 8.0f };
    Rectangle rightProbe = { c.x + half.x,          c.y - half.y + 4.0f, margin, 2.0f * half.y - 8.0f };
    for (const Rectangle& r : level.solids) {
        if (Overlaps(leftProbe, r))  return -1;
        if (Overlaps(rightProbe, r)) return 1;
    }
    return 0;
}
