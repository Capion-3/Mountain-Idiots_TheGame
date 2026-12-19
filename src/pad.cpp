#include "pad.h"
#include "sprites.h"

#include <algorithm>
#include <cmath>

#include "config.h"
#include "raymath.h"

Pads MakePads(const std::vector<Vector2>& spawns) {
    // Sort by row, then x, and merge J tiles that sit side by side into one pad.
    std::vector<Vector2> tiles = spawns;
    std::sort(tiles.begin(), tiles.end(), [](Vector2 a, Vector2 b) {
        return a.y != b.y ? a.y < b.y : a.x < b.x;
    });
    Pads p;
    for (Vector2 t : tiles) {
        if (!p.pads.empty()) {
            JumpPad& last = p.pads.back();
            if (last.y == t.y && fabsf((t.x - TILE * 0.5f) - last.right) < 1.0f) {
                last.right = t.x + TILE * 0.5f;
                continue;
            }
        }
        JumpPad pad;
        pad.left = t.x - TILE * 0.5f;
        pad.right = t.x + TILE * 0.5f;
        pad.y = t.y;
        p.pads.push_back(pad);
    }
    return p;
}

// Which pad is this player standing on? -1 if none.
static int PadUnder(const Pads& pads, const Player& p) {
    for (size_t i = 0; i < pads.pads.size(); i++) {
        const JumpPad& pad = pads.pads[i];
        if (p.body.pos.x > pad.left - 4.0f && p.body.pos.x < pad.right + 4.0f &&
            fabsf(p.body.pos.y - pad.y) < 12.0f) return (int)i;
    }
    return -1;
}

void UpdatePads(Pads& pads, Player& p1, Player& p2, Effects& fx, float dt) {
    for (JumpPad& pad : pads.pads) {
        pad.occupied = false;
        pad.launch = fmaxf(pad.launch - dt, 0.0f);
    }

    Player* players[2] = { &p1, &p2 };
    for (int i = 0; i < 2; i++) {
        Player& p = *players[i];
        bool grounded = p.contacts.ground;
        int pad = PadUnder(pads, p);
        if (pad >= 0) pads.pads[pad].occupied = true;

        // Just came down onto a pad (from a real fall, not by walking onto it)?
        if (pad >= 0 && grounded && !pads.wasGrounded[i] && pads.fallSpeed[i] >= cfg::PAD_MIN_LAND_SPEED) {
            p.body.vel.y = -cfg::PAD_LAUNCH_SPEED;
            pads.pads[pad].launch = 0.3f;
            SpawnSparkles(fx, { p.body.pos.x, p.body.pos.y + cfg::PLAYER_SIZE * 0.5f });
            grounded = false;
        }
        pads.wasGrounded[i] = grounded;
        if (!grounded) pads.fallSpeed[i] = p.body.vel.y;
    }
}

void DrawPads(const Pads& pads) {
    for (const JumpPad& pad : pads.pads) {
        float bottom = pad.y + TILE * 0.5f;
        float width = pad.right - pad.left - 4.0f;
        float x0 = pad.left + 2.0f;

        // Plate height: pressed down when stood on, springs up on launch.
        float plateY = bottom - 12.0f;
        if (pad.occupied) plateY += 4.0f;
        if (pad.launch > 0.0f) plateY -= 10.0f * (pad.launch / 0.3f);

        if (Sprites().loaded) {
            // Pixel art (Josefine): base stays on the ground, the red plate follows plateY,
            // the springs stretch between them. pad_pixel.png: rows 0-2 plate, 3-6 springs, 7-8 base.
            Texture2D t = Sprites().padPixel;
            Color tint = pad.launch > 0.0f ? Color{ 255, 245, 200, 255 } : WHITE;
            for (float tx = pad.left; tx < pad.right - 1.0f; tx += TILE) {
                float plateTop = plateY - 6.0f, plateBottom = plateTop + 3 * ART_SCALE;
                float baseTop = bottom - 2 * ART_SCALE;
                DrawTexturePro(t, { 0, 7, 20, 2 }, { tx, baseTop, TILE, 2 * ART_SCALE }, { 0, 0 }, 0, WHITE);
                if (baseTop > plateBottom)
                    DrawTexturePro(t, { 0, 3, 20, 4 }, { tx, plateBottom, TILE, baseTop - plateBottom }, { 0, 0 }, 0, WHITE);
                DrawTexturePro(t, { 0, 0, 20, 3 }, { tx, plateTop, TILE, 3 * ART_SCALE }, { 0, 0 }, 0, tint);
            }
            continue;
        }
        DrawRectangle((int)x0, (int)(bottom - 5), (int)width, 5, DARKGRAY);  // base
        // One spring zig-zag per tile.
        for (float cx = pad.left + TILE * 0.5f; cx < pad.right; cx += TILE) {
            Vector2 prev = { cx - 8.0f, bottom - 5.0f };
            for (int i = 1; i <= 4; i++) {
                float t = (float)i / 4.0f;
                Vector2 next = { cx + ((i % 2) ? 8.0f : -8.0f), (bottom - 5.0f) + (plateY - (bottom - 5.0f)) * t };
                DrawLineEx(prev, next, 2.0f, GRAY);
                prev = next;
            }
        }

        Color plate = (pad.launch > 0.0f) ? Color{ 255, 240, 150, 255 } : Color{ 240, 190, 40, 255 };
        DrawRectangle((int)x0, (int)(plateY - 4), (int)width, 5, plate);
        DrawRectangleLines((int)x0, (int)(plateY - 4), (int)width, 5, { 150, 110, 20, 255 });
        // Up-arrows along the plate.
        for (float ax = pad.left + 12.0f; ax < pad.right - 6.0f; ax += 16.0f) {
            DrawTriangle({ ax, plateY - 10.0f }, { ax - 4.0f, plateY - 5.0f }, { ax + 4.0f, plateY - 5.0f },
                         pad.occupied ? Color{ 255, 220, 80, 255 } : Color{ 200, 160, 40, 200 });
        }
    }
}
