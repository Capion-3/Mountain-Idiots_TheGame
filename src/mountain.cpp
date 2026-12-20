#include "mountain.h"
#include "story.h"
#include "rlgl.h"
#include "font.h"

#include "sprites.h"

#include <algorithm>
#include <cmath>

// How close (in pixels) a player's center must be to a flag tile to touch it.
// Generous, because two 40 px players can't both stand inside one 40 px tile.
static constexpr float CHECKPOINT_REACH_X = TILE;
static constexpr float GOAL_REACH_X       = 2 * TILE;
static constexpr float FLAG_REACH_Y       = TILE * 0.5f;
static constexpr float CAMERA_FOLLOW      = 5.0f;   // higher = snappier camera
static constexpr float CAMERA_LOW         = 0.6f;   // players sit at 60 % of screen height

static bool Touches(Vector2 p, Rectangle tile, float reachX) {
    return p.x >= tile.x - reachX && p.x <= tile.x + tile.width + reachX &&
           p.y >= tile.y - FLAG_REACH_Y && p.y <= tile.y + tile.height + FLAG_REACH_Y;
}

static Rectangle TileAround(Vector2 center) {
    return { center.x - TILE * 0.5f, center.y - TILE * 0.5f, TILE, TILE };
}

// Keeps the camera inside the level; centers it when the level is smaller than the screen.
static Vector2 ClampCameraTarget(const Mountain& m, Vector2 target) {
    float levelW = m.level.width * TILE, levelH = m.level.height * TILE;
    const Vector2 off = m.cam.offset;
    if (levelW <= m.screenW) target.x = levelW * 0.5f + (off.x - m.screenW * 0.5f);
    else target.x = std::clamp(target.x, off.x, levelW - (m.screenW - off.x));
    if (levelH <= m.screenH) target.y = levelH * 0.5f + (off.y - m.screenH * 0.5f);
    else target.y = std::clamp(target.y, off.y, levelH - (m.screenH - off.y));
    return target;
}

void InitMountainFromLevel(Mountain& m, const Level& level, int screenW, int screenH) {
    m.level = level;
    m.screenW = screenW;
    m.screenH = screenH;
    m.activeCheckpoint = -1;
    m.time = 0.0f;
    m.won = false;
    m.cam = {};
    m.cam.zoom = 1.0f;
    m.cam.offset = { screenW * 0.5f, screenH * CAMERA_LOW };
    m.cam.target = ClampCameraTarget(m, level.start);
    m.crumbles.clear();
    for (int r = 0; r < level.height; r++)
        for (int c = 0; c < level.width; c++)
            if (TileAt(level, c, r) == '%') m.crumbles.push_back({ c, r });
    m.gemTaken.assign(level.gems.size(), false);
    m.gemsCollected = 0;
    m.gemsTotal = (int)level.gems.size();
    m.respawns = 0;
}

void InitMountain(Mountain& m, const char* path, int screenW, int screenH) {
    Level level;
    LoadLevel(level, path);
    InitMountainFromLevel(m, level, screenW, screenH);
    m.path = path;
}

Vector2 RespawnPoint(const Mountain& m) {
    if (m.activeCheckpoint >= 0 && m.activeCheckpoint < (int)m.level.checkpoints.size())
        return m.level.checkpoints[m.activeCheckpoint];
    return m.level.start;
}

static void SetTile(Level& level, int col, int row, char t) {
    level.tiles[(size_t)row * level.width + col] = t;
}

// After a respawn every crumbled rock is back.
void RestoreCrumbles(Mountain& m) {
    for (Crumble& c : m.crumbles) {
        SetTile(m.level, c.col, c.row, '%');
        c = { c.col, c.row };
    }
}

static bool BoxOverlapsTile(Vector2 pos, int col, int row) {
    return fabsf(pos.x - (col + 0.5f) * TILE) < TILE * 0.95f && fabsf(pos.y - (row + 0.5f) * TILE) < TILE * 0.95f;
}

static bool StandsOn(const PlayerView& p, int col, int row) {
    if (!p.grounded) return false;
    float feetY = p.pos.y + TILE * 0.5f + 1.0f;
    if ((int)floorf(feetY / TILE) != row) return false;
    int c0 = (int)floorf((p.pos.x - TILE * 0.45f) / TILE), c1 = (int)floorf((p.pos.x + TILE * 0.45f) / TILE);
    return col >= c0 && col <= c1;
}

static void UpdateCrumbles(Mountain& m, const PlayerView* players, int n, float dt) {
    for (Crumble& c : m.crumbles) {
        if (!c.gone) {
            bool stoodOn = false;
            for (int i = 0; i < n; i++) stoodOn |= StandsOn(players[i], c.col, c.row);
            if (c.shake < 0.0f && stoodOn)
                c.shake = 0.0f;
            if (c.shake >= 0.0f) {
                c.shake += dt;
                if (c.shake >= CRUMBLE_SHAKE_TIME) {
                    c.gone = true;
                    c.shake = -1.0f;
                    c.goneFor = 0.0f;
                    SetTile(m.level, c.col, c.row, '.');
                }
            }
        } else {
            c.goneFor += dt;
            bool blocked = false;
            for (int i = 0; i < n; i++) blocked |= BoxOverlapsTile(players[i].pos, c.col, c.row);
            if (c.goneFor >= CRUMBLE_RETURN_TIME && !blocked) {
                c.gone = false;
                SetTile(m.level, c.col, c.row, '%');
            }
        }
    }
}

// Spikes stand in the bottom half of their tile, icicles hang in the top half:
// only that part hurts. The player's box is shrunk a little to be forgiving.
static bool TouchesHazard(const Level& level, Vector2 pos) {
    const float h = TILE * 0.5f - 4.0f;
    Rectangle box = { pos.x - h, pos.y - h, 2 * h, 2 * h };
    int c0 = (int)floorf(box.x / TILE), c1 = (int)floorf((box.x + box.width) / TILE);
    int r0 = (int)floorf(box.y / TILE), r1 = (int)floorf((box.y + box.height) / TILE);
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            char t = TileAt(level, c, r);
            if (t != '^' && t != 'v') continue;
            Rectangle hurt = { c * TILE, r * TILE + (t == '^' ? TILE * 0.5f : 0.0f), TILE, TILE * 0.5f };
            if (CheckCollisionRecs(box, hurt)) return true;
        }
    }
    return false;
}

bool StepMountain(Mountain& m, PlayerView p1, PlayerView p2, float frameTime,
                  bool resetPressed, bool reloadPressed) {
    const PlayerView two[2] = { p1, p2 };
    return StepMountainN(m, two, 2, frameTime, resetPressed, reloadPressed);
}

// Any number of players (2..4, Bastian): the same rules, with "both" meaning "all".
bool StepMountainN(Mountain& m, const PlayerView* players, int n, float frameTime,
                   bool resetPressed, bool reloadPressed) {
    if (reloadPressed) {
        std::string path = m.path;
        InitMountain(m, path.c_str(), m.screenW, m.screenH);
        return true;
    }

    if (m.won) {
        if (!resetPressed) return false;
        m.won = false;
        m.time = 0.0f;
        m.activeCheckpoint = -1;
            return true;
    }

    m.time += frameTime;

    // Camera: glide towards the midpoint between the players.
    Vector2 mid = { 0.0f, 0.0f };
    for (int i = 0; i < n; i++) { mid.x += players[i].pos.x / n; mid.y += players[i].pos.y / n; }
    Vector2 goal = ClampCameraTarget(m, mid);
    float t = 1.0f - expf(-CAMERA_FOLLOW * frameTime);
    m.cam.target.x += (goal.x - m.cam.target.x) * t;
    m.cam.target.y += (goal.y - m.cam.target.y) * t;

    for (int i = 0; i < (int)m.level.checkpoints.size(); i++) {
        Rectangle tile = TileAround(m.level.checkpoints[i]);
        for (int k = 0; k < n; k++)
            if (Touches(players[k].pos, tile, CHECKPOINT_REACH_X)) m.activeCheckpoint = i;
    }

    if (m.level.hasGoal) {  // everyone at the goal
        bool all = true;
        for (int k = 0; k < n; k++) all &= Touches(players[k].pos, m.level.goal, GOAL_REACH_X);
        if (all) { m.won = true; return false; }
    }

    if (resetPressed) { RestoreCrumbles(m); m.respawns++; return true; }

    UpdateCrumbles(m, players, n, frameTime);

    // Gems: either player picks them up.
    for (int i = 0; i < (int)m.level.gems.size(); i++) {
        if (m.gemTaken[i]) continue;
        for (int k = 0; k < n; k++) {
            const PlayerView& p = players[k];
            if (fabsf(p.pos.x - m.level.gems[i].x) < 30.0f && fabsf(p.pos.y - m.level.gems[i].y) < 30.0f) {
                m.gemTaken[i] = true;
                m.gemsCollected++;
                break;
            }
        }
    }

    // Spikes and icicles send you back to the checkpoint.
    for (int k = 0; k < n; k++)
        if (TouchesHazard(m.level, players[k].pos)) { RestoreCrumbles(m); m.respawns++; return true; }

    // Falling inside the level just lands you lower. Only falling out of the
    // bottom of the level (into a chasm or off the edge) sends you back.
    const float outY = m.level.height * TILE + FALL_OUT_DEPTH;
    for (int k = 0; k < n; k++)
        if (players[k].pos.y > outY) { RestoreCrumbles(m); m.respawns++; return true; }
    return false;
}

bool UpdateMountainN(Mountain& m, const PlayerView* players, int n, float frameTime) {
    return StepMountainN(m, players, n, frameTime, IsKeyPressed(KEY_R), IsKeyPressed(KEY_L));
}

bool UpdateMountain(Mountain& m, Vector2 p1, bool p1Grounded, Vector2 p2, bool p2Grounded, float frameTime) {
    return StepMountain(m, { p1, p1Grounded }, { p2, p2Grounded }, frameTime,
                        IsKeyPressed(KEY_R), IsKeyPressed(KEY_L));
}

// ---------------------------------------------------------------------------
// Drawing: simple shapes for now, one rock tile = one TILE square (pixel art later)
// ---------------------------------------------------------------------------
static const Color ROCK  = { 110, 100, 90, 255 };
static const Color ROCK_DARK = { 90, 82, 74, 255 };
static const Color SNOW  = { 240, 245, 250, 255 };

static void DrawFlag(Vector2 tileCenter, Color color, bool reached) {
    float baseY = tileCenter.y + TILE * 0.5f;
    const SpriteSet& art = Sprites();
    if (art.loaded) {
        // 20x24 sprite, pole near the left; its foot sits on the ground.
        Texture2D tex = reached ? art.flagOn : art.flagOff;
        DrawArt(tex, { tileCenter.x - 18.0f, baseY - 46.0f }, false, reached ? WHITE : color);
        return;
    }
    float x = tileCenter.x - 6.0f;
    DrawRectangle((int)x, (int)(baseY - 36), 3, 36, DARKGRAY);
    DrawTriangle({ x + 3, baseY - 36 }, { x + 3, baseY - 20 }, { x + 23, baseY - 28 }, color);
}

static void DrawLevelTiles(const Mountain& m) {
    Vector2 topLeft = GetScreenToWorld2D({ 0, 0 }, PixelCamera(m));
    Vector2 bottomRight = GetScreenToWorld2D({ (float)m.screenW, (float)m.screenH }, PixelCamera(m));
    int c0 = std::max(0, (int)floorf(topLeft.x / TILE));
    int c1 = std::min(m.level.width - 1, (int)floorf(bottomRight.x / TILE));
    int r0 = std::max(0, (int)floorf(topLeft.y / TILE));
    int r1 = std::min(m.level.height - 1, (int)floorf(bottomRight.y / TILE));
    const SpriteSet& art = Sprites();
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            int x = (int)(c * TILE), y = (int)(r * TILE);
            char kind = TileAt(m.level, c, r);
            if (kind == '^' || kind == 'v') {  // spikes / icicles
                if (art.loaded) DrawArt(kind == '^' ? art.spikes : art.icicles, { (float)x, (float)y });
                else DrawTriangle({ (float)x + 20, (float)y + (kind == '^' ? 8 : 32) }, { (float)x, (float)y + (kind == '^' ? 40 : 0) },
                                  { (float)x + 40, (float)y + (kind == '^' ? 40 : 0) }, SKYBLUE);
                continue;
            }
            if (!IsSolidTile(m.level, c, r)) continue;
            if (art.loaded && kind == '%') {
                // Crumbling rock: cracks open and shakes while someone stands on it.
                float shake = -1.0f;
                for (const Crumble& cr : m.crumbles)
                    if (cr.col == c && cr.row == r) shake = cr.shake;
                int stage = shake < 0.0f ? 0 : (shake < CRUMBLE_SHAKE_TIME * 0.5f ? 1 : 2);
                float jitter = shake < 0.0f ? 0.0f : (fmodf(shake * 40.0f, 2.0f) < 1.0f ? -ART_SCALE : ART_SCALE);
                DrawArt(art.crumble[stage], { (float)x + jitter, (float)y });
                continue;
            }
            if (art.loaded) {
                // In the cave the rock is darker, so the tunnels (where you walk) read clearly.
                Color tint = m.level.theme == "cave" ? Color{ 150, 128, 120, 255 } : WHITE;
                DrawArt(art.tiles[(int)TileArtAt(m.level, c, r)], { (float)x, (float)y }, false, tint);
                continue;
            }
            DrawRectangle(x, y, (int)TILE, (int)TILE, ((c + r) % 2) ? ROCK : ROCK_DARK);
            if (!IsSolidTile(m.level, c, r - 1)) DrawRectangle(x, y, (int)TILE, 8, SNOW);
        }
    }
}

// Decorations stand on the ground of their tile, centred, drawn behind the players.
// The goat looks around now and then.
static void DrawDecorations(const Mountain& m) {
    if (!Sprites().loaded) return;
    for (const Decoration& d : m.level.decorations) {
        Texture2D t = DecorationArt(d.kind);
        if (t.id == 0) continue;
        float w = t.width * ART_SCALE, h = t.height * ART_SCALE;
        bool flip = d.kind == 'g' && fmodf((float)GetTime() + d.pos.x * 0.01f, 6.0f) > 3.0f;
        float top = d.kind == 'i' ? d.pos.y - TILE * 0.5f : d.pos.y + TILE * 0.5f - h;  // stalactites hang down
        DrawArt(t, { d.pos.x - w * 0.5f, top }, flip);
    }
}

// Gems bob gently until someone picks them up.
static void DrawGems(const Mountain& m) {
    for (int i = 0; i < (int)m.level.gems.size(); i++) {
        if (m.gemTaken[i]) continue;
        Vector2 g = m.level.gems[i];
        float bob = (fmodf((float)GetTime() * 1.5f + i * 0.37f, 1.0f) < 0.5f) ? 0.0f : -ART_SCALE;
        if (Sprites().loaded) DrawArt(Sprites().gem, { g.x - 12.0f, g.y - 12.0f + bob });
        else DrawPoly({ g.x, g.y + bob }, 4, 9.0f, 45.0f, { 120, 230, 190, 255 });
    }
}

void DrawMountainWorld(const Mountain& m) {
    DrawLevelTiles(m);
    DrawDecorations(m);
    DrawGems(m);
    for (int i = 0; i < (int)m.level.checkpoints.size(); i++)
        DrawFlag(m.level.checkpoints[i], i == m.activeCheckpoint ? GREEN : WHITE, i == m.activeCheckpoint);
    if (m.level.hasGoal) {
        Vector2 g = { m.level.goal.x + TILE * 0.5f, m.level.goal.y + TILE * 0.5f };
        if (Sprites().loaded) {
            // Golden summit flag with a star (20x32, pole near the left, foot on the ground).
            Texture2D t = Sprites().summitFlag;
            DrawArt(t, { g.x - 14.0f, g.y + TILE * 0.5f - t.height * ART_SCALE + 2.0f });
            // The client waits next to the flag, looking at you; when you arrive they get the cargo.
            Cargo c = CargoKind(m.level.cargo);
            if (c != Cargo::None) {
                Texture2D who = Sprites().clients[(int)c - 1];
                Vector2 feet = { g.x + 50.0f, g.y + TILE * 0.5f + 2.0f };
                DrawArtFeet(who, feet, -1);
                if (m.won) {
                    Texture2D cargo = Sprites().cargo[(int)c - 1];
                    float hop = roundf(fabsf(sinf((float)GetTime() * 6.0f)) * 3.0f) * 2.0f;
                    DrawArtFeet(cargo, { feet.x, feet.y - who.height * ART_SCALE - 4.0f - hop }, 1);
                    const char* thanks = "Thanks!";
                    DrawUI(thanks, (int)(feet.x - MeasureUI(thanks, 18) / 2),
                           (int)(feet.y - who.height * ART_SCALE - cargo.height * ART_SCALE - 30.0f), 18, RAYWHITE);
                }
            }
        } else {
            DrawFlag(g, { 255, 205, 80, 255 }, false);
        }
    }
}

// One layer of distant mountains: a row of peaks that scrolls slower than the level.
static void DrawRidge(const Mountain& m, float parallax, float baseY, float height, float spacing, Color color) {
    float shift = m.cam.target.x * parallax;
    float baseShift = m.cam.target.y * parallax * 0.5f;
    for (int x = 0; x < m.screenW; x += 2) {
        float wx = x + shift;
        float t = fmodf(wx, spacing);
        if (t < 0) t += spacing;
        float peak = 1.0f - fabsf(t / spacing - 0.5f) * 2.0f;          // 0 .. 1 .. 0
        float wobble = 0.35f + 0.65f * (0.5f + 0.5f * sinf(floorf(wx / spacing) * 2.3f));
        float top = baseY - baseShift - peak * height * wobble;
        DrawRectangle(x, (int)top, 2, m.screenH - (int)top, color);
    }
}

// Parallax layers from a downloaded pack, on top of our own themed sky. Only the layers
// the level file lists are used, drawn 2x like all our art and tinted to the level's
// theme so they match our palette. Back layers scroll slower than front ones.
static void DrawParallaxLayers(const Mountain& m) {
    const std::string folder = !m.level.background.empty() ? m.level.background
                             : (m.level.theme == "cave" ? std::string("backgrounds/cave") : std::string(DEFAULT_BACKGROUND));
    const std::vector<Texture2D>& all = BackgroundLayers(folder);
    if (all.empty()) return;
    std::vector<int> pick = m.level.backgroundLayers;
    if (pick.empty()) for (int n = (int)all.size(); n >= 1; n--) pick.push_back(n);
    const float scale = ART_SCALE;
    for (int k = 0; k < (int)pick.size(); k++) {
        int n = pick[k];
        if (n < 1 || n > (int)all.size()) continue;
        const Texture2D& t = all[all.size() - n];               // all[] is back (highest N) to front (1)
        float depth = pick.size() == 1 ? 0.5f : (float)k / (pick.size() - 1);  // 0 far .. 1 near
        Color tint = ColorLerp(ThemeRidge(m.level.theme, 0), ThemeRidge(m.level.theme, 1), depth);
        tint = ColorLerp(tint, WHITE, 0.25f);                    // keep a little of the art's own shading
        float parallax = 0.12f + 0.25f * depth;
        float w = t.width * scale, h = t.height * scale;
        float y = m.screenH - h - 10.0f - (m.cam.target.y - m.level.height * TILE) * 0.03f * (0.5f + depth);
        float x0 = -fmodf(m.cam.target.x * parallax, w);
        if (x0 > 0) x0 -= w;
        for (float x = x0; x < m.screenW; x += w)
            DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { roundf(x), roundf(y), w, h }, { 0, 0 }, 0, tint);
    }
}

void DrawMountainBackground(const Mountain& m) {
    const std::string& th = m.level.theme;
    DrawRectangleGradientV(0, 0, m.screenW, m.screenH, ThemeSkyTop(th), ThemeSkyBottom(th));
    if (th == "night") {
        // Stars: fixed spots that twinkle, scrolling very slowly with the camera.
        for (int i = 0; i < 70; i++) {
            float sx = fmodf(i * 211.0f - m.cam.target.x * 0.02f, (float)m.screenW);
            if (sx < 0) sx += m.screenW;
            float sy = fmodf(i * 97.0f, m.screenH * 0.6f);
            bool bright = fmodf((float)GetTime() * 0.7f + i * 0.13f, 1.0f) < 0.8f;
            DrawRectangle((int)sx, (int)sy, 2, 2, bright ? Color{ 255, 250, 220, 255 } : Color{ 150, 150, 190, 255 });
        }
    }
    const std::string folder = !m.level.background.empty() ? m.level.background
                             : (th == "cave" ? std::string("backgrounds/cave") : std::string(DEFAULT_BACKGROUND));
    if (Sprites().loaded && !BackgroundLayers(folder).empty()) {
        DrawParallaxLayers(m);   // pack mountains instead of our flat ridges
    } else {
        DrawRidge(m, 0.15f, m.screenH * 0.70f, 190.0f, 520.0f, ThemeRidge(th, 0));
        DrawRidge(m, 0.30f, m.screenH * 0.92f, 150.0f, 380.0f, ThemeRidge(th, 1));
    }
    if (!Sprites().loaded || th == "cave") return;  // no sky inside the mountain: no clouds or birds
    const float t = (float)GetTime();

    // Clouds drift slowly to the right and scroll a little with the camera.
    const Texture2D cloud = Sprites().cloud;
    const float span = m.screenW + 200.0f;
    for (int i = 0; i < 5; i++) {
        float x = fmodf(i * 347.0f + t * (6.0f + i * 2.0f) - m.cam.target.x * 0.08f, span);
        if (x < 0) x += span;
        float y = 110.0f + fmodf(i * 97.0f, 170.0f);  // below the controls text
        Color tint = th == "night" ? Color{ 90, 96, 140, 200 }
                   : th == "dusk" ? Color{ 255, 200, 190, 255 }
                   : th == "storm" ? Color{ 120, 126, 140, 255 } : WHITE;
        DrawArt(cloud, { x - 100.0f, roundf(y) }, i % 2 == 1, tint);
    }

    // Now and then a bird flaps across the sky.
    float cycle = fmodf(t, 22.0f);
    if (cycle < 9.0f && th != "night") {
        float bx = -40.0f + cycle / 9.0f * (m.screenW + 80.0f);
        float by = 120.0f + sinf(t * 1.3f) * 18.0f;
        int frame = fmodf(t, 0.4f) < 0.2f ? 0 : 1;
        DrawArt(Sprites().bird[frame], { bx, by });
    }
}

const char* FormatTime(float t) {
    int total = (int)t;  // whole seconds: no tenths ticking away
    return TextFormat("%02d:%02d", total / 60, total % 60);
}

Camera2D PixelCamera(const Mountain& m) {
    Camera2D c = m.cam;
    c.target.x = roundf(c.target.x);  // whole pixels: no seams between tiles
    c.target.y = roundf(c.target.y);
    return c;
}

void DrawMountainHud(const Mountain& m, int screenW, int screenH) {
    const char* time = FormatTime(m.time);
    const Color hud = HasDarkSky(m.level.theme) ? Color{ 230, 230, 245, 255 } : DARKGRAY;
    if (m.showTimer) DrawUI(time, screenW - MeasureUI(time, 30) - 20, 48, 30, hud);  // under the controls line
    if (m.gemsTotal > 0) {
        const char* gems = TextFormat("%d/%d", m.gemsCollected, m.gemsTotal);
        int w = MeasureUI(gems, 26);
        DrawUI(gems, screenW - w - 20, 86, 26, hud);
        if (Sprites().loaded) DrawArt(Sprites().gem, { (float)(screenW - w - 52), 84.0f });
    }
    if (!m.won) return;
    DrawRectangle(0, 0, screenW, screenH, Fade(BLACK, 0.4f));
    // Buttons (Play again / Next level / Level select) are drawn below by app.cpp.
    const char* title = "You made it!";
    const char* sub = m.gemsTotal > 0 ? TextFormat("Time: %s     Gems: %d/%d", time, m.gemsCollected, m.gemsTotal)
                                       : TextFormat("Time: %s", time);
    DrawUI(title, (screenW - MeasureUI(title, 60)) / 2, 100, 60, RAYWHITE);
    DrawUI(sub, (screenW - MeasureUI(sub, 32)) / 2, 175, 32, RAYWHITE);
}

void DrawCarriedCargo(const Mountain& m, Vector2 carrierPos, int facing) {
    Cargo c = CargoKind(m.level.cargo);
    if (c == Cargo::None || m.won || !Sprites().loaded) return;  // delivered: the client has it now
    Texture2D t = Sprites().cargo[(int)c - 1];
    // strapped to the back: behind the player, a little up
    DrawArtFeet(t, { roundf(carrierPos.x - facing * 14.0f), roundf(carrierPos.y + 8.0f) }, facing);
}

// ------------------------------------------------------------ the cave (Josefine)
bool IsDarkTheme(const std::string& theme) { return theme == "cave"; }
bool HasDarkSky(const std::string& theme) { return theme == "night" || theme == "cave" || theme == "storm"; }

std::vector<LightSpot> CaveLights(const Mountain& m, Vector2 p1, Vector2 p2) {
    return CaveLights(m, std::vector<Vector2>{ p1, p2 });
}

std::vector<LightSpot> CaveLights(const Mountain& m, const std::vector<Vector2>& players) {
    std::vector<LightSpot> out;
    for (Vector2 p : players) out.push_back({ p, 140.0f });  // everyone sees equally far, and not too far
    for (const Decoration& d : m.level.decorations)
        if (d.kind == 'c') out.push_back({ d.pos, 85.0f });
    if (m.level.hasGoal)
        out.push_back({ { m.level.goal.x + TILE * 0.5f, m.level.goal.y + TILE * 0.5f }, 150.0f });
    return out;
}

void DrawCaveDarkness(const Mountain& m, const std::vector<LightSpot>& lights) {
    // Drawn at a quarter of the screen size and scaled up without smoothing, so the edge of
    // the light falls in the same chunky pixel steps as the art.
    static RenderTexture2D dark = {};
    const int k = 4, w = m.screenW / k, h = m.screenH / k;
    if (dark.id == 0) {
        dark = LoadRenderTexture(w, h);
        SetTextureFilter(dark.texture, TEXTURE_FILTER_POINT);
    }
    Camera2D cam = PixelCamera(m);
    float t = (float)GetTime();
    BeginTextureMode(dark);
    ClearBackground({ 12, 9, 16, 222 });  // not quite black: you can just make out the tunnels
    // Each light removes darkness: new = old * (1 - light alpha).
    rlSetBlendFactors(RL_ZERO, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    for (size_t i = 0; i < lights.size(); i++) {
        Vector2 sp = GetWorldToScreen2D(lights[i].pos, cam);
        float pulse = 1.0f + 0.04f * sinf(t * 2.0f + (float)i);  // a slow, gentle glow
        float r = lights[i].radius * pulse / k;
        Vector2 c = { roundf(sp.x / k), roundf(sp.y / k) };
        DrawCircleV(c, r, Fade(WHITE, 0.45f));          // the outer band: half dark
        DrawCircleV(c, r * 0.66f, Fade(WHITE, 0.75f));  // brighter
        DrawCircleV(c, r * 0.4f, WHITE);                // fully lit
    }
    EndBlendMode();
    EndTextureMode();
    DrawTexturePro(dark.texture, { 0, 0, (float)w, -(float)h }, { 0, 0, (float)m.screenW, (float)m.screenH },
                   { 0, 0 }, 0, WHITE);
}

// ------------------------------------------------------------ the storm (Josefine)
void DrawStormSnow(const Mountain& m) {
    if (m.level.theme != "storm") return;
    // Square pixel flakes blowing to the left and down, in three sizes (2, 4, 6 px = 1-3 art
    // pixels), each layer moving at its own speed. Fixed spots, so it costs nothing to keep.
    const float t = (float)GetTime();
    for (int i = 0; i < 160; i++) {
        int size = 2 * (1 + i % 3);
        float speed = 120.0f + 90.0f * (i % 3);
        float x = fmodf(i * 173.0f - t * speed * 1.6f - m.cam.target.x * 0.2f * (1 + i % 3), (float)m.screenW + 40);
        float y = fmodf(i * 97.0f + t * speed - m.cam.target.y * 0.2f, (float)m.screenH + 40);
        if (x < 0) x += m.screenW + 40;
        if (y < 0) y += m.screenH + 40;
        DrawRectangle((int)x - 20, (int)y - 20, size, size, Fade(RAYWHITE, 0.55f + 0.15f * (i % 3)));
    }
}
