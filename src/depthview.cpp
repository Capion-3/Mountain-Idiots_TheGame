#include "depthview.h"

#include <algorithm>
#include <cmath>

#include "config.h"
#include "physics.h"
#include "sprites.h"  // pixel art floor tops (Josefine)

void DrawFloorTops(const Level& level, Camera2D cam, int screenW, int screenH) {
    const float top = cfg::DEPTH * cfg::DEPTH_VIEW;  // how tall a floor looks
    Vector2 a = GetScreenToWorld2D({ 0, 0 }, cam);
    Vector2 b = GetScreenToWorld2D({ (float)screenW, (float)screenH }, cam);
    int c0 = std::max(0, (int)floorf(a.x / TILE)), c1 = std::min(level.width - 1, (int)floorf(b.x / TILE));
    int r0 = std::max(0, (int)floorf(a.y / TILE)), r1 = std::min(level.height - 1, (int)floorf((b.y + top) / TILE));
    bool night = level.theme == "night";
    Color snow = night ? Color{ 150, 160, 190, 255 } : Color{ 232, 238, 246, 255 };
    Color ice  = night ? Color{ 120, 160, 200, 255 } : Color{ 185, 225, 245, 255 };
    // Pixel art tops (Josefine): snow, ice or cave stone, tinted for the time of day.
    if (Sprites().loaded) {
        const SpriteSet& art = Sprites();
        bool cave = level.theme == "cave";
        Color tint = cave ? Color{ 150, 128, 120, 255 }            // like the cave's rock
                   : night ? Color{ 150, 160, 205, 255 }
                   : level.theme == "dusk" ? Color{ 255, 214, 208, 255 }
                   : level.theme == "storm" ? Color{ 196, 202, 214, 255 } : WHITE;
        for (int r = r0; r <= r1; r++)
            for (int c = c0; c <= c1; c++) {
                if (!IsSolidTile(level, c, r) || IsSolidTile(level, c, r - 1)) continue;
                Texture2D t = cave ? art.floorCave : (IsIceTile(level, c, r) ? art.floorIce : art.floorSnow);
                DrawArt(t, { c * TILE, r * TILE - t.height * ART_SCALE }, false, tint);
            }
        return;
    }
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (!IsSolidTile(level, c, r) || IsSolidTile(level, c, r - 1)) continue;
            Color base = IsIceTile(level, c, r) ? ice : snow;
            float x = c * TILE, y = r * TILE - top;
            // Lighter at the front edge, a bit darker towards the back.
            DrawRectangleGradientV((int)x, (int)y, (int)TILE, (int)top, ColorBrightness(base, -0.12f), base);
            DrawRectangle((int)x, (int)y, (int)TILE, 2, ColorBrightness(base, -0.3f));  // the back edge
        }
    }
}

void DrawDepthShadow(const Level& level, Vector2 pos, float z, float width) {
    // The first rock below (up to 12 tiles down).
    int col = (int)floorf(pos.x / TILE);
    int row = (int)floorf(pos.y / TILE);
    for (int r = row; r < row + 12 && r < level.height; r++) {
        if (r < 0 || !IsSolidTile(level, col, r)) continue;
        float ground = r * TILE;
        float height = ground - pos.y;
        if (height < -TILE * 0.5f) return;
        float fade = 0.3f * fmaxf(0.0f, 1.0f - height / (TILE * 10.0f));
        Vector2 at = Projected({ pos.x, ground }, z);
        DrawEllipse((int)at.x, (int)at.y, width * 0.5f, width * 0.16f, Fade(BLACK, fade));
        return;
    }
}
