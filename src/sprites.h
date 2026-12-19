// Pixel art (Josefine): loads the PNGs in assets/ (made by art/pixelart.py) and
// picks which sprite to draw. Sprites are drawn 2x: one art pixel = 2x2 screen pixels.
// Without a window (tests) or without assets nothing is loaded and the game
// falls back to drawing plain shapes.
#pragma once

#include "level.h"
#include "raylib.h"

constexpr float ART_SCALE = 2.0f;

// Which tile picture a rock tile uses, from its neighbours.
enum class TileArt { None, SnowTop, SnowCornerLeft, SnowCornerRight, RockLeft, RockRight, Rock, RockStone, RockCrack };
TileArt TileArtAt(const Level& level, int col, int row);

enum class PlayerFrame { Idle, Step, Jump };
PlayerFrame PlayerFrameFor(bool grounded, float velX, double time);

// Player looks: 0 red idiot, 1 blue idiot, then the cast.
enum Skin { SKIN_RED, SKIN_BLUE, SKIN_ANCHOR, SKIN_HOPPER, SKIN_SWINGER, SKIN_YANKER, SKIN_COUNT };
const char* SkinName(int skin);

struct SkinTextures { Texture2D idle, step, jump; };

struct SpriteSet {
    bool loaded = false;
    Texture2D tiles[9] = {};  // indexed by TileArt
    Texture2D flagOff = {}, flagOn = {}, cabbage = {}, kaboomerBody = {};
    SkinTextures skins[SKIN_COUNT] = {};
};

// Needs a window. Safe to call when assets are missing: loaded stays false.
void LoadSprites();
void UnloadSprites();
const SpriteSet& Sprites();

// Draws a texture at 2x with its top-left at pos, optionally mirrored.
void DrawArt(Texture2D tex, Vector2 topLeft, bool flipX = false, Color tint = WHITE);
