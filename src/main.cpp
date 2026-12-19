// MountainIdiots: first prototype.
// Two squares, gravity, a floor, and a chain linking them.

#include "raylib.h"
#include "raymath.h"

#include <cmath>

// ---------------------------------------------------------------------------
// Tuning
// ---------------------------------------------------------------------------
constexpr int   SCREEN_W     = 1280;
constexpr int   SCREEN_H     = 720;
constexpr float GROUND_Y     = 620.0f;   // top of the floor
constexpr float SIZE         = 40.0f;    // player square size
constexpr float GRAVITY      = 1800.0f;
constexpr float MOVE_SPEED   = 320.0f;
constexpr float AIR_CONTROL  = 6.0f;     // how quickly air velocity follows input
constexpr float JUMP_SPEED   = 680.0f;
constexpr float CHAIN_LENGTH = 220.0f;   // max distance between player centers
constexpr int   CHAIN_LINKS  = 14;       // visual segments
constexpr float DT           = 1.0f / 120.0f;  // fixed physics step

// ---------------------------------------------------------------------------
// Players
// ---------------------------------------------------------------------------
struct Controls {
    KeyboardKey left, right, jump;
    int gamepad;  // gamepad index, used if one is connected
};

struct Player {
    Vector2  pos;  // center
    Vector2  vel;
    bool     grounded;
    bool     jumpQueued;
    Color    color;
    Controls controls;
};

static float ReadMoveInput(const Controls& c) {
    float x = 0.0f;
    if (IsKeyDown(c.left))  x -= 1.0f;
    if (IsKeyDown(c.right)) x += 1.0f;
    if (IsGamepadAvailable(c.gamepad)) {
        float stick = GetGamepadAxisMovement(c.gamepad, GAMEPAD_AXIS_LEFT_X);
        if (fabsf(stick) > 0.2f) x += stick;
        if (IsGamepadButtonDown(c.gamepad, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  x -= 1.0f;
        if (IsGamepadButtonDown(c.gamepad, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) x += 1.0f;
    }
    return Clamp(x, -1.0f, 1.0f);
}

static bool ReadJumpPressed(const Controls& c) {
    if (IsKeyPressed(c.jump)) return true;
    return IsGamepadAvailable(c.gamepad) &&
           IsGamepadButtonPressed(c.gamepad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
}

static void UpdatePlayer(Player& p, float move) {
    float target = move * MOVE_SPEED;
    if (p.grounded) p.vel.x = target;
    else            p.vel.x += (target - p.vel.x) * Clamp(AIR_CONTROL * DT, 0.0f, 1.0f);

    if (p.jumpQueued && p.grounded) {
        p.vel.y = -JUMP_SPEED;
        p.grounded = false;
    }
    p.jumpQueued = false;

    p.vel.y += GRAVITY * DT;
    p.pos = Vector2Add(p.pos, Vector2Scale(p.vel, DT));
}

// Keep a player inside the screen and on top of the floor.
static void CollideWithWorld(Player& p) {
    const float half = SIZE * 0.5f;
    p.grounded = false;
    if (p.pos.y + half >= GROUND_Y) {
        p.pos.y = GROUND_Y - half;
        if (p.vel.y > 0.0f) p.vel.y = 0.0f;
        p.grounded = true;
    }
    if (p.pos.x - half < 0.0f)      { p.pos.x = half;            p.vel.x = fmaxf(p.vel.x, 0.0f); }
    if (p.pos.x + half > SCREEN_W)  { p.pos.x = SCREEN_W - half; p.vel.x = fminf(p.vel.x, 0.0f); }
}

// The chain doesn't stretch: if the players are too far apart, pull them back
// together and cancel the part of their velocity that pulls the chain apart.
static void ApplyChainConstraint(Player& a, Player& b) {
    Vector2 delta = Vector2Subtract(b.pos, a.pos);
    float dist = Vector2Length(delta);
    if (dist <= CHAIN_LENGTH || dist < 0.0001f) return;

    Vector2 n = Vector2Scale(delta, 1.0f / dist);
    float excess = dist - CHAIN_LENGTH;
    a.pos = Vector2Add(a.pos, Vector2Scale(n, excess * 0.5f));
    b.pos = Vector2Subtract(b.pos, Vector2Scale(n, excess * 0.5f));

    float separating = Vector2DotProduct(Vector2Subtract(b.vel, a.vel), n);
    if (separating > 0.0f) {
        a.vel = Vector2Add(a.vel, Vector2Scale(n, separating * 0.5f));
        b.vel = Vector2Subtract(b.vel, Vector2Scale(n, separating * 0.5f));
    }
}

// ---------------------------------------------------------------------------
// Chain visuals: a small Verlet rope pinned to both players, so it sags when slack
// ---------------------------------------------------------------------------
struct Chain {
    Vector2 pts[CHAIN_LINKS + 1];
    Vector2 prev[CHAIN_LINKS + 1];
};

static void ResetChain(Chain& c, Vector2 a, Vector2 b) {
    for (int i = 0; i <= CHAIN_LINKS; i++) {
        c.pts[i] = c.prev[i] = Vector2Lerp(a, b, (float)i / CHAIN_LINKS);
    }
}

static void UpdateChain(Chain& c, Vector2 a, Vector2 b) {
    const float linkLen = CHAIN_LENGTH / CHAIN_LINKS;

    for (int i = 1; i < CHAIN_LINKS; i++) {
        Vector2 velocity = Vector2Scale(Vector2Subtract(c.pts[i], c.prev[i]), 0.98f);
        c.prev[i] = c.pts[i];
        c.pts[i] = Vector2Add(c.pts[i], velocity);
        c.pts[i].y += GRAVITY * DT * DT;
    }

    for (int iter = 0; iter < 20; iter++) {
        c.pts[0] = a;
        c.pts[CHAIN_LINKS] = b;
        for (int i = 0; i < CHAIN_LINKS; i++) {
            Vector2 d = Vector2Subtract(c.pts[i + 1], c.pts[i]);
            float len = Vector2Length(d);
            if (len < 0.0001f) continue;
            Vector2 corr = Vector2Scale(d, (len - linkLen) / len * 0.5f);
            if (i != 0)               c.pts[i]     = Vector2Add(c.pts[i], corr);
            if (i + 1 != CHAIN_LINKS) c.pts[i + 1] = Vector2Subtract(c.pts[i + 1], corr);
        }
        for (int i = 1; i < CHAIN_LINKS; i++) {
            if (c.pts[i].y > GROUND_Y - 3.0f) c.pts[i].y = GROUND_Y - 3.0f;
        }
    }
}

static void DrawChain(const Chain& c) {
    for (int i = 0; i < CHAIN_LINKS; i++) {
        DrawLineEx(c.pts[i], c.pts[i + 1], 4.0f, (Color){ 70, 70, 80, 255 });
    }
    for (int i = 1; i < CHAIN_LINKS; i++) {
        DrawCircleV(c.pts[i], 4.5f, (i % 2) ? GRAY : DARKGRAY);
    }
}

static void DrawPlayer(const Player& p) {
    Rectangle r = { p.pos.x - SIZE * 0.5f, p.pos.y - SIZE * 0.5f, SIZE, SIZE };
    DrawRectangleRec(r, p.color);
    DrawRectangleLinesEx(r, 3.0f, ColorBrightness(p.color, -0.4f));
}

// ---------------------------------------------------------------------------

static void ResetGame(Player& p1, Player& p2, Chain& chain) {
    p1.pos = { SCREEN_W * 0.5f - 80.0f, GROUND_Y - SIZE * 0.5f };
    p2.pos = { SCREEN_W * 0.5f + 80.0f, GROUND_Y - SIZE * 0.5f };
    p1.vel = p2.vel = { 0.0f, 0.0f };
    ResetChain(chain, p1.pos, p2.pos);
}

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "MountainIdiots");
    SetTargetFPS(144);

    Player p1 = {};
    p1.color = (Color){ 220, 70, 60, 255 };
    p1.controls = { KEY_A, KEY_D, KEY_W, 0 };

    Player p2 = {};
    p2.color = (Color){ 60, 120, 220, 255 };
    p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_UP, 1 };

    Chain chain;
    ResetGame(p1, p2, chain);

    float accumulator = 0.0f;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_R)) ResetGame(p1, p2, chain);

        // Read input once per frame; jumps are queued for the next physics step.
        if (ReadJumpPressed(p1.controls)) p1.jumpQueued = true;
        if (ReadJumpPressed(p2.controls)) p2.jumpQueued = true;
        float move1 = ReadMoveInput(p1.controls);
        float move2 = ReadMoveInput(p2.controls);

        accumulator += fminf(GetFrameTime(), 0.1f);
        while (accumulator >= DT) {
            UpdatePlayer(p1, move1);
            UpdatePlayer(p2, move2);
            for (int i = 0; i < 4; i++) {
                ApplyChainConstraint(p1, p2);
                CollideWithWorld(p1);
                CollideWithWorld(p2);
            }
            UpdateChain(chain, p1.pos, p2.pos);
            accumulator -= DT;
        }

        BeginDrawing();
        ClearBackground((Color){ 180, 215, 240, 255 });
        DrawRectangle(0, (int)GROUND_Y, SCREEN_W, SCREEN_H - (int)GROUND_Y, (Color){ 110, 100, 90, 255 });
        DrawRectangle(0, (int)GROUND_Y, SCREEN_W, 8, (Color){ 240, 245, 250, 255 });

        DrawChain(chain);
        DrawPlayer(p1);
        DrawPlayer(p2);

        DrawText("P1: A/D + W    P2: Arrows + Up    R: reset", 20, 20, 20, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
