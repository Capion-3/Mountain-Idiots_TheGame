#include "mountain.h"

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

static void ResetFallTracking(Mountain& m) {
    m.lastGroundY[0] = m.lastGroundY[1] = RespawnPoint(m).y;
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
    ResetFallTracking(m);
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

bool StepMountain(Mountain& m, PlayerView p1, PlayerView p2, float frameTime,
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
        ResetFallTracking(m);
        return true;
    }

    m.time += frameTime;

    // Camera: glide towards the midpoint between the players.
    Vector2 mid = { (p1.pos.x + p2.pos.x) * 0.5f, (p1.pos.y + p2.pos.y) * 0.5f };
    Vector2 goal = ClampCameraTarget(m, mid);
    float t = 1.0f - expf(-CAMERA_FOLLOW * frameTime);
    m.cam.target.x += (goal.x - m.cam.target.x) * t;
    m.cam.target.y += (goal.y - m.cam.target.y) * t;

    const PlayerView players[2] = { p1, p2 };
    for (int i = 0; i < (int)m.level.checkpoints.size(); i++) {
        Rectangle tile = TileAround(m.level.checkpoints[i]);
        if (Touches(p1.pos, tile, CHECKPOINT_REACH_X) || Touches(p2.pos, tile, CHECKPOINT_REACH_X))
            m.activeCheckpoint = i;
    }

    if (m.level.hasGoal && Touches(p1.pos, m.level.goal, GOAL_REACH_X) &&
        Touches(p2.pos, m.level.goal, GOAL_REACH_X)) {
        m.won = true;
        return false;
    }

    if (resetPressed) {
        ResetFallTracking(m);
        return true;
    }

    for (int i = 0; i < 2; i++) {
        if (players[i].grounded) m.lastGroundY[i] = players[i].pos.y;
        else if (players[i].pos.y - m.lastGroundY[i] > BIG_FALL) {
            ResetFallTracking(m);
            return true;
        }
    }
    return false;
}

bool UpdateMountain(Mountain& m, Vector2 p1, bool p1Grounded, Vector2 p2, bool p2Grounded, float frameTime) {
    return StepMountain(m, { p1, p1Grounded }, { p2, p2Grounded }, frameTime,
                        IsKeyPressed(KEY_R), IsKeyPressed(KEY_L));
}

void DrawMountainWorld(const Mountain&) {}
void DrawMountainHud(const Mountain&, int, int) {}
