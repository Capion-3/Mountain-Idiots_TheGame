#include "game.h"
#include "font.h"

#include <cmath>

#include "config.h"
#include "sprites.h"
#include "coop.h"
#include "raymath.h"

static void SetupPlayers(Game& g) {
    g.p1.color = { 220, 70, 60, 255 };
    g.p1.skin = SKIN_RUDY;
    g.p2.skin = SKIN_BO;
    g.p1.controls = { KEY_A, KEY_D, KEY_W, KEY_LEFT_SHIFT, KEY_S, 0, KEY_E };
    g.p2.color = { 60, 120, 220, 255 };
    g.p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_RIGHT_SHIFT, KEY_DOWN, 1, KEY_ENTER };
}

void InitGame(Game& g, const char* levelPath) {
    InitMountain(g.mountain, levelPath, cfg::SCREEN_W, cfg::SCREEN_H);
    SetupPlayers(g);
    ResetGame(g);
}

void InitGameFromLevel(Game& g, const Level& level) {
    InitMountainFromLevel(g.mountain, level, cfg::SCREEN_W, cfg::SCREEN_H);
    SetupPlayers(g);
    ResetGame(g);
}

void ResetGame(Game& g) {
    RestoreCrumbles(g.mountain);  // crumbled rock is back after a respawn (Josefine)
    Vector2 spawn = RespawnPoint(g.mountain);
    ResetPlayer(g.p1, { spawn.x - 40.0f, spawn.y });
    ResetPlayer(g.p2, { spawn.x + 40.0f, spawn.y });
    ResetChain(g.chain, g.p1.body.pos, g.p2.body.pos);
    g.kaboomers.clear();
    for (Vector2 k : g.mountain.level.kaboomerSpawns) g.kaboomers.push_back(MakeKaboomer(k));
    g.plants = MakePlants(g.mountain.level.plantSpawns);
    g.pads = MakePads(g.mountain.level.padSpawns);
    g.items = MakeItems(g.mountain.level);
    g.gulls = MakeGulls(g.mountain.level);
    g.yetis = Yetis{};
    g.wolves = MakeWolves(g.mountain.level);
    g.accumulator = 0.0f;
}

void StepGame(Game& g) {
    const float dt = cfg::FIXED_DT;
    const float h = dt / cfg::SUBSTEPS;
    const Level& level = g.mountain.level;

    // Enemies first, so an explosion's launch is applied this step.
    for (Kaboomer& k : g.kaboomers) UpdateKaboomer(k, g.p1, g.p2, level, dt);

    UpdatePlants(g.plants, g.p1, g.p2, dt);
    UpdateCoop(g.p1, g.p2, dt);  // push / grab decisions
    UpdateHaul(g.chain, g.p1, g.p2, dt);
    UpdateItems(g.items, g.p1, g.p2, g.kaboomers, level, dt);
    UpdateGulls(g.gulls, g.p1, g.p2, g.items, g.effects, g.mountain.cam, level, dt);

    bool taut = Vector2Distance(g.p1.body.pos, g.p2.body.pos) >= g.chain.length * 0.97f;
    PlayerPreStep(g.p1, level, taut, dt);
    PlayerPreStep(g.p2, level, taut, dt);
    UpdateWolves(g.wolves, g.p1, g.p2, g.items, level, dt);
    UpdateYetis(g.yetis, g.p1, g.p2, g.items, g.effects, g.mountain.cam, level, dt);  // after PreStep: pins a held player

    UpdatePads(g.pads, g.p1, g.p2, g.effects, dt);

    // A fart double jump: a cloud blasts out opposite to the jump.
    for (const Player* p : { &g.p1, &g.p2 }) {
        if (!p->justFarted) continue;
        Vector2 back = Vector2Normalize(Vector2Negate(p->body.vel));
        Vector2 rear = Vector2Add(p->body.pos, Vector2Scale(back, cfg::PLAYER_SIZE * 0.5f));
        SpawnFart(g.effects, rear, back);
    }
    g.p1.contacts = {};
    g.p2.contacts = {};

    const Vector2 stepVel1 = g.p1.body.vel, stepVel2 = g.p2.body.vel;
    for (int s = 0; s < cfg::SUBSTEPS; s++) {
        PlayerTouch touch;
        IntegrateBody(g.p1.body, h);
        IntegrateBody(g.p2.body, h);
        IntegrateChain(g.chain, h);

        SolveChain(g.chain, g.p1.body, g.p2.body, h);
        SolveSwing(g.p1);
        SolveSwing(g.p2);
        CarryRider(g.p1, g.p2);
        Vector2 before1 = g.p1.body.pos, before2 = g.p2.body.pos;
        SolveGrab(g.p1, g.p2);

        // Rock, then each other, then rock again so nobody gets pushed into a wall.
        CollidePlayer(g.p1, level);
        CollidePlayer(g.p2, level);
        touch = CollidePlayers(g.p1, g.p2);
        CollidePlayer(g.p1, level);
        CollidePlayer(g.p2, level);
        CollideArrowPlatforms(g.p1, g.items);
        CollideArrowPlatforms(g.p2, g.items);
        CollideChain(g.chain, level);

        UpdateBodyVelocity(g.p1.body, h);
        UpdateBodyVelocity(g.p2.body, h);
        LimitPushOutSpeed(g.p1.body, before1, stepVel1, cfg::MAX_SEPARATION_SPEED);
        LimitPushOutSpeed(g.p2.body, before2, stepVel2, cfg::MAX_SEPARATION_SPEED);
        LimitPlayerSeparation(g.p1, g.p2, touch);
        UpdateChainVelocities(g.chain, g.p1.body, g.p2.body, h);
    }
}

PlayerInput TakeRemoteInput(Game& g) {
    PlayerInput in = g.remoteP2Input;
    g.remoteP2Input.jumpPressed = false;
    g.remoteP2Input.interactPressed = false;
    g.remoteP2Input.usePressed = false;
    return in;
}

void UpdateGame(Game& g, float frameTime) {
    if (IsKeyPressed(KEY_F1)) g.debug = !g.debug;
    if (g.debug) {  // test helpers: Y = a yeti now, U = a wolf now, next to the players
        Vector2 mid = Vector2Lerp(g.p1.body.pos, g.p2.body.pos, 0.5f);
        int side = GetRandomValue(0, 1) ? 1 : -1;
        if (IsKeyPressed(KEY_Y)) SpawnYetiNear(g.yetis, mid, side, g.mountain.level);
        if (IsKeyPressed(KEY_U)) SpawnWolfNear(g.wolves, mid, side, g.mountain.level);
    }

    SetPlayerInput(g.p1, ReadPlayerInput(g.p1.controls));
    SetPlayerInput(g.p2, g.remoteP2 ? TakeRemoteInput(g) : ReadPlayerInput(g.p2.controls));

    g.accumulator += fminf(frameTime, 0.1f);
    while (g.accumulator >= cfg::FIXED_DT) {
        StepGame(g);
        g.accumulator -= cfg::FIXED_DT;
    }

    UpdateEffects(g.effects, frameTime);

    // Camera, checkpoints, big falls, goal, timer, R and L (Josefine).
    // A gripping player counts as standing: hanging below them isn't a fall.
    bool p1Standing = g.p1.contacts.ground || g.p1.gripping;
    bool p2Standing = g.p2.contacts.ground || g.p2.gripping;
    if (UpdateMountain(g.mountain, g.p1.body.pos, p1Standing, g.p2.body.pos, p2Standing, frameTime)) {
        ResetGame(g);
    }
}

void DrawGame(const Game& g) {
    DrawMountainBackground(g.mountain);  // sky and distant mountains (Josefine)

    BeginMode2D(PixelCamera(g.mountain));  // whole pixels: no seams (Josefine)
    DrawMountainWorld(g.mountain);
    DrawPads(g.pads);
    DrawPlants(g.plants);
    DrawItems(g.items, g.p1, g.p2);
    DrawEffects(g.effects);
    for (const Kaboomer& k : g.kaboomers) DrawKaboomer(k);
    DrawGulls(g.gulls);
    DrawWolves(g.wolves);
    DrawYetis(g.yetis);
    DrawChain(g.chain, g.p1.body, g.p2.body);
    DrawCoop(g.p1, g.p2, g.chain);
    DrawCarriedCargo(g.mountain, g.p1.body.pos, g.p1.facing);  // the delivery on P1's back (Josefine)
    DrawPlayer(g.p1);
    DrawPlayer(g.p2);
    EndMode2D();
    if (IsDarkTheme(g.mountain.level.theme))  // the cave: only near the lights (Josefine)
        DrawCaveDarkness(g.mountain, CaveLights(g.mountain, g.p1.body.pos, g.p2.body.pos));

    DrawMountainHud(g.mountain, cfg::SCREEN_W, cfg::SCREEN_H);
    if (g.showControls)
    {
        // Short lines so the help fits on screen with the chunky pixel font (Josefine).
        Color c = g.mountain.level.theme == "night" ? LIGHTGRAY : DARKGRAY;
        const int lh = UILineHeight(18);
        DrawUI("P1: A/D W   LShift grip/climb   S push/grab   E use", 20, 16, 18, c);
        DrawUI("P2: arrows   RShift grip/climb   Down push/grab   Enter use", 20, 16 + lh, 18, c);
        DrawUI("R checkpoint   L reload   Esc pause   M levels   F1 debug (then Y yeti, U wolf)", 20, 16 + 2 * lh, 18, c);
    }
    if (g.debug) {
        DrawUI(TextFormat("chain stretch: %3.0f%%", (ChainStretch(g.chain, g.p1.body, g.p2.body) - 1.0f) * 100.0f),
                 20, 46, 18, DARKGRAY);
        DrawUI(TextFormat("P1 %s   P2 %s", g.p1.gripping ? "GRIP" : (g.p1.contacts.ground ? "ground" : "air"),
                            g.p2.gripping ? "GRIP" : (g.p2.contacts.ground ? "ground" : "air")),
                 20, 70, 18, DARKGRAY);
        DrawFPS(cfg::SCREEN_W - 100, 56);
    }
}
