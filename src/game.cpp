#include "game.h"
#include "font.h"

#include <cmath>

#include "config.h"
#include "sprites.h"
#include "coop.h"
#include "raymath.h"
#include "rlgl.h"
#include "depthview.h"

#include <algorithm>
#include <vector>

// A body as it's seen (depth view): moved up by how far back it is.
static void ProjectBody(Body& b) {
    b.pos = Projected(b.pos, b.z);
    b.prev = Projected(b.prev, b.z);
}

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

void GiveFreeSkins(Game& g) {
    for (int i = 2; i < MAX_PLAYERS; i++) PlayerAt(g, i).skin = -1;
    for (int i = 2; i < MAX_PLAYERS; i++) PlayerAt(g, i).skin = FreeSkin(g, i);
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
        p.body.z = prev.body.z;
        ResetPlayer(p, p.body.pos);
        ResetChain(ChainAt(g, i - 1), prev.body.pos, p.body.pos, prev.body.z, p.body.z);
    }
    g.playerCount = count;
}

static void SetupPlayers(Game& g) {
    g.p1.color = { 220, 70, 60, 255 };
    g.p1.skin = SKIN_RUDY;
    g.p2.skin = SKIN_BO;
    // W/S and Up/Down walk into and out of the screen, so jump moved to Space / Right Shift.
    g.p1.controls = { KEY_A, KEY_D, KEY_SPACE, KEY_LEFT_SHIFT, KEY_Q, 0, KEY_E, KEY_W, KEY_S };
    g.p2.color = { 60, 120, 220, 255 };
    g.p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_RIGHT_SHIFT, KEY_SLASH, KEY_PERIOD, 1, KEY_ENTER, KEY_UP, KEY_DOWN };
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
        p.body.z = cfg::DEPTH_MID;
        ResetPlayer(p, { spawn.x + (i - (n - 1) * 0.5f) * gap, spawn.y });
    }
    for (int k = 0; k + 1 < n; k++) ResetChain(ChainAt(g, k), PlayerAt(g, k).body.pos, PlayerAt(g, k + 1).body.pos, PlayerAt(g, k).body.z, PlayerAt(g, k + 1).body.z);
    g.kaboomers.clear();
    for (Vector2 k : g.mountain.level.kaboomerSpawns) g.kaboomers.push_back(MakeKaboomer(k));
    g.plants = MakePlants(g.mountain.level.plantSpawns);
    g.pads = MakePads(g.mountain.level.padSpawns);
    g.items = MakeItems(g.mountain.level);
    g.gulls = MakeGulls(g.mountain.level);
    g.yetis = Yetis{};
    g.rock = MakeRock({g.mountain.level.start.x + 150, g.mountain.level.start.y -200});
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
        if (BodyDistance(ps[k].body, ps[k + 1].body) >= chains[k]->length * 0.97f) taut[k] = taut[k + 1] = true;
    }
    for (int i = 0; i < n; i++) PlayerPreStep(ps[i], level, taut[i], dt);
    UpdateWolves(g.wolves, ps, g.items, level, dt);
    UpdateYetis(g.yetis, ps, g.items, g.effects, g.mountain.cam, level, dt);  // after PreStep: pins a held player

    UpdatePads(g.pads, ps, g.effects, dt);
    UpdateRock(g.rock, level, dt); 

    // A fart double jump: a cloud blasts out opposite to the jump.
    for (int i = 0; i < n; i++) {
        const Player* p = ps.p[i];
        if (!p->justFarted) continue;
        Vector2 back = Vector2Normalize(Vector2Negate(p->body.vel));
        Vector2 rear = Projected(Vector2Add(p->body.pos, Vector2Scale(back, cfg::PLAYER_SIZE * 0.5f)), p->body.z);  // clouds are drawn as seen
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

PlayerInput TakeRemoteInput(Game& g, int seat) {
    PlayerInput& r = g.remoteInput[seat];
    PlayerInput in = r;
    r.jumpPressed = false;
    r.interactPressed = false;
    r.usePressed = false;
    return in;
}

void UpdateSeats(Game& g, const bool gamepadConnected[MAX_PLAYERS]) {
    int owners[MAX_PLAYERS];
    int n = 0;
    owners[n++] = SEAT_P1_KEYS;
    if (g.remotePlayers == 0) owners[n++] = SEAT_P2_KEYS;
    for (int r = 0; r < g.remotePlayers && n < MAX_PLAYERS; r++) owners[n++] = SEAT_REMOTE + g.remoteIds[r];
    for (int pad = 2; pad < MAX_PLAYERS && n < MAX_PLAYERS; pad++)
        if (gamepadConnected[pad]) owners[n++] = SEAT_GAMEPAD + pad;
    if (n < 2) owners[n++] = SEAT_NOBODY;  // always at least two on the chain

    bool same = n == g.playerCount;
    for (int s = 0; s < n && same; s++) same = owners[s] == g.seatOwner[s];
    if (same) return;

    // Someone whose seat moved takes their player along.
    Player old[MAX_PLAYERS];
    int oldOwner[MAX_PLAYERS];
    int oldCount = g.playerCount;
    for (int t = 0; t < MAX_PLAYERS; t++) { old[t] = PlayerAt(g, t); oldOwner[t] = g.seatOwner[t]; }
    bool moved = false;
    for (int s = 0; s < n; s++) {
        int from = -1;
        for (int t = 0; t < oldCount; t++)
            if (oldOwner[t] == owners[s] && owners[s] != SEAT_NOBODY) from = t;
        if (from >= 0 && from != s) {
            PlayerControls seatControls = PlayerAt(g, s).controls;
            PlayerAt(g, s) = old[from];
            PlayerAt(g, s).controls = seatControls;  // keys belong to the seat
            moved = true;
        }
    }
    for (int s = 0; s < MAX_PLAYERS; s++) g.seatOwner[s] = s < n ? owners[s] : SEAT_NOBODY;
    // Gamepad seats read their own gamepad.
    for (int s = 2; s < n; s++)
        if (owners[s] >= SEAT_GAMEPAD && owners[s] < SEAT_REMOTE) PlayerAt(g, s).controls.gamepad = owners[s] - SEAT_GAMEPAD;

    if (n > oldCount) {
        SetPlayerCount(g, n);  // newcomers next to the last one
    } else {
        g.playerCount = n;
    }
    if (moved) {  // re-link the chain between players who are now neighbours
        for (int k = 0; k + 1 < g.playerCount; k++)
            ResetChain(ChainAt(g, k), PlayerAt(g, k).body.pos, PlayerAt(g, k + 1).body.pos, PlayerAt(g, k).body.z, PlayerAt(g, k + 1).body.z);
    }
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

    // The van drops you off: until you're out, everything waits.
    UpdateVan(g.van, frameTime);
    if (VanHoldsPlayers(g.van)) {
        UpdateEffects(g.effects, frameTime);
        return;
    }

    // Who plays (gamepads 3 and 4 add players 3 and 4), then everyone's input.
    bool pads[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; i++) pads[i] = IsGamepadAvailable(i);
    UpdateSeats(g, pads);
    for (int i = 0; i < g.playerCount; i++) {
        bool remote = i >= 1 && i <= g.remotePlayers;
        SetPlayerInput(PlayerAt(g, i), remote ? TakeRemoteInput(g, i) : ReadPlayerInput(PlayerAt(g, i).controls));
    }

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

// Tutorial hints: a note above the spot while someone is near it.
static void DrawHints(const Game& g) {
    for (const Level::Hint& h : g.mountain.level.hints) {
        float nearest = 1e9f;
        for (int i = 0; i < g.playerCount; i++) {
            const Vector2 p = PlayerAt(g, i).body.pos;
            if (fabsf(p.y - h.pos.y) < 6 * TILE) nearest = fminf(nearest, fabsf(p.x - h.pos.x));
        }
        if (nearest > 5 * TILE || VanHidesPlayers(g.van)) continue;
        const int size = 18;
        int w = MeasureUI(h.text.c_str(), size) + 28;
        // Above the spot, but kept on screen.
        Vector2 a = GetScreenToWorld2D({ 0, 0 }, PixelCamera(g.mountain));
        Vector2 b = GetScreenToWorld2D({ (float)cfg::SCREEN_W, (float)cfg::SCREEN_H }, PixelCamera(g.mountain));
        float x = fminf(fmaxf(h.pos.x - w * 0.5f, a.x + 12.0f), b.x - w - 12.0f);
        float y = fmaxf(h.pos.y - 4.6f * TILE, a.y + 130.0f);  // below the key help at the top
        Rectangle r = { x, y, (float)w, 46.0f };
        if (Sprites().loaded) DrawPaperPanel(r);
        else DrawRectangleRec(r, Fade(RAYWHITE, 0.9f));
        DrawUI(h.text.c_str(), (int)(r.x + 14), (int)(r.y + 14), size, { 60, 45, 35, 255 });
    }
}

void DrawGame(const Game& g) {
    DrawMountainBackground(g.mountain);  // sky and distant mountains (Josefine)

    BeginMode2D(PixelCamera(g.mountain));  // whole pixels: no seams (Josefine)
    const Level& level = g.mountain.level;
    DrawFloorTops(level, PixelCamera(g.mountain), cfg::SCREEN_W, cfg::SCREEN_H);

    // Things that lie on the floors (full depth): drawn halfway back.
    rlPushMatrix();
    rlTranslatef(0.0f, -cfg::DEPTH_MID * cfg::DEPTH_VIEW, 0.0f);
    DrawPads(g.pads);
    DrawPlants(g.plants);
    rlPopMatrix();

    // Everything that moves is drawn where it is seen: further back is higher up.
    const PlayerList ps = Players(g);
    Player view[MAX_PLAYERS];
    PlayerList pv;
    pv.count = ps.count;
    for (int i = 0; i < ps.count; i++) {
        view[i] = ps[i];
        ProjectBody(view[i].body);
        view[i].swingAnchor = Projected(view[i].swingAnchor, view[i].body.z);
        view[i].gripPos = Projected(view[i].gripPos, view[i].body.z);
        pv.p[i] = &view[i];
    }
    Chain chainView[MAX_PLAYERS - 1];
    Chain* chains[MAX_PLAYERS - 1] = { &chainView[0], &chainView[1], &chainView[2] };
    for (int k = 0; k + 1 < ps.count; k++) {
        chainView[k] = ChainAt(g, k);
        for (Body& link : chainView[k].links) ProjectBody(link);
    }

    // Shadows first, on the floors.
    const bool hidden = VanHidesPlayers(g.van);  // still in the van
    for (int i = 0; i < ps.count && !hidden; i++) DrawDepthShadow(level, Vector2Add(ps[i].body.pos, { 0, PlayerSize(ps[i]) * 0.5f }), ps[i].body.z, PlayerSize(ps[i]) * 1.1f);
    for (const Kaboomer& k : g.kaboomers) if (k.state != KaboomerState::Exploded) DrawDepthShadow(level, Vector2Add(k.pos, { 0, cfg::KABOOMER_SIZE * 0.5f }), k.z, cfg::KABOOMER_SIZE);
    for (const Wolf& w : g.wolves.wolves) DrawDepthShadow(level, Vector2Add(w.pos, { 0, cfg::WOLF_H * 0.5f }), w.z, cfg::WOLF_W);
    for (const Yeti& y : g.yetis.yetis) DrawDepthShadow(level, Vector2Add(y.pos, { 0, cfg::YETI_H * 0.5f }), y.z, cfg::YETI_W);
    for (const Gull& gl : g.gulls.gulls) DrawDepthShadow(level, gl.pos, gl.z, 26.0f);
    for (const FartBomb& b : g.gulls.bombs) DrawDepthShadow(level, b.pos, b.z, 12.0f);
    for (const Arrow& a : g.items.arrows) if (!a.stuck) DrawDepthShadow(level, a.pos, a.z, 14.0f);

    // Back to front.
    enum Kind { PLAYER, CHAIN, KABOOMER, WOLF, YETI, GULL };
    struct Drawn { float z; Kind kind; int index; };
    std::vector<Drawn> order;
    for (int i = 0; i < ps.count && !hidden; i++) order.push_back({ ps[i].body.z, PLAYER, i });
    for (int k = 0; k + 1 < ps.count && !hidden; k++) order.push_back({ (ps[k].body.z + ps[k + 1].body.z) * 0.5f + 0.01f, CHAIN, k });  // just behind the players
    for (int i = 0; i < (int)g.kaboomers.size(); i++) order.push_back({ g.kaboomers[i].z, KABOOMER, i });
    for (int i = 0; i < (int)g.wolves.wolves.size(); i++) order.push_back({ g.wolves.wolves[i].z, WOLF, i });
    for (int i = 0; i < (int)g.yetis.yetis.size(); i++) order.push_back({ g.yetis.yetis[i].z, YETI, i });
    for (int i = 0; i < (int)g.gulls.gulls.size(); i++) order.push_back({ g.gulls.gulls[i].z, GULL, i });
    std::stable_sort(order.begin(), order.end(), [](const Drawn& a, const Drawn& b) { return a.z > b.z; });
    for (const Drawn& d : order) {
        switch (d.kind) {
            case PLAYER: DrawPlayer(view[d.index]); break;
            case CHAIN:  DrawChain(chainView[d.index], view[d.index].body, view[d.index + 1].body); break;
            case KABOOMER: {
                Kaboomer k = g.kaboomers[d.index];
                k.pos = Projected(k.pos, k.z);
                k.lookAt = Projected(k.lookAt, k.z);
                DrawKaboomer(k);
                break;
            }
            case WOLF: {  // one at a time, so it can sit between others
                Wolves one = g.wolves;
                one.wolves = { g.wolves.wolves[d.index] };
                one.wolves[0].pos = Projected(one.wolves[0].pos, one.wolves[0].z);
                DrawWolves(one);
                break;
            }
            case YETI: {
                Yetis one = g.yetis;
                one.yetis = { g.yetis.yetis[d.index] };
                one.yetis[0].pos = Projected(one.yetis[0].pos, one.yetis[0].z);
                DrawYetis(one);
                break;
            }
            case GULL: {
                Gulls one = g.gulls;
                one.gulls = { g.gulls.gulls[d.index] };
                one.gulls[0].pos = Projected(one.gulls[0].pos, one.gulls[0].z);
                one.bombs.clear();
                DrawGulls(one);
                break;
            }
        }
    }
    Gulls bombs = g.gulls;  // the fart bombs, without the gulls
    bombs.gulls.clear();
    for (FartBomb& b : bombs.bombs) b.pos = Projected(b.pos, b.z);
    DrawGulls(bombs);
    DrawRock(g.rock); 
    DrawCoop(pv, chains);

    Items items = g.items;  // arrows where they're seen, pickups on the floor
    for (Arrow& a : items.arrows) a.pos = Projected(a.pos, a.z);
    for (ItemSpawn& sp : items.spawns) sp.pos = Projected(sp.pos, cfg::DEPTH_MID);
    for (int i = 0; i < ps.count; i++) items.lash[i].tip = Projected(items.lash[i].tip, ps[i].body.z);
    DrawItems(items, pv);
    DrawEffects(g.effects);
    if (!hidden) DrawCarriedCargo(g.mountain, view[0].body.pos, view[0].facing);  // the delivery on P1's back (Josefine)

    // The rock's front faces last: they're in front of everything (Josefine's tiles).
    DrawMountainWorld(g.mountain);
    DrawHints(g);
    DrawVan(g.van);  // on the road in front of the mountain
    EndMode2D();
    DrawStormSnow(g.mountain);  // only in a storm (Josefine)
    if (IsDarkTheme(g.mountain.level.theme))  // the cave: only near the lights (Josefine)
    {
        std::vector<Vector2> lit;  // every player, where they're drawn (also players 3 and 4)
        for (int i = 0; i < ps.count; i++) lit.push_back(view[i].body.pos);
        DrawCaveDarkness(g.mountain, CaveLights(g.mountain, lit));
    }

    DrawMountainHud(g.mountain, cfg::SCREEN_W, cfg::SCREEN_H);
    if (g.showControls)
    {
        // Short lines so the help fits on screen with the chunky pixel font (Josefine).
        Color c = HasDarkSky(g.mountain.level.theme) ? LIGHTGRAY : DARKGRAY;  // readable on every sky
        const int lh = UILineHeight(18);
        DrawUI("P1: WASD walk (W/S in and out)   Space jump   LShift grip   Q push/grab   E use", 20, 16, 18, c);
        DrawUI("P2: arrows walk   RShift jump   - grip   . push/grab   Enter use", 20, 16 + lh, 18, c);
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
