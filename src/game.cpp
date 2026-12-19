#include "game.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

void InitGame(Game& g) {
    g.level = MakeTestLevel();
    g.p1.color = { 220, 70, 60, 255 };
    g.p1.controls = { KEY_A, KEY_D, KEY_W, KEY_LEFT_SHIFT, 0 };
    g.p2.color = { 60, 120, 220, 255 };
    g.p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_RIGHT_SHIFT, 1 };
    ResetGame(g);
}

void ResetGame(Game& g) {
    ResetPlayer(g.p1, g.level.spawn1);
    ResetPlayer(g.p2, g.level.spawn2);
    ResetChain(g.chain, g.p1.body.pos, g.p2.body.pos);
    g.kaboomers.clear();
    for (Vector2 spawn : g.level.kaboomerSpawns) g.kaboomers.push_back(MakeKaboomer(spawn));
    g.accumulator = 0.0f;
}

void StepGame(Game& g) {
    const float dt = cfg::FIXED_DT;
    const float h = dt / cfg::SUBSTEPS;

    // Enemies first, so an explosion's launch is applied this step.
    for (Kaboomer& k : g.kaboomers) UpdateKaboomer(k, g.p1, g.p2, g.level, dt);

    bool taut = Vector2Distance(g.p1.body.pos, g.p2.body.pos) >= cfg::CHAIN_LENGTH * 0.97f;
    PlayerPreStep(g.p1, g.level, taut, dt);
    PlayerPreStep(g.p2, g.level, taut, dt);
    g.p1.contacts = {};
    g.p2.contacts = {};

    for (int s = 0; s < cfg::SUBSTEPS; s++) {
        IntegrateBody(g.p1.body, h);
        IntegrateBody(g.p2.body, h);
        IntegrateChain(g.chain, h);

        SolveChain(g.chain, g.p1.body, g.p2.body, h);

        CollidePlayer(g.p1, g.level);
        CollidePlayer(g.p2, g.level);
        CollideChain(g.chain, g.level);

        UpdateBodyVelocity(g.p1.body, h);
        UpdateBodyVelocity(g.p2.body, h);
        UpdateChainVelocities(g.chain, g.p1.body, g.p2.body, h);
    }

    if (g.p1.body.pos.y > g.level.killY || g.p2.body.pos.y > g.level.killY) {
        ResetGame(g);
    }
}

void UpdateGame(Game& g, float frameTime) {
    if (IsKeyPressed(KEY_R)) ResetGame(g);
    if (IsKeyPressed(KEY_F1)) g.debug = !g.debug;

    SetPlayerInput(g.p1, ReadPlayerInput(g.p1.controls));
    SetPlayerInput(g.p2, ReadPlayerInput(g.p2.controls));

    g.accumulator += fminf(frameTime, 0.1f);
    while (g.accumulator >= cfg::FIXED_DT) {
        StepGame(g);
        g.accumulator -= cfg::FIXED_DT;
    }
}

void DrawGame(const Game& g) {
    ClearBackground({ 180, 215, 240, 255 });
    DrawLevel(g.level);
    for (const Kaboomer& k : g.kaboomers) DrawKaboomer(k);
    DrawChain(g.chain, g.p1.body, g.p2.body);
    DrawPlayer(g.p1);
    DrawPlayer(g.p2);

    DrawText("P1: A/D move  W jump  L-Shift grip      P2: Arrows move  Up jump  R-Shift grip      R reset  F1 debug",
             20, 16, 18, DARKGRAY);
    if (g.debug) {
        DrawText(TextFormat("chain stretch: %3.0f%%", (ChainStretch(g.chain, g.p1.body, g.p2.body) - 1.0f) * 100.0f),
                 20, 44, 18, DARKGRAY);
        DrawText(TextFormat("P1 %s   P2 %s", g.p1.gripping ? "GRIP" : (g.p1.contacts.ground ? "ground" : "air"),
                            g.p2.gripping ? "GRIP" : (g.p2.contacts.ground ? "ground" : "air")),
                 20, 68, 18, DARKGRAY);
        DrawFPS(cfg::SCREEN_W - 100, 44);
    }
}
