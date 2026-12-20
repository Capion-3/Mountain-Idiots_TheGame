#include "game.h"
#include "font.h"

#include <cmath>

#include "config.h"
#include "sprites.h"
#include "coop.h"
#include "raymath.h"

Player& PlayerAt(Game& g, int i) {
    Player* all[MAX_PLAYERS] = { &g.p1, &g.p2, &g.p3, &g.p4 };
    return *all[i];
}
const Player& PlayerAt(const Game& g, int i) { return PlayerAt(const_cast<Game&>(g), i); }

Chain& ChainAt(Game& g, int k) {
    Chain* all[MAX_PLAYERS - 1] = { &g.chain, &g.chain23, &g.chain34 };
    return *all[k];
}
const Chain& ChainAt(const Game& g, int k) { return ChainAt(const_cast<Game&>(g), k); }

PlayerList Players(Game& g) {
    PlayerList ps;
    ps.count = g.playerCount;
    for (int i = 0; i < ps.count; i++) ps.p[i] = &PlayerAt(g, i);
    return ps;
}
PlayerList Players(const Game& g) { return Players(const_cast<Game&>(g)); }

// A look nobody else in the game has (P3 and P4 get one automatically).
static int FreeSkin(const Game& g, int upTo) {
    for (int s = 0; s < SKIN_COUNT; s++) {
        bool used = false;
        for (int i = 0; i < upTo; i++) used |= PlayerAt(g, i).skin == s;
        if (!used) return s;
    }
    return 0;
}

void SetPlayerCount(Game& g, int count) {
    count = count < 2 ? 2 : (count > MAX_PLAYERS ? MAX_PLAYERS : count);
    for (int i = g.playerCount; i < count; i++) {
        // Next to the last one in the chain, on whichever side is open.
        Player& prev = PlayerAt(g, i - 1);
        Player& p = PlayerAt(g, i);
        Vector2 pos = { prev.body.pos.x + 40.0f, prev.body.pos.y };
        if (IsSolidAt(g.mountain.level, pos)) pos.x = prev.body.pos.x - 40.0f;
        if (IsSolidAt(g.mountain.level, pos)) pos = { prev.body.pos.x, prev.body.pos.y - 40.0f };
        p.skin = FreeSkin(g, i);
        p.gear = g.p1.gear;  // the company's gear is everyone's
        ResetPlayer(p, pos);
        ResetChain(ChainAt(g, i - 1), prev.body.pos, p.body.pos);
    }
    g.playerCount = count;
}

static void SetupPlayers(Game& g) {
    g.p1.color = { 220, 70, 60, 255 };
    g.p1.skin = SKIN_RUDY;
    g.p2.skin = SKIN_BO;
    g.p1.controls = { KEY_A, KEY_D, KEY_W, KEY_LEFT_SHIFT, KEY_S, 0, KEY_E };
    g.p2.color = { 60, 120, 220, 255 };
    g.p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_RIGHT_SHIFT, KEY_DOWN, 1, KEY_ENTER };
    // Players 3 and 4: gamepads 3 and 4 (or someone joined over the network).
    g.p3.color = { 80, 175, 90, 255 };
    g.p3.skin = SKIN_BJORN;
    g.p3.controls = { KEY_NULL, KEY_NULL, KEY_NULL, KEY_NULL, KEY_NULL, 2, KEY_NULL };
    g.p4.color = { 225, 185, 50, 255 };
    g.p4.skin = SKIN_ZIPPY;
    g.p4.controls = { KEY_NULL, KEY_NULL, KEY_NULL, KEY_NULL, KEY_NULL, 3, KEY_NULL };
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
    // Side by side around the respawn point (two: 80 px apart; more: closer).
    int n = g.playerCount;
    float gap = n == 2 ? 80.0f : 40.0f;
    for (int i = 0; i < n; i++) {
        Player& p = PlayerAt(g, i);
        if (i >= 2) { p.gear = g.p1.gear; }
        ResetPlayer(p, { spawn.x + (i - (n - 1) * 0.5f) * gap, spawn.y });
    }
    for (int k = 0; k + 1 < n; k++) ResetChain(ChainAt(g, k), PlayerAt(g, k).body.pos, PlayerAt(g, k + 1).body.pos);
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
    const PlayerList ps = Players(g);
    const int n = ps.count;
    Chain* chains[MAX_PLAYERS - 1] = { &g.chain, &g.chain23, &g.chain34 };  // chains[k]: player k - player k+1

    // Enemies first, so an explosion's launch is applied this step.
    for (Kaboomer& k : g.kaboomers) UpdateKaboomer(k, ps, level, dt);

    UpdatePlants(g.plants, ps, dt);
    UpdateCoop(ps, dt);  // push / grab decisions
    UpdateHaul(chains, ps, dt);
    UpdateItems(g.items, ps, g.kaboomers, level, dt);
    UpdateGulls(g.gulls, ps, g.items, g.effects, g.mountain.cam, level, dt);

    // A pulled-tight chain means you swing on it in the air.
    bool taut[MAX_PLAYERS] = {};
    for (int k = 0; k + 1 < n; k++) {
        if (Vector2Distance(ps[k].body.pos, ps[k + 1].body.pos) >= chains[k]->length * 0.97f) taut[k] = taut[k + 1] = true;
    }
    for (int i = 0; i < n; i++) PlayerPreStep(ps[i], level, taut[i], dt);
    UpdateWolves(g.wolves, ps, g.items, level, dt);
    UpdateYetis(g.yetis, ps, g.items, g.effects, g.mountain.cam, level, dt);  // after PreStep: pins a held player

    UpdatePads(g.pads, ps, g.effects, dt);

    // A fart double jump: a cloud blasts out opposite to the jump.
    for (int i = 0; i < n; i++) {
        const Player* p = ps.p[i];
        if (!p->justFarted) continue;
        Vector2 back = Vector2Normalize(Vector2Negate(p->body.vel));
        Vector2 rear = Vector2Add(p->body.pos, Vector2Scale(back, cfg::PLAYER_SIZE * 0.5f));
        SpawnFart(g.effects, rear, back);
    }
    for (int i = 0; i < n; i++) ps[i].contacts = {};

    Vector2 stepVel[MAX_PLAYERS];
    for (int i = 0; i < n; i++) stepVel[i] = ps[i].body.vel;
    for (int s = 0; s < cfg::SUBSTEPS; s++) {
        for (int i = 0; i < n; i++) IntegrateBody(ps[i].body, h);
        for (int k = 0; k + 1 < n; k++) IntegrateChain(*chains[k], h);

        for (int k = 0; k + 1 < n; k++) SolveChain(*chains[k], ps[k].body, ps[k + 1].body, h);
        for (int i = 0; i < n; i++) SolveSwing(ps[i]);
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) CarryRider(ps[i], ps[j]);
        Vector2 before[MAX_PLAYERS];
        for (int i = 0; i < n; i++) before[i] = ps[i].body.pos;
        SolveGrab(ps);

        // Rock, then each other, then rock again so nobody gets pushed into a wall.
        PlayerTouch touch[MAX_PLAYERS][MAX_PLAYERS];
        for (int i = 0; i < n; i++) CollidePlayer(ps[i], level);
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) touch[i][j] = CollidePlayers(ps[i], ps[j]);
        for (int i = 0; i < n; i++) CollidePlayer(ps[i], level);
        for (int i = 0; i < n; i++) CollideArrowPlatforms(ps[i], g.items);
        for (int k = 0; k + 1 < n; k++) CollideChain(*chains[k], level);

        for (int i = 0; i < n; i++) UpdateBodyVelocity(ps[i].body, h);
        for (int i = 0; i < n; i++) LimitPushOutSpeed(ps[i].body, before[i], stepVel[i], cfg::MAX_SEPARATION_SPEED);
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) LimitPlayerSeparation(ps[i], ps[j], touch[i][j]);
        for (int k = 0; k + 1 < n; k++) UpdateChainVelocities(*chains[k], ps[k].body, ps[k + 1].body, h);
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
        Vector2 mid = { 0.0f, 0.0f };
        for (int i = 0; i < g.playerCount; i++) mid = Vector2Add(mid, Vector2Scale(PlayerAt(g, i).body.pos, 1.0f / g.playerCount));
        int side = GetRandomValue(0, 1) ? 1 : -1;
        if (IsKeyPressed(KEY_Y)) SpawnYetiNear(g.yetis, mid, side, g.mountain.level);
        if (IsKeyPressed(KEY_U)) SpawnWolfNear(g.wolves, mid, side, g.mountain.level);
    }

    SetPlayerInput(g.p1, ReadPlayerInput(g.p1.controls));
    SetPlayerInput(g.p2, g.remoteP2 ? TakeRemoteInput(g) : ReadPlayerInput(g.p2.controls));
    for (int i = 2; i < g.playerCount; i++) SetPlayerInput(PlayerAt(g, i), ReadPlayerInput(PlayerAt(g, i).controls));

    g.accumulator += fminf(frameTime, 0.1f);
    while (g.accumulator >= cfg::FIXED_DT) {
        StepGame(g);
        g.accumulator -= cfg::FIXED_DT;
    }

    UpdateEffects(g.effects, frameTime);

    // Camera, checkpoints, big falls, goal, timer, R and L (Josefine).
    // A gripping player counts as standing: hanging below them isn't a fall.
    PlayerView views[MAX_PLAYERS];
    for (int i = 0; i < g.playerCount; i++) {
        const Player& p = PlayerAt(g, i);
        views[i] = { p.body.pos, p.contacts.ground || p.gripping };
    }
    if (UpdateMountainN(g.mountain, views, g.playerCount, frameTime)) {
        ResetGame(g);
    }
}

void DrawGame(const Game& g) {
    DrawMountainBackground(g.mountain);  // sky and distant mountains (Josefine)

    BeginMode2D(PixelCamera(g.mountain));  // whole pixels: no seams (Josefine)
    DrawMountainWorld(g.mountain);
    DrawPads(g.pads);
    DrawPlants(g.plants);
    const PlayerList ps = Players(g);
    DrawItems(g.items, ps);
    DrawEffects(g.effects);
    for (const Kaboomer& k : g.kaboomers) DrawKaboomer(k);
    DrawGulls(g.gulls);
    DrawWolves(g.wolves);
    DrawYetis(g.yetis);
    Chain* chains[MAX_PLAYERS - 1] = { const_cast<Chain*>(&g.chain), const_cast<Chain*>(&g.chain23), const_cast<Chain*>(&g.chain34) };
    for (int k = 0; k + 1 < ps.count; k++) DrawChain(*chains[k], ps[k].body, ps[k + 1].body);
    DrawCoop(ps, chains);
    for (int i = 0; i < ps.count; i++) DrawPlayer(ps[i]);
    EndMode2D();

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
