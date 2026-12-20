// Pixel art (Josefine): loads the PNGs in assets/ (made by art/pixelart.py) and
// picks which sprite to draw. Sprites are drawn 2x: one art pixel = 2x2 screen pixels.
// Without a window (tests) or without assets nothing is loaded and the game
// falls back to drawing plain shapes.
#pragma once

#include "level.h"
#include "raylib.h"

#include <string>
#include <vector>

constexpr float ART_SCALE = 2.0f;

// Which tile picture a rock tile uses, from its neighbours.
enum class TileArt { None, SnowTop, SnowCornerLeft, SnowCornerRight, RockLeft, RockRight, Rock, RockStone, RockCrack,
                     Ice, IceTop, Crumble, CaveTop, CaveCornerLeft, CaveCornerRight, Count };
TileArt TileArtAt(const Level& level, int col, int row);

// Animation frames every character has (assets/<name>_<frame>.png).
enum class PlayerFrame { Idle, Blink, StepA, StepB, Jump, Fall, Count };
// Standing: idle with a short blink every few seconds (blinkOffset keeps two
// players out of sync). Walking: StepA, Idle, StepB, Idle. In the air: Jump
// going up, Fall coming down.
PlayerFrame PlayerFrameFor(bool grounded, float velX, float velY, double time, double blinkOffset = 0.0);

// Kaboomer: sleepy and smiling when calm, wide-eyed with gritted teeth when
// angry, flashing white while the fuse burns.
enum class KaboomerFace { Calm, Angry, CalmFlash, AngryFlash };
KaboomerFace KaboomerFaceFor(float anger, bool flash);
// Where to draw the pupil relative to the eye centre: towards the target,
// snapped to whole art pixels. Calm: the eyelid hides the top, so never up.
Vector2 KaboomerPupilOffset(Vector2 eye, Vector2 target, float anger);

// Player looks. No abilities yet, so they're named after their personality:
// Rudy (red beanie), Bo (blue beanie), Big Bjorn (huge beard, sleepy),
// Zippy (small, hyper), Ace (show-off with goggles), Grumbo (grumpy moustache).
enum Skin { SKIN_RUDY, SKIN_BO, SKIN_BJORN, SKIN_ZIPPY, SKIN_ACE, SKIN_GRUMBO, SKIN_COUNT };
const char* SkinName(int skin);

struct SkinTextures { Texture2D frames[(int)PlayerFrame::Count]; };

struct SpriteSet {
    bool loaded = false;
    Texture2D tiles[(int)TileArt::Count] = {};  // indexed by TileArt (Crumble = first crack stage)
    Texture2D flagOff = {}, flagOn = {}, cabbage = {};
    Texture2D kaboomer[4] = {};    // indexed by KaboomerFace
    Texture2D kaboomerLegs[2] = {}; // two walking poses
    // Decorations and effects (assets made by art/pixelart.py)
    Texture2D pine = {}, bush = {}, boulder = {}, sign = {}, snowman = {}, goat = {};
    Texture2D summitFlag = {}, cloud = {}, bird[2] = {}, gem = {};
    Texture2D fart[3] = {};       // small, medium, large puff
    Texture2D padPixel = {}, ice = {}, plank = {};
    Texture2D spikes = {}, icicles = {}, crumble[3] = {};  // crumble: calm, cracking, about to fall
    Texture2D star[2] = {}, coin = {}, cabin = {};          // Idiot Expeditions UI (star[1] = earned)
    Texture2D gearIcon[5] = {};                             // in GearItem order
    Texture2D button = {}, buttonHi = {}, panel = {};       // UI skin: wooden plank, parchment (9-slice)
    SkinTextures skins[SKIN_COUNT] = {};
    // Bastian's creatures and items, drawn by Josefine (art/creatures.py). All face right.
    Texture2D yeti[4] = {};      // YetiArt order
    Texture2D wolf[5] = {};      // WolfArt order
    Texture2D gull[3] = {};      // wings up, wings down, knocked out
    Texture2D fartBomb = {}, bow = {}, whip = {}, arrow = {};
    Texture2D helicopter = {};   // Summit Solutions (the rival), for the story postcard
    Texture2D corkBoard = {}, note = {}, noteLocked = {}, wallWood = {}, shelf = {}, tag = {};  // Job board + Shop
    Texture2D cargo[8] = {};     // Cargo order - 1: pizza, selfie stick, company flag, cocoa, film lamp, camera,
                                 // wedding cake, yeti tooth
    Texture2D clients[8] = {};   // who waits at the summit, by cargo: hiker, influencer, boss, yeti watcher,
                                 // director, yeti watcher again (the club wants photos too), bride, museum curator
    Texture2D crystal = {}, stalactite = {};  // cave decorations
    Texture2D yetiTrack = {};    // a yeti footprint in the snow (decoration 'f')
    Texture2D floorSnow = {}, floorIce = {}, floorCave = {};  // tops of the ledges in depth view (20 x 28)
};

enum class YetiArt { WalkA, WalkB, ArmsUp, Stunned };
enum class WolfArt { RunA, RunB, Stand, Howl, Scared };

// Draws art (facing right) at ART_SCALE with its bottom centre at `feet`, mirrored when facing left.
void DrawArtFeet(Texture2D tex, Vector2 feet, int facing, Color tint = WHITE);

// Needs a window. Safe to call when assets are missing: loaded stays false.
void LoadSprites();
void UnloadSprites();
const SpriteSet& Sprites();

// Sky colours for a level theme ("day", "dusk", "night"; anything else = day).
Color ThemeSkyTop(const std::string& theme);
Color ThemeSkyBottom(const std::string& theme);
Color ThemeRidge(const std::string& theme, int layer);  // 0 far, 1 near

// Parallax background layers from assets/<folder>/N.png (ours) or assets/packs/<folder>/N.png
// (downloaded), back (highest N) to front (1).
// 0.png (a ready-made preview of all layers) is skipped. Loaded once and kept. Empty if missing.
const std::vector<Texture2D>& BackgroundLayers(const std::string& folder);
Color BackgroundSkyColor(const std::string& folder);  // top colour of the back layer

// The decoration picture for a level character ('T', 'b', ...), or an empty texture.
Texture2D DecorationArt(char kind);

// 9-slice: the border (in art pixels) keeps its shape at `scale`, the middle stretches.
void Draw9Slice(Texture2D tex, Rectangle dst, int border, float scale);
void DrawWoodButton(Rectangle r, bool selected);   // menu row as a wooden plank
void DrawPaperPanel(Rectangle r);                  // parchment in a wooden frame
const Color UI_CREAM = { 245, 230, 196, 255 };      // text on wooden buttons
const Color UI_INK   = { 58, 35, 24, 255 };         // text on parchment

// Draws a texture at 2x with its top-left at pos, optionally mirrored.
void DrawArt(Texture2D tex, Vector2 topLeft, bool flipX = false, Color tint = WHITE);
