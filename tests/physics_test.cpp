// Player/chain/Kaboomer physics, run headless on small text levels (Bastian).

#include <cmath>
#include <cstdio>
#include <string>

#include "check.h"
#include "../src/config.h"
#include "../src/game.h"
#include "raymath.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static std::string Row(int width, char fill) { return std::string(width, fill) + "\n"; }

static Game GameFor(const std::string& text) {
    Level level;
    ParseLevel(level, text);
    Game g;
    InitGameFromLevel(g, level);
    return g;
}

// A rock ledge on the left (top at y = 320, edge at x = 400) and a deep drop on the right.
static Game LedgeGame() {
    std::string t;
    for (int r = 0; r < 7; r++) t += Row(20, '.');
    t += "..S.................\n";
    for (int r = 0; r < 16; r++) t += "##########..........\n";
    t += Row(20, '#');
    return GameFor(t);
}

// Long flat floor with its top at y = 480. Optional K for a Kaboomer at column 2.
static Game FlatGame(bool kaboomer = false) {
    std::string t;
    for (int r = 0; r < 11; r++) t += Row(60, '.');
    std::string last = Row(60, '.');
    last[50] = 'S';
    if (kaboomer) last[2] = 'K';
    t += last;
    t += Row(60, '#') + Row(60, '#');
    return GameFor(t);
}

static void Place(Game& g, Vector2 a, Vector2 b) {
    g.kaboomers.clear();
    ResetPlayer(g.p1, a);
    ResetPlayer(g.p2, b);
    ResetChain(g.chain, a, b);
}

static void Run(Game& g, float seconds) {
    for (int i = 0; i < (int)(seconds / cfg::FIXED_DT); i++) StepGame(g);
}

static bool Finite(const Game& g) {
    auto ok = [](const Body& b) { return std::isfinite(b.pos.x) && std::isfinite(b.pos.y); };
    if (!ok(g.p1.body) || !ok(g.p2.body)) return false;
    for (const Body& l : g.chain.links) if (!ok(l)) return false;
    return true;
}

static float Stretch(const Game& g) {
    return Vector2Distance(g.p1.body.pos, g.p2.body.pos) / cfg::CHAIN_LENGTH;
}

static const float MAX_STRETCH = 1.0f + cfg::CHAIN_MAX_STRETCH + 0.01f;

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
TEST(chain_hang_from_grip) {
    Game g = LedgeGame();
    Place(g, { 380, 300 }, { 425, 300 });
    g.p1.input.gripHeld = true;
    float peak = 0.0f;
    for (int i = 0; i < (int)(8.0f / cfg::FIXED_DT); i++) {
        StepGame(g);
        peak = fmaxf(peak, Stretch(g));
    }
    CHECK(Finite(g));
    CHECK(g.p1.gripping);
    CHECK(g.p2.body.pos.y > g.p1.body.pos.y + 150.0f);   // hangs below
    CHECK(Stretch(g) > 1.03f && Stretch(g) < 1.25f);     // a bit elastic
    CHECK(peak <= MAX_STRETCH);
    CHECK(Vector2Length(g.p2.body.vel) < 20.0f);         // bouncing settles
}

TEST(chain_wraps_over_rock_edge) {
    // P1 grips 100 px back from the edge; the chain must bend over the corner
    // instead of cutting through the rock.
    Game g = LedgeGame();
    Place(g, { 300, 300 }, { 425, 300 });
    g.p1.input.gripHeld = true;
    Run(g, 4.0f);
    bool inRock = false;
    for (const Body& l : g.chain.links) inRock |= IsSolidAt(g.mountain.level, l.pos);
    CHECK(Finite(g));
    CHECK(!inRock);
    CHECK(g.p2.body.pos.y > 400.0f);  // P2 really hangs down the cliff face
}

TEST(chain_catches_a_fall_elastically) {
    Game g = LedgeGame();
    Place(g, { 380, 300 }, { 440, 220 });
    g.p1.input.gripHeld = true;
    float peak = 0.0f;
    int bounces = 0;
    float prevVy = 0.0f;
    for (int i = 0; i < (int)(6.0f / cfg::FIXED_DT); i++) {
        StepGame(g);
        peak = fmaxf(peak, Stretch(g));
        float vy = g.p2.body.vel.y;
        if (prevVy > 30.0f && vy <= 30.0f) bounces++;
        prevVy = vy;
    }
    CHECK(Finite(g));
    CHECK(peak > 1.08f);          // gives when caught, not rigid
    CHECK(peak <= MAX_STRETCH);   // hard cap holds
    CHECK(bounces >= 1 && bounces <= 6);
}

TEST(chain_rests_on_flat_ground) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 400, 460 });
    Run(g, 4.0f);
    float drift = fabsf(g.p1.body.pos.x - 300.0f) + fabsf(g.p2.body.pos.x - 400.0f);
    // Only links you can see: the one right under each player (hidden behind
    // the square) still wobbles ~2 px. Known, see docs/bastian.md.
    auto hidden = [&](Vector2 p) {
        for (const Player* pl : { &g.p1, &g.p2 }) {
            if (fabsf(p.x - pl->body.pos.x) < cfg::PLAYER_SIZE * 0.5f &&
                fabsf(p.y - pl->body.pos.y) < cfg::PLAYER_SIZE * 0.5f) return true;
        }
        return false;
    };
    float maxLinkSpeed = 0.0f;
    for (const Body& l : g.chain.links) {
        if (!hidden(l.pos)) maxLinkSpeed = fmaxf(maxLinkSpeed, Vector2Length(l.vel));
    }
    CHECK(Finite(g));
    CHECK(drift < 1.0f);
    CHECK(g.p1.contacts.ground && g.p2.contacts.ground);
    CHECK(maxLinkSpeed < 5.0f);
}

TEST(chain_drags_partner) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 200, 460 });
    g.p1.input.move = 1.0f;
    Run(g, 3.0f);
    CHECK(Finite(g));
    CHECK(g.p2.body.pos.x > 400.0f);                                 // dragged along
    CHECK(g.p1.body.pos.x - 300.0f < 3.0f * cfg::GROUND_SPEED);      // and it slows P1
}

TEST(swing_pumping_builds_height) {
    Game g = LedgeGame();
    Place(g, { 380, 300 }, { 425, 300 });
    g.p1.input.gripHeld = true;
    Run(g, 4.0f);  // settle
    float hangY = g.p2.body.pos.y, highest = hangY;
    for (int i = 0; i < (int)(8.0f / cfg::FIXED_DT); i++) {
        g.p2.input.move = g.p2.body.vel.x >= 0.0f ? 1.0f : -1.0f;  // pump with the motion
        StepGame(g);
        highest = fminf(highest, g.p2.body.pos.y);
    }
    CHECK(Finite(g));
    CHECK(hangY - highest > 100.0f);
}

TEST(no_grip_gets_dragged_over_edge) {
    Game g = LedgeGame();
    Place(g, { 300, 300 }, { 425, 300 });
    float startX = g.p1.body.pos.x;
    Run(g, 5.0f);
    CHECK(Finite(g));
    CHECK(g.p1.body.pos.x > startX + 20.0f);
}

TEST(wall_grip_and_jump_off) {
    std::string t;
    for (int r = 0; r < 19; r++) t += std::string(r == 5 ? "..S........." : "............") + "########\n";
    t += Row(20, '#');
    Game g = GameFor(t);  // wall face at x = 480
    Place(g, { 459, 300 }, { 360, 300 });
    g.p1.input.gripHeld = true;
    Run(g, 0.25f);
    CHECK(g.p1.gripping);

    SetPlayerInput(g.p1, { 0.0f, true, true });  // jump while still holding grip
    StepGame(g);
    CHECK(!g.p1.gripping);
    CHECK(g.p1.body.vel.y < -300.0f && g.p1.body.vel.x < -100.0f);  // up and away from the wall
}

TEST(kaboomer_launches_players) {
    Game g = FlatGame(true);
    CHECK(g.kaboomers.size() == 1);
    ResetPlayer(g.p1, { 400, 460 });
    ResetPlayer(g.p2, { 520, 460 });
    ResetChain(g.chain, g.p1.body.pos, g.p2.body.pos);
    g.p1.input.gripHeld = true;  // the blast should knock P1 loose

    bool fused = false, exploded = false;
    float highest = 460.0f, blastX = 0.0f, startDist = 0.0f, maxDist = 0.0f;
    for (int i = 0; i < (int)(8.0f / cfg::FIXED_DT); i++) {
        StepGame(g);
        const Kaboomer& k = g.kaboomers[0];
        if (k.state == KaboomerState::Fuse) fused = true;
        if (k.state == KaboomerState::Exploded && !exploded) {
            exploded = true;
            blastX = k.pos.x;
            startDist = fabsf(g.p1.body.pos.x - blastX);
        }
        if (exploded) { highest = fminf(highest, g.p1.body.pos.y); maxDist = fmaxf(maxDist, fabsf(g.p1.body.pos.x - blastX)); }
    }
    CHECK(Finite(g));
    CHECK(fused);
    CHECK(exploded);
    CHECK(460.0f - highest > 60.0f);  // thrown into the air
    CHECK(maxDist - startDist > 30.0f);  // and away from the bomb
}

TEST(level_file_spawns_kaboomer) {
    Level level;
    CHECK(LoadLevel(level, "levels/level1.txt"));
    CHECK(level.kaboomerSpawns.size() >= 1);
}

// ---------------------------------------------------------------------------
// Player vs player: collision, push (tap) and grab (hold)
// ---------------------------------------------------------------------------
static void Tap(Player& p)   { SetPlayerInput(p, { 0.0f, false, false, true, true }); }
static void Hold(Player& p)  { SetPlayerInput(p, { 0.0f, false, false, true, true }); }  // press and keep holding
static void Release(Player& p) { SetPlayerInput(p, { 0.0f, false, false, false, false }); }

TEST(players_cant_walk_through_each_other) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 400, 460 });
    g.p1.input.move = 1.0f;  // walk straight into P2
    float minGap = 1e9f;
    for (int i = 0; i < (int)(2.0f / cfg::FIXED_DT); i++) {
        StepGame(g);
        minGap = fminf(minGap, fabsf(g.p2.body.pos.x - g.p1.body.pos.x));
    }
    CHECK(Finite(g));
    CHECK(minGap > cfg::PLAYER_SIZE - 1.0f);  // never overlap
    CHECK(g.p2.body.pos.x > 410.0f);          // P1 shoves P2 along
}

TEST(stand_and_jump_on_partners_head) {
    Game g = FlatGame();
    Place(g, { 300, 380 }, { 300, 460 });  // P1 drops onto P2's head
    Run(g, 1.0f);
    CHECK(Finite(g));
    CHECK(fabsf(g.p1.body.pos.y - (460.0f - cfg::PLAYER_SIZE)) < 1.5f);  // resting on top
    CHECK(g.p1.contacts.ground);
    CHECK(fabsf(g.p2.body.pos.y - 460.0f) < 1.0f);  // P2 isn't squashed into the floor

    SetPlayerInput(g.p1, { 0.0f, true, false });  // jump off the head
    StepGame(g);
    CHECK(g.p1.body.vel.y < -300.0f);
}

TEST(tap_pushes_partner) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 345, 460 });
    Tap(g.p1);
    StepGame(g);
    Release(g.p1);
    StepGame(g);
    CHECK(!g.p1.grabbing);
    CHECK(g.p2.body.vel.x > 200.0f);  // shoved away
    float highest = g.p2.body.pos.y;
    for (int i = 0; i < 60; i++) { StepGame(g); highest = fminf(highest, g.p2.body.pos.y); }
    CHECK(460.0f - highest > 20.0f);  // and up off the ground
}

TEST(push_boosts_partner_standing_on_head) {
    Game g = FlatGame();
    Place(g, { 300, 380 }, { 300, 460 });
    Run(g, 1.0f);  // P1 now stands on P2's head
    Tap(g.p2);
    StepGame(g);
    Release(g.p2);
    float highest = g.p1.body.pos.y;
    for (int i = 0; i < 90; i++) { StepGame(g); highest = fminf(highest, g.p1.body.pos.y); }
    CHECK(Finite(g));
    CHECK(420.0f - highest > 100.0f);  // launched well above a normal jump from the head
}

TEST(push_out_of_reach_does_nothing) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 450, 460 });
    Tap(g.p1);
    StepGame(g);
    Release(g.p1);
    StepGame(g);
    CHECK(fabsf(g.p2.body.vel.x) < 1.0f);
}

TEST(hold_grabs_and_drags_partner) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 345, 460 });
    Hold(g.p1);
    Run(g, 0.5f);
    CHECK(g.p1.grabbing);

    SetPlayerInput(g.p1, { -1.0f, false, false, false, true });  // walk away while holding
    float maxDist = 0.0f;
    for (int i = 0; i < (int)(1.5f / cfg::FIXED_DT); i++) {
        StepGame(g);
        maxDist = fmaxf(maxDist, Vector2Distance(g.p1.body.pos, g.p2.body.pos));
    }
    CHECK(Finite(g));
    CHECK(g.p2.body.pos.x < 200.0f);                      // P2 came along
    CHECK(maxDist < cfg::INTERACT_REACH + 3.0f);          // at hand distance, not chain length

    Release(g.p1);
    StepGame(g);
    CHECK(!g.p1.grabbing);
}

TEST(grab_partner_while_gripping_a_wall) {
    std::string t;
    for (int r = 0; r < 19; r++) t += std::string(r == 5 ? "..S........." : "............") + "########\n";
    t += Row(20, '#');
    Game g = GameFor(t);  // wall face at x = 480
    Place(g, { 459, 300 }, { 420, 300 });
    g.p1.input.gripHeld = true;
    SetPlayerInput(g.p1, { 0.0f, false, true, true, true });  // grip + hold grab
    Run(g, 2.0f);
    CHECK(Finite(g));
    CHECK(g.p1.gripping && g.p1.grabbing);
    CHECK(Vector2Distance(g.p1.body.pos, g.p2.body.pos) < cfg::INTERACT_REACH + 3.0f);  // P2 hangs from P1's hand
}

// ---------------------------------------------------------------------------
// Kaboomer moods
// ---------------------------------------------------------------------------
TEST(kaboomer_stays_calm_behind_rock) {
    // A rock wall between the Kaboomer and the players: it can't see them.
    std::string t;
    for (int r = 0; r < 9; r++) t += std::string(10, '.') + "#" + std::string(49, '.') + "\n";
    t += std::string(10, '.') + "#" + std::string(49, '.') + "\n";
    std::string last = std::string(10, '.') + "#" + std::string(49, '.') + "\n";
    last[3] = 'K';
    last[50] = 'S';
    t += last;
    t += Row(60, '#') + Row(60, '#');
    Game g = GameFor(t);
    ResetPlayer(g.p1, { 600, 460 });
    ResetPlayer(g.p2, { 700, 460 });
    ResetChain(g.chain, g.p1.body.pos, g.p2.body.pos);
    bool everAngry = false;
    for (int i = 0; i < (int)(4.0f / cfg::FIXED_DT); i++) {
        StepGame(g);
        everAngry |= g.kaboomers[0].state != KaboomerState::Calm;
    }
    CHECK(!everAngry);
}

TEST(kaboomer_skids_past_if_you_jump) {
    Game g = FlatGame(true);  // Kaboomer at x = 100
    ResetPlayer(g.p1, { 500, 460 });
    ResetPlayer(g.p2, { 740, 460 });
    ResetChain(g.chain, g.p1.body.pos, g.p2.body.pos);

    bool jumped = false, passed = false, fusedBeforePassing = false;
    for (int i = 0; i < (int)(5.0f / cfg::FIXED_DT) && !passed; i++) {
        const Kaboomer& k = g.kaboomers[0];
        // P1 jumps when the charging Kaboomer gets close.
        if (!jumped && k.state == KaboomerState::Rush && g.p1.body.pos.x - k.pos.x < 75.0f) {
            SetPlayerInput(g.p1, { 0.0f, true, false });
            jumped = true;
        }
        StepGame(g);
        if (k.state == KaboomerState::Fuse || k.state == KaboomerState::Exploded) fusedBeforePassing = true;
        if (k.pos.x > g.p1.body.pos.x + 45.0f) passed = true;
    }
    CHECK(jumped);
    CHECK(passed);               // it ran right under P1...
    CHECK(!fusedBeforePassing);  // ...without touching them
}

TEST(normal_jump_does_not_fart) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 400, 460 });
    Run(g, 0.2f);
    SetPlayerInput(g.p1, { 0.0f, true, false });
    Run(g, 0.05f);
    CHECK(g.p1.body.vel.y < -300.0f);  // jumped
    CHECK(g.effects.puffs.empty());
}

TEST(no_double_jump_without_cabbage) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 400, 460 });
    Run(g, 0.2f);
    SetPlayerInput(g.p1, { 0.0f, true, false });
    Run(g, 0.3f);  // in the air, going up slower now
    float vyBefore = g.p1.body.vel.y;
    SetPlayerInput(g.p1, { 0.0f, true, false });  // try a second jump
    StepGame(g);
    CHECK(g.p1.body.vel.y > vyBefore - 50.0f);  // nothing happened
    CHECK(g.effects.puffs.empty());
}

TEST(cabbage_gives_fart_double_jump) {
    // A plant at column 9 (x = 380) on the floor; P1 starts just left of it.
    std::string t;
    for (int r = 0; r < 11; r++) t += Row(60, '.');
    std::string last = Row(60, '.');
    last[9] = 'P';
    last[50] = 'S';
    t += last + Row(60, '#') + Row(60, '#');
    Game g = GameFor(t);
    CHECK(g.plants.size() == 1);
    Place(g, { 330, 460 }, { 250, 460 });
    g.p1.input.move = 1.0f;
    Run(g, 0.5f);  // walk into the cabbage
    CHECK(g.p1.farts == cfg::CABBAGE_FARTS);
    CHECK(g.plants[0].regrow > 0.0f);  // eaten

    g.p1.input.move = 0.0f;
    SetPlayerInput(g.p1, { 0.0f, true, false });
    Run(g, 0.3f);
    SetPlayerInput(g.p1, { 1.0f, true, false });  // second jump in the air: a fart
    StepGame(g);
    CHECK(g.p1.body.vel.y < -500.0f);
    CHECK(g.p1.farts == cfg::CABBAGE_FARTS - 1);
    CHECK(!g.effects.puffs.empty());
    float avgVy = 0.0f;
    for (const Puff& p : g.effects.puffs) avgVy += p.vel.y;
    CHECK(avgVy > 0.0f);  // the cloud goes down, opposite to the jump

    SetPlayerInput(g.p1, { 0.0f, true, false });  // only one fart jump per air time
    StepGame(g);
    CHECK(g.p1.farts == cfg::CABBAGE_FARTS - 1);

    Place(g, { 900, 460 }, { 1000, 460 });  // walk away so nobody eats it again
    Run(g, cfg::PLANT_REGROW_TIME + 0.5f);
    CHECK(g.plants[0].regrow == 0.0f);  // grew back
}

// ---------------------------------------------------------------------------
// Jump pads
// ---------------------------------------------------------------------------
// Two pads side by side at columns 9 and 10 (x = 380, 420) on a flat floor.
static Game PadGame() {
    std::string t;
    for (int r = 0; r < 11; r++) t += Row(60, '.');
    std::string last = Row(60, '.');
    last[9] = 'J';
    last[10] = 'J';
    last[50] = 'S';
    t += last + Row(60, '#') + Row(60, '#');
    Game g = GameFor(t);
    Place(g, { 380, 460 }, { 420, 460 });
    Run(g, 0.3f);
    return g;
}

static float LowestVy(Game& g, Player& p, float seconds) {
    float lowest = 0.0f;
    for (int i = 0; i < (int)(seconds / cfg::FIXED_DT); i++) { StepGame(g); lowest = fminf(lowest, p.body.vel.y); }
    return lowest;  // most upward speed seen
}

TEST(pads_merge_into_one_wide_pad) {
    Game g = PadGame();  // "JJ"
    CHECK(g.pads.pads.size() == 1);
    CHECK_NEAR(g.pads.pads[0].right - g.pads.pads[0].left, 2 * TILE);
}

TEST(pad_launches_whoever_lands_on_it) {
    Game g = PadGame();
    Place(g, { 380, 380 }, { 300, 460 });  // only P1 drops onto the pad
    float p1Vy = LowestVy(g, g.p1, 0.4f);
    CHECK(p1Vy < -1000.0f);
}

TEST(pad_launches_both_the_same) {
    Game g = PadGame();
    Place(g, { 380, 380 }, { 420, 380 });  // both drop onto it together
    float lowest1 = 0.0f, lowest2 = 0.0f, highest = 1e9f;
    for (int i = 0; i < (int)(1.2f / cfg::FIXED_DT); i++) {
        StepGame(g);
        lowest1 = fminf(lowest1, g.p1.body.vel.y);
        lowest2 = fminf(lowest2, g.p2.body.vel.y);
        highest = fminf(highest, g.p1.body.pos.y);
    }
    CHECK(lowest1 < -1000.0f && lowest2 < -1000.0f);
    CHECK(460.0f - highest > 250.0f);  // way higher than a normal jump (~128 px)
}

TEST(pads_do_nothing_when_you_walk_onto_them) {
    Game g = FlatGame();
    std::string t;
    for (int r = 0; r < 11; r++) t += Row(60, '.');
    std::string last = Row(60, '.');
    last[12] = 'J';
    last[50] = 'S';
    t += last + Row(60, '#') + Row(60, '#');
    g = GameFor(t);
    Place(g, { 380, 460 }, { 300, 460 });
    g.p1.input.move = 1.0f;  // walk over the pad at x = 500
    float p1Vy = LowestVy(g, g.p1, 1.0f);
    CHECK(p1Vy > -50.0f);
}

// ---------------------------------------------------------------------------
// Climbing walls
// ---------------------------------------------------------------------------
// A rock block on the right: wall face at x = 480, its top at y = 240.
// A small ledge on the left (x 240-400, top y = 320) for P2 to wait on, so
// the chain starts out in open air. Floor top at y = 720.
static Game ClimbGame() {
    std::string t;
    for (int r = 0; r < 6; r++) t += std::string(r == 5 ? "..S................." : "....................") + "\n";
    for (int r = 6; r < 18; r++) t += std::string(r == 8 ? "......####..########" : "............########") + "\n";
    t += Row(20, '#') + Row(20, '#');
    return GameFor(t);
}

static void GripWall(Player& p, float move) { SetPlayerInput(p, { move, false, true }); }

TEST(climb_up_a_wall) {
    Game g = ClimbGame();
    Place(g, { 459, 500 }, { 440, 700 });  // P2 stands on the floor below
    GripWall(g.p1, 1.0f);                  // grip + push into the wall (it's on the right)
    float startY = g.p1.body.pos.y;
    Run(g, 1.0f);
    CHECK(Finite(g));
    CHECK(g.p1.gripping);
    CHECK(startY - g.p1.body.pos.y > 80.0f);  // moved up the wall
    CHECK(fabsf(g.p1.body.pos.x - 459.0f) < 1.0f);
}

TEST(hang_still_without_pushing_into_wall) {
    Game g = ClimbGame();
    Place(g, { 459, 500 }, { 440, 700 });
    GripWall(g.p1, 0.0f);
    Run(g, 1.0f);
    CHECK(g.p1.gripping);
    CHECK(fabsf(g.p1.body.pos.y - 500.0f) < 1.0f);
}

TEST(climbing_over_the_top_lands_on_it) {
    Game g = ClimbGame();
    Place(g, { 459, 300 }, { 360, 300 });  // P1 near the top, P2 waiting on the ledge
    GripWall(g.p1, 1.0f);
    Run(g, 2.0f);
    CHECK(Finite(g));
    CHECK(!g.p1.gripping);
    CHECK(g.p1.body.pos.x > 480.0f);   // over the edge...
    CHECK(g.p1.body.pos.y < 240.0f);   // ...and standing on top
    CHECK(g.p1.contacts.ground);
}

static float SecondsUntilLetGo(Game& g, float maxSeconds) {
    for (int i = 0; i < (int)(maxSeconds / cfg::FIXED_DT); i++) {
        StepGame(g);
        if (!g.p1.gripping) return i * cfg::FIXED_DT;
    }
    return maxSeconds;
}

TEST(stamina_runs_out_hanging) {
    Game g = ClimbGame();
    Place(g, { 459, 450 }, { 300, 300 });  // P2 on the ledge: chain slack, no load
    GripWall(g.p1, 0.0f);
    float alone = SecondsUntilLetGo(g, 15.0f);
    CHECK(alone > 6.0f && alone < 10.0f);  // hangs ~8 s, then the arms give out
    CHECK(g.p1.stamina <= 0.0f);
}

TEST(stamina_drains_faster_with_partner_on_chain) {
    Game g = ClimbGame();
    Place(g, { 459, 300 }, { 420, 420 });  // P2 in the air: it drops and hangs from P1
    GripWall(g.p1, 0.0f);
    float loaded = SecondsUntilLetGo(g, 15.0f);
    CHECK(loaded < 6.0f);
}

TEST(stamina_recovers_on_the_ground) {
    Game g = ClimbGame();
    Place(g, { 459, 450 }, { 300, 300 });
    GripWall(g.p1, 0.0f);
    SecondsUntilLetGo(g, 15.0f);           // hang until exhausted, then fall to the floor
    SetPlayerInput(g.p1, { 0.0f, false, false });
    Run(g, 3.0f);
    CHECK(g.p1.contacts.ground);
    CHECK(g.p1.stamina > 0.99f);
}

TEST(climbing_hauls_partner_up) {
    Game g = ClimbGame();
    Place(g, { 459, 560 }, { 440, 700 });  // P2 on the floor, chain about to go taut
    GripWall(g.p1, 1.0f);
    float p2Start = g.p2.body.pos.y;
    Run(g, 2.0f);
    CHECK(Finite(g));
    CHECK(p2Start - g.p2.body.pos.y > 60.0f);  // P2 got lifted off the floor
}

// ---------------------------------------------------------------------------
// Carrying your partner on your head
// ---------------------------------------------------------------------------
static Game StackedGame() {
    Game g = FlatGame();
    Place(g, { 300, 380 }, { 300, 460 });  // P1 drops onto P2's head
    Run(g, 1.0f);
    return g;
}

TEST(rider_stays_on_top_while_partner_walks) {
    Game g = StackedGame();
    SetPlayerInput(g.p2, { 1.0f, false, false });   // P2 walks right...
    Run(g, 1.0f);
    SetPlayerInput(g.p2, { -1.0f, false, false });  // ...then turns around
    Run(g, 0.8f);
    CHECK(Finite(g));
    CHECK(fabsf(g.p2.body.pos.x - 300.0f) > 50.0f);         // P2 really moved
    CHECK(fabsf(g.p1.body.pos.x - g.p2.body.pos.x) < 4.0f);  // P1 still right on top
    CHECK(g.p1.contacts.onPartner);
}

TEST(rider_can_walk_off_the_partner) {
    Game g = StackedGame();
    SetPlayerInput(g.p1, { 1.0f, false, false });  // P1 walks while P2 stands still
    Run(g, 0.6f);
    CHECK(!g.p1.contacts.onPartner);
    CHECK(g.p1.body.pos.x - g.p2.body.pos.x > cfg::PLAYER_SIZE);
}

static float JumpHeight(Game& g, Player& p) {
    float start = p.body.pos.y, highest = start;
    SetPlayerInput(p, { 0.0f, true, false });
    for (int i = 0; i < 120; i++) { StepGame(g); highest = fminf(highest, p.body.pos.y); }
    return start - highest;
}

TEST(carrying_partner_halves_jump_height) {
    Game alone = FlatGame();
    Place(alone, { 100, 460 }, { 300, 460 });
    Run(alone, 1.0f);
    float normal = JumpHeight(alone, alone.p2);

    Game g = StackedGame();
    float riderStart = g.p1.body.pos.y;
    float carrying = JumpHeight(g, g.p2);
    CHECK(carrying > normal * 0.4f && carrying < normal * 0.6f);
    CHECK(fabsf(g.p1.body.pos.y - riderStart) < 1.5f);  // the rider went up with P2 and landed back on top
    CHECK(g.p1.contacts.onPartner);
}

// ---------------------------------------------------------------------------
// Hauling your dangling partner up the chain
// ---------------------------------------------------------------------------
static void HoldHaul(Player& p, bool grip) { SetPlayerInput(p, { 0.0f, false, grip, true, true }); }

TEST(haul_partner_up_from_a_wall_grip) {
    Game g = ClimbGame();
    Place(g, { 459, 300 }, { 420, 420 });  // P2 drops and dangles below P1
    GripWall(g.p1, 0.0f);
    Run(g, 1.0f);
    float hangY = g.p2.body.pos.y;
    CHECK(hangY - g.p1.body.pos.y > 180.0f);  // dangling at the end of the chain

    HoldHaul(g.p1, true);
    StepGame(g);
    SetPlayerInput(g.p1, { 0.0f, false, true, false, true });
    Run(g, 2.0f);
    CHECK(Finite(g));
    CHECK(g.p1.gripping);
    CHECK(hangY - g.p2.body.pos.y > 120.0f);                               // hauled way up
    CHECK(Vector2Distance(g.p1.body.pos, g.p2.body.pos) <= cfg::INTERACT_REACH + 5.0f);
    CHECK(g.p1.grabbing);                                                  // and caught by the hand
}

TEST(haul_partner_up_over_a_ledge) {
    Game g = LedgeGame();  // ledge top y = 320, edge x = 400
    Place(g, { 330, 300 }, { 450, 300 });         // P2 beside the edge: drops and dangles over it
    SetPlayerInput(g.p1, { 0.0f, false, true });  // P1 grips the ledge top as an anchor
    Run(g, 1.0f);
    float hangY = g.p2.body.pos.y;
    HoldHaul(g.p1, true);
    StepGame(g);
    SetPlayerInput(g.p1, { 0.0f, false, true, false, true });
    Run(g, 2.5f);
    CHECK(Finite(g));
    CHECK(hangY > 500.0f);                    // really was dangling below the ledge
    CHECK(g.p2.body.pos.y < 320.0f);          // hauled up over the edge
    CHECK(g.p2.body.pos.x < 400.0f);          // ...and onto the ledge
}

TEST(chain_pays_back_out_after_hauling) {
    Game g = ClimbGame();
    Place(g, { 459, 300 }, { 420, 420 });
    GripWall(g.p1, 0.0f);
    Run(g, 1.0f);
    HoldHaul(g.p1, true);
    StepGame(g);
    SetPlayerInput(g.p1, { 0.0f, false, true, false, true });
    Run(g, 0.6f);
    CHECK(g.chain.length < cfg::CHAIN_LENGTH - 60.0f);
    GripWall(g.p1, 0.0f);  // stop hauling
    Run(g, 1.5f);
    CHECK_NEAR(g.chain.length, cfg::CHAIN_LENGTH);
    CHECK(Finite(g));
}

// ---------------------------------------------------------------------------
// Nobody gets rocketed off: random button mashing on the real mountain
// ---------------------------------------------------------------------------
static PlayerInput RandomInput(unsigned& s, bool haulHeavy) {
    auto r = [&]() { s = s * 1103515245u + 12345u; return (s >> 16) & 0x7fff; };
    PlayerInput in{};
    in.move = (float)((int)(r() % 3) - 1);
    in.jumpPressed = r() % 10 == 0;
    in.gripHeld = r() % (haulHeavy ? 2 : 3) == 0;
    in.interactHeld = r() % (haulHeavy ? 2 : 3) == 0;
    in.interactPressed = in.interactHeld && r() % 4 == 0;
    return in;
}

TEST(random_mashing_never_rockets_anyone) {
    // Worst intended speed without pads/Kaboomers: a push (900) on top of a
    // jump or fall. Anything way past that is the physics flinging someone.
    float worst = 0.0f;
    for (int seed = 1; seed <= 16; seed++) {
        bool haulHeavy = seed % 2 == 0;
        Game g;
        InitGame(g, "levels/level1.txt");
        g.kaboomers.clear();
        g.pads.pads.clear();
        unsigned s = seed * 7919u;
        PlayerInput in1{}, in2{};
        int hold = haulHeavy ? 60 : 15;
        for (int step = 0; step < 120 * 12; step++) {
            bool fresh = step % hold == 0;
            if (fresh) { in1 = RandomInput(s, haulHeavy); in2 = RandomInput(s, haulHeavy); }
            PlayerInput a = in1, b = in2;
            if (!fresh) a.jumpPressed = b.jumpPressed = a.interactPressed = b.interactPressed = false;
            SetPlayerInput(g.p1, a);
            SetPlayerInput(g.p2, b);
            StepGame(g);
            // Falling into a chasm gets you real speed: start over, like the game does.
            float bottom = g.mountain.level.height * TILE;
            if (g.p1.body.pos.y > bottom || g.p2.body.pos.y > bottom) {
                ResetGame(g);
                g.kaboomers.clear();
                g.pads.pads.clear();
                continue;
            }
            worst = fmaxf(worst, fmaxf(Vector2Length(g.p1.body.vel), Vector2Length(g.p2.body.vel)));
        }
        CHECK(Finite(g));
    }
    CHECK(worst < 1700.0f);
}

// ---------------------------------------------------------------------------
// Bow and whip
// ---------------------------------------------------------------------------
// A hall: ceiling bottom at y = `ceilingRows` * 40, floor top at y = 600.
static Game HallGame(int ceilingRows, const char* extraRow14 = nullptr) {
    std::string t;
    for (int r = 0; r < 15; r++) {
        if (r < ceilingRows) { t += Row(30, '#'); continue; }
        std::string row = Row(30, '.');
        if (r == 14) {
            row[2] = 'S';
            if (extraRow14) for (int c = 0; extraRow14[c]; c++) if (extraRow14[c] != '.') row[c] = extraRow14[c];
        }
        t += row;
    }
    t += Row(30, '#') + Row(30, '#');
    return GameFor(t);
}

static PlayerInput UseDown(float move = 0.0f) { return { move, false, false, false, false, true, true }; }
static PlayerInput UseHeld(float move = 0.0f) { return { move, false, false, false, false, false, true }; }
static void Give(Player& p, ItemKind kind) { p.item = kind; p.itemUses = kind == ItemKind::Bow ? cfg::BOW_ARROWS : cfg::WHIP_USES; }

TEST(walk_over_a_bow_to_pick_it_up) {
    Game g = HallGame(5, "..........B");  // bow at column 10 (x = 420)
    CHECK(g.items.spawns.size() == 1);
    Place(g, { 340, 580 }, { 300, 580 });
    SetPlayerInput(g.p1, { 1.0f, false, false });
    Run(g, 0.6f);
    CHECK(g.p1.item == ItemKind::Bow);
    CHECK(g.p1.itemUses == cfg::BOW_ARROWS);
    CHECK(g.items.spawns[0].regrow > 0.0f);  // gone from the spot for now
}

TEST(arrow_sticks_in_the_ceiling_and_you_can_swing_on_its_rope) {
    Game g = HallGame(5);  // ceiling at y = 200
    Place(g, { 300, 580 }, { 260, 580 });
    Give(g.p1, ItemKind::Bow);
    SetPlayerInput(g.p1, UseDown(1.0f));   // face right, start aiming
    StepGame(g);
    SetPlayerInput(g.p1, UseHeld());
    Run(g, 0.5f);                          // aim up
    SetPlayerInput(g.p1, {});              // release: shoot
    Run(g, 0.6f);
    CHECK(g.items.arrows.size() == 1);
    CHECK(g.items.arrows[0].stuck);
    CHECK(g.items.arrows[0].pos.y < 210.0f);  // in the ceiling
    CHECK(g.items.arrows[0].where == ArrowStuck::Ceiling);  // so it has a rope
    CHECK(g.p1.itemUses == cfg::BOW_ARROWS - 1);

    // Put P1 next to the rope, grab it with the grip button, and pump.
    Vector2 anchor = g.items.arrows[0].pos;
    Place(g, { anchor.x + 10.0f, anchor.y + 120.0f }, { anchor.x, 580.0f });
    SetPlayerInput(g.p1, { 0.0f, false, true });
    StepGame(g);
    CHECK(g.p1.swinging);
    float minX = 1e9f, maxX = -1e9f, worstOver = 0.0f;
    for (int i = 0; i < 240; i++) {
        float move = (i / 40) % 2 == 0 ? 1.0f : -1.0f;  // pump back and forth
        SetPlayerInput(g.p1, { move, false, true });
        StepGame(g);
        minX = fminf(minX, g.p1.body.pos.x);
        maxX = fmaxf(maxX, g.p1.body.pos.x);
        worstOver = fmaxf(worstOver, Vector2Distance(g.p1.body.pos, anchor) - g.p1.swingLength);
    }
    CHECK(Finite(g));
    CHECK(g.p1.swinging);
    CHECK(maxX - minX > 80.0f);  // really swinging
    CHECK(worstOver < 2.0f);     // the rope holds

    SetPlayerInput(g.p1, { 0.0f, true, true });  // jump off
    StepGame(g);
    CHECK(!g.p1.swinging);
    CHECK(g.p1.body.vel.y < -300.0f);
}

TEST(arrow_blows_up_a_kaboomer) {
    Game g = FlatGame(true);  // Kaboomer at x = 100
    Place(g, { 500, 460 }, { 560, 460 });
    g.kaboomers.assign(1, MakeKaboomer({ 200, 460 }));
    Give(g.p1, ItemKind::Bow);
    SetPlayerInput(g.p1, UseDown(-1.0f));  // face left, quick tap: nearly flat shot
    StepGame(g);
    SetPlayerInput(g.p1, {});
    bool exploded = false;
    for (int i = 0; i < 120 && !exploded; i++) {
        StepGame(g);
        exploded = g.kaboomers[0].state == KaboomerState::Exploded;
    }
    CHECK(exploded);
    CHECK(g.items.arrows.empty());  // the arrow is used up
}

TEST(whip_hooks_the_ceiling_and_holds_you) {
    Game g = HallGame(9);  // ceiling at y = 360
    Place(g, { 300, 500 }, { 260, 580 });  // P1 in the air
    Give(g.p1, ItemKind::Whip);
    SetPlayerInput(g.p1, UseDown(1.0f));
    StepGame(g);
    CHECK(g.p1.swinging);
    CHECK(g.p1.swingFromWhip);
    CHECK(g.p1.swingAnchor.y < 365.0f);  // hooked into the ceiling
    SetPlayerInput(g.p1, UseHeld());
    Run(g, 1.0f);
    CHECK(Finite(g));
    CHECK(g.p1.swinging);
    CHECK(!g.p1.contacts.ground);  // still hanging, not on the floor
    CHECK(Vector2Distance(g.p1.body.pos, g.p1.swingAnchor) < g.p1.swingLength + 2.0f);

    SetPlayerInput(g.p1, {});  // let go of the button: drop
    Run(g, 1.0f);
    CHECK(!g.p1.swinging);
    CHECK(g.p1.contacts.ground);
    CHECK(g.p1.itemUses == cfg::WHIP_USES - 1);
}

TEST(whip_pulls_a_falling_partner_to_you) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 460, 300 });  // P2 up in the air, to the right
    Give(g.p1, ItemKind::Whip);
    SetPlayerInput(g.p1, UseDown(1.0f));
    StepGame(g);
    CHECK(!g.p1.swinging);
    CHECK(g.p2.body.vel.x < -300.0f);  // yanked toward P1
}

TEST(items_run_out_and_come_back) {
    Game g = HallGame(5, "...B");  // bow at column 3 (x = 140)
    Place(g, { 140, 580 }, { 200, 580 });
    StepGame(g);
    CHECK(g.p1.item == ItemKind::Bow);
    Place(g, { 300, 580 }, { 340, 580 });  // walk away from the spot
    Give(g.p1, ItemKind::Bow);
    for (int shot = 0; shot < cfg::BOW_ARROWS; shot++) {
        SetPlayerInput(g.p1, UseDown(1.0f));
        StepGame(g);
        SetPlayerInput(g.p1, {});
        Run(g, 0.1f);
    }
    CHECK(g.p1.item == ItemKind::None);  // out of arrows
    CHECK(g.items.spawns[0].regrow > 0.0f);
    Run(g, cfg::ITEM_RESPAWN_TIME);
    CHECK(g.items.spawns[0].regrow <= 0.0f);  // back on its spot
}

// ---------------------------------------------------------------------------
// Seagulls and their fart bombs
// ---------------------------------------------------------------------------
TEST(gull_flies_past_and_bombs_a_player) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 640, 460 });
    g.gulls.lanes.clear();
    g.gulls.gulls.push_back(MakeGull({ 100, 160 }, 1));  // flies right, high above
    bool dropped = false;
    float vxBefore = 0.0f, vxAfter = 0.0f;
    for (int i = 0; i < 120 * 4 && g.gulls.hits == 0; i++) {
        vxBefore = g.p1.body.vel.x;
        StepGame(g);
        vxAfter = g.p1.body.vel.x;
        dropped = dropped || !g.gulls.bombs.empty();
    }
    CHECK(dropped);
    CHECK(g.gulls.hits >= 1);
    CHECK(fabsf(vxAfter - vxBefore) > 100.0f || fabsf(g.p2.body.vel.x) > 100.0f);  // shoved
}

TEST(fart_bomb_knocks_you_off_a_wall) {
    Game g = ClimbGame();
    Place(g, { 459, 450 }, { 300, 300 });
    GripWall(g.p1, 0.0f);
    Run(g, 0.3f);
    CHECK(g.p1.gripping);
    g.gulls.bombs.push_back({ { 459, 350 }, { 0, 0 } });  // dropped right above P1
    Run(g, 0.5f);
    CHECK(g.gulls.hits == 1);
    CHECK(!g.p1.gripping);
}

TEST(arrow_shoots_down_a_gull) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 340, 460 });
    g.gulls.lanes.clear();
    g.gulls.gulls.push_back(MakeGull({ 300, 250 }, 1));
    g.gulls.gulls[0].vel = { 0, 0 };  // hovering, easy target
    g.gulls.gulls[0].dropCooldown = 100.0f;
    Arrow a;
    a.pos = { 300, 420 };
    a.vel = { 0, -900 };  // straight up at it
    g.items.arrows.push_back(a);
    Run(g, 0.4f);
    CHECK(g.gulls.gulls.empty() || g.gulls.gulls[0].shot);
    CHECK(g.items.arrows.empty());
}

TEST(level_lane_sends_gulls_past) {
    std::string t;
    for (int r = 0; r < 4; r++) t += Row(40, '.');
    std::string lane = Row(40, '.');
    lane[20] = 'M';
    t += lane;
    for (int r = 5; r < 11; r++) t += Row(40, '.');
    std::string last = Row(40, '.');
    last[10] = 'S';
    t += last + Row(40, '#') + Row(40, '#');
    Game g = GameFor(t);
    CHECK(g.gulls.lanes.size() == 1);
    // The camera normally follows the players (UpdateMountain); here it's
    // left where InitGame put it, around the start, which shows the lane.
    Run(g, cfg::GULL_MAX_INTERVAL * 2.0f);
    CHECK(g.gulls.spawned >= 1);
}

static Arrow WallArrow(Vector2 pos, int wallSide) {
    Arrow a;
    a.pos = pos;
    a.stuck = true;
    a.where = ArrowStuck::Wall;
    a.wallSide = wallSide;
    return a;
}

TEST(arrow_shot_into_a_wall_is_a_platform_to_stand_and_jump_on) {
    Game g = ClimbGame();  // wall face at x = 480, floor top at y = 720
    Place(g, { 300, 700 }, { 260, 700 });
    Give(g.p1, ItemKind::Bow);
    SetPlayerInput(g.p1, UseDown(1.0f));
    StepGame(g);
    SetPlayerInput(g.p1, UseHeld());
    Run(g, 0.25f);  // aim a bit up
    SetPlayerInput(g.p1, {});
    Run(g, 0.5f);
    CHECK(g.items.arrows.size() == 1);
    const Arrow a = g.items.arrows[0];
    CHECK(a.where == ArrowStuck::Wall);
    CHECK(a.wallSide == 1);
    CHECK(a.pos.y < 680.0f && a.pos.x > 470.0f);

    // Drop onto it: you stand on it.
    Place(g, { 459, a.pos.y - 80.0f }, { 400, 700 });  // just clear of the wall
    Run(g, 0.8f);
    CHECK(Finite(g));
    CHECK(fabsf(g.p1.body.pos.y - (a.pos.y - cfg::PLAYER_SIZE * 0.5f)) < 1.0f);
    CHECK(g.p1.contacts.ground);

    SetPlayerInput(g.p1, { 0.0f, true, false });  // and jump off it
    StepGame(g);
    CHECK(g.p1.body.vel.y < -500.0f);
}

TEST(jump_up_through_an_arrow_platform_and_land_on_it) {
    Game g = ClimbGame();
    g.items.arrows.push_back(WallArrow({ 479, 650 }, 1));  // 70 px above the floor
    Place(g, { 462, 700 }, { 400, 700 });
    Run(g, 0.3f);
    SetPlayerInput(g.p1, { 0.0f, true, false });
    StepGame(g);
    SetPlayerInput(g.p1, {});
    float highest = 1e9f;
    for (int i = 0; i < 120; i++) { StepGame(g); highest = fminf(highest, g.p1.body.pos.y); }
    CHECK(highest < 650.0f - 20.0f);  // went up through it...
    CHECK(fabsf(g.p1.body.pos.y - 630.0f) < 1.0f);  // ...and landed on top
    CHECK(g.p1.contacts.ground);
}

// ---------------------------------------------------------------------------
// The Yeti
// ---------------------------------------------------------------------------
static const float YETI_GROUND_Y = 480.0f - cfg::YETI_H * 0.5f;  // standing on FlatGame's floor

TEST(yeti_plods_slowly_toward_the_nearest_player) {
    Game g = FlatGame();
    Place(g, { 900, 460 }, { 940, 460 });
    g.yetis.timer = 1000.0f;  // no random ones
    g.yetis.yetis.push_back(MakeYeti({ 300, YETI_GROUND_Y }));
    Run(g, 2.0f);
    float moved = g.yetis.yetis[0].pos.x - 300.0f;
    CHECK(moved > 80.0f && moved < 160.0f);  // toward the players, slowly (~70 px/s)
    CHECK(g.yetis.yetis[0].grounded);
}

TEST(yeti_catches_you_and_yeets_you_sky_high) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 640, 460 });
    g.yetis.timer = 1000.0f;
    g.yetis.yetis.push_back(MakeYeti({ 540, YETI_GROUND_Y }));
    g.yetis.yetis[0].attack = YetiAttack::Throw;
    bool held = false;
    float fastest = 0.0f;
    for (int i = 0; i < 120 * 3 && g.yetis.yeets == 0; i++) {
        StepGame(g);
        const Yeti& y = g.yetis.yetis[0];
        if (y.state == YetiState::Hold) {
            held = true;
            Player& h = y.held == 0 ? g.p1 : g.p2;
            CHECK(h.body.pos.y < y.pos.y - cfg::YETI_H * 0.5f);  // up over its head
        }
    }
    CHECK(held);
    CHECK(g.yetis.yeets == 1);
    for (int i = 0; i < 3; i++) {
        StepGame(g);
        fastest = fmaxf(fastest, fmaxf(Vector2Length(g.p1.body.vel), Vector2Length(g.p2.body.vel)));
    }
    CHECK(fastest > 1500.0f);  // YEET
    CHECK(g.yetis.yetis[0].state == YetiState::Roar);
    float highest = 1e9f;
    for (int i = 0; i < 240; i++) { StepGame(g); highest = fminf(highest, fminf(g.p1.body.pos.y, g.p2.body.pos.y)); }
    // Way up: ~400 px, the partner gets dragged up the chain too (a normal jump is ~128 px).
    CHECK(460.0f - highest > 350.0f);
    CHECK(Finite(g));
}

TEST(yeti_stomp_squishes_you_to_a_third_for_15_seconds) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 680, 460 });
    g.yetis.timer = 1000.0f;
    g.yetis.yetis.push_back(MakeYeti({ 540, YETI_GROUND_Y }));
    g.yetis.yetis[0].attack = YetiAttack::Stomp;
    for (int i = 0; i < 120 * 5 && g.yetis.stomps == 0; i++) StepGame(g);
    CHECK(g.yetis.stomps == 1);
    CHECK(g.yetis.yeets == 0);
    Player& v = g.p1.squishTime > 0.0f ? g.p1 : g.p2;
    CHECK(v.squishTime > 14.0f);
    g.yetis.yetis.clear();  // the yeti leaves; watch the squished player
    Run(g, 1.0f);
    CHECK_NEAR(v.scale, cfg::SQUISH_SCALE);
    CHECK(v.contacts.ground);
    CHECK(fabsf(v.body.pos.y + PlayerSize(v) * 0.5f - 480.0f) < 1.5f);  // small, feet on the floor
    Run(g, 15.0f);
    CHECK_NEAR(v.scale, 1.0f);  // back to normal
    CHECK(fabsf(v.body.pos.y - 460.0f) < 1.5f);
    CHECK(Finite(g));
}

TEST(arrow_stuns_the_yeti) {
    Game g = FlatGame();
    Place(g, { 900, 460 }, { 940, 460 });
    g.yetis.timer = 1000.0f;
    g.yetis.yetis.push_back(MakeYeti({ 600, YETI_GROUND_Y }));
    Arrow a;
    a.pos = { 800, 450 };
    a.vel = { -1000, 0 };
    g.items.arrows.push_back(a);
    Run(g, 0.4f);
    CHECK(g.yetis.yetis[0].state == YetiState::Stunned);
    float x = g.yetis.yetis[0].pos.x;
    Run(g, 1.0f);
    CHECK(fabsf(g.yetis.yetis[0].pos.x - x) < 10.0f);  // sits there dizzy
}

TEST(yetis_show_up_by_themselves_on_the_ground) {
    Game g = FlatGame();
    Place(g, { 2000, 460 }, { 2040, 460 });
    CHECK(g.yetis.yetis.empty());
    g.yetis.timer = 0.05f;
    Run(g, 1.0f);
    CHECK(g.yetis.yetis.size() == 1);
    CHECK(g.yetis.yetis[0].grounded);
    CHECK(fabsf(g.yetis.yetis[0].pos.y - YETI_GROUND_Y) < 2.0f);
}

// ---------------------------------------------------------------------------
// Wolves
// ---------------------------------------------------------------------------
static const float WOLF_GROUND_Y = 480.0f - cfg::WOLF_H * 0.5f - 1.0f;  // on FlatGame's floor

static Game WolfGame(Vector2 a, Vector2 b, float wolfX) {
    Game g = FlatGame();
    Place(g, a, b);
    g.yetis.timer = 1000.0f;
    g.wolves.wolves.clear();
    g.wolves.wolves.push_back(MakeWolf({ wolfX, WOLF_GROUND_Y }));
    return g;
}

TEST(wolf_rests_until_it_sees_you_then_hunts) {
    Game g = WolfGame({ 1000, 460 }, { 1040, 460 }, 300);  // 700 px away: too far to see
    Run(g, 1.0f);
    CHECK(g.wolves.wolves[0].state == WolfState::Rest);
    CHECK(fabsf(g.wolves.wolves[0].pos.x - 300.0f) < 2.0f);
    Place(g, { 600, 460 }, { 640, 460 });  // now in sight
    Run(g, 0.1f);
    CHECK(g.wolves.wolves[0].state == WolfState::Howl);
    Run(g, 1.0f);
    CHECK(g.wolves.wolves[0].pos.x > 350.0f);  // on its way
}

TEST(wolf_catches_and_bites_you) {
    Game g = WolfGame({ 600, 460 }, { 640, 460 }, 300);
    for (int i = 0; i < 120 * 4 && g.wolves.bites == 0; i++) StepGame(g);
    CHECK(g.wolves.bites == 1);
    CHECK(fabsf(g.p1.body.vel.x) > 150.0f || fabsf(g.p2.body.vel.x) > 150.0f);  // shoved
    CHECK(g.wolves.wolves[0].state == WolfState::BackOff);
    CHECK(Finite(g));
}

TEST(you_can_barely_outrun_a_wolf) {
    Game g = WolfGame({ 520, 460 }, { 480, 460 }, 250);
    SetPlayerInput(g.p1, { 1.0f });
    SetPlayerInput(g.p2, { 1.0f });
    Run(g, 2.5f);
    CHECK(g.wolves.bites == 0);
    CHECK(g.p2.body.pos.x - g.wolves.wolves[0].pos.x > 230.0f);  // the gap grew
    CHECK(g.wolves.wolves[0].state == WolfState::Chase);  // but it's still coming
}

TEST(wolves_cant_climb_so_up_a_wall_is_safe) {
    Game g = ClimbGame();
    Place(g, { 459, 420 }, { 360, 300 });  // P1 hangs on the wall, P2 on the ledge
    g.yetis.timer = 1000.0f;
    g.wolves.wolves.clear();
    g.wolves.wolves.push_back(MakeWolf({ 220, 720.0f - cfg::WOLF_H * 0.5f - 1.0f }));
    GripWall(g.p1, 0.0f);
    Run(g, 4.0f);
    CHECK(g.wolves.bites == 0);
    CHECK(g.p1.gripping);
    CHECK(g.wolves.wolves[0].state == WolfState::Chase);
    CHECK(g.wolves.wolves[0].pos.x > 380.0f);  // it came over and waits below
}

TEST(arrow_scares_a_wolf_home) {
    Game g = WolfGame({ 700, 460 }, { 740, 460 }, 400);
    Run(g, 1.0f);  // howls, starts the chase
    CHECK(g.wolves.wolves[0].state == WolfState::Chase);
    Arrow a;
    a.pos = { g.wolves.wolves[0].pos.x + 60.0f, g.wolves.wolves[0].pos.y };
    a.vel = { -1000, 0 };
    g.items.arrows.push_back(a);
    Run(g, 0.2f);
    CHECK(g.wolves.wolves[0].state == WolfState::Scared);
    Run(g, 2.0f);
    CHECK(fabsf(g.wolves.wolves[0].pos.x - 400.0f) < 20.0f);  // ran back to its den
    CHECK(g.wolves.bites == 0);
}

TEST(w_in_the_level_is_a_wolf_on_the_ground) {
    std::string t;
    for (int r = 0; r < 11; r++) t += Row(30, '.');
    t += std::string("..S.........w.................") + "\n" + Row(30, '#') + Row(30, '#');
    Game g = GameFor(t);
    CHECK(g.wolves.wolves.size() == 1);
    Run(g, 0.5f);
    CHECK(g.wolves.wolves[0].grounded);
    CHECK(fabsf(g.wolves.wolves[0].pos.y - WOLF_GROUND_Y) < 2.0f);
}

TEST(yeti_finds_ground_even_past_a_chasm_at_the_screen_edge) {
    // At the start of level 1 there's a chasm right past the right screen edge.
    // (playground.txt = the test level, yetis on; level 1 has "@yeti off" now - Josefine)
    Game g;
    InitGame(g, "levels/playground.txt");
    g.yetis.timer = 0.05f;
    Run(g, 0.5f);
    CHECK(g.yetis.yetis.size() == 1);
}

TEST(debug_spawns_put_a_yeti_and_a_hunting_wolf_next_to_you) {
    Game g = WolfGame({ 600, 460 }, { 640, 460 }, 2000);
    g.wolves.wolves.clear();
    SpawnYetiNear(g.yetis, g.p1.body.pos, 1, g.mountain.level);
    SpawnWolfNear(g.wolves, g.p1.body.pos, -1, g.mountain.level);
    CHECK(g.yetis.yetis.size() == 1);
    CHECK(g.wolves.wolves.size() == 1);
    CHECK(g.yetis.yetis[0].pos.x > 600.0f);
    CHECK(g.wolves.wolves[0].pos.x < 600.0f);
    Run(g, 0.5f);
    CHECK(g.yetis.yetis[0].grounded && g.wolves.wolves[0].grounded);
}

// 30 tiles wide, floor top at y = 480, with a bottomless gap at columns [gapFrom, gapTo].
static Game GapGame(int gapFrom, int gapTo) {
    std::string t;
    for (int r = 0; r < 11; r++) t += Row(30, '.');
    t += std::string("..S...........................") + "\n";
    std::string floor(30, '#');
    for (int c = gapFrom; c <= gapTo; c++) floor[c] = '.';
    t += floor + "\n" + floor + "\n";
    Game g = GameFor(t);
    g.yetis.timer = 1000.0f;
    g.wolves.wolves.clear();
    return g;
}

TEST(wolf_leaps_a_gap_to_get_you) {
    Game g = GapGame(12, 14);  // 3 tiles
    Place(g, { 720, 460 }, { 760, 460 });
    g.wolves.wolves.push_back(MakeWolf({ 340, WOLF_GROUND_Y }));
    Run(g, 3.0f);
    CHECK(g.wolves.wolves[0].pos.x > 600.0f);
    CHECK(g.wolves.wolves[0].pos.y < 480.0f);  // landed on the far side, didn't fall
}

TEST(wolf_waits_at_a_chasm_too_wide_to_jump) {
    Game g = GapGame(10, 17);  // 8 tiles, bottomless
    Place(g, { 780, 460 }, { 820, 460 });
    g.wolves.wolves.push_back(MakeWolf({ 380, WOLF_GROUND_Y }));
    Run(g, 3.0f);
    CHECK(g.wolves.wolves[0].state == WolfState::Chase);
    CHECK(g.wolves.wolves[0].pos.x < 400.0f);  // at the edge...
    CHECK(fabsf(g.wolves.wolves[0].pos.y - WOLF_GROUND_Y) < 2.0f);  // ...not down the hole
}

TEST(yeti_leaps_a_gap_instead_of_falling_in) {
    Game g = GapGame(12, 15);  // 4 tiles
    Place(g, { 860, 460 }, { 900, 460 });
    g.yetis.yetis.push_back(MakeYeti({ 380, YETI_GROUND_Y }));
    Run(g, 6.0f);
    CHECK(g.yetis.yetis.size() == 1);
    CHECK(g.yetis.yetis[0].pos.x > 640.0f);
    CHECK(g.yetis.yetis[0].pos.y < 480.0f);
}

// ---------------------------------------------------------------------------
// 3 and 4 players: one long chain P1-P2-P3-P4
// ---------------------------------------------------------------------------
static float MaxNeighbourGap(const Game& g) {
    float worst = 0.0f;
    for (int k = 0; k + 1 < g.playerCount; k++)
        worst = fmaxf(worst, Vector2Distance(PlayerAt(g, k).body.pos, PlayerAt(g, k + 1).body.pos));
    return worst;
}

TEST(four_players_stand_in_one_chain) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 680, 460 });
    g.yetis.timer = 1000.0f;
    SetPlayerCount(g, 4);
    CHECK(g.playerCount == 4);
    CHECK(g.p3.body.pos.x > g.p2.body.pos.x && g.p4.body.pos.x > g.p3.body.pos.x);  // next to the last one
    CHECK(g.p3.skin != g.p1.skin && g.p3.skin != g.p2.skin && g.p4.skin != g.p3.skin);
    Run(g, 2.0f);
    for (int i = 0; i < 4; i++) CHECK(PlayerAt(g, i).contacts.ground);
    CHECK(MaxNeighbourGap(g) < cfg::CHAIN_LENGTH * 1.36f);
    CHECK(Finite(g));
}

TEST(the_first_player_drags_the_whole_chain_along) {
    Game g = FlatGame();
    Place(g, { 300, 460 }, { 260, 460 });
    g.yetis.timer = 1000.0f;
    SetPlayerCount(g, 4);
    Run(g, 0.5f);
    float p4Start = g.p4.body.pos.x;
    SetPlayerInput(g.p1, { 1.0f });
    Run(g, 3.0f);
    CHECK(g.p4.body.pos.x - p4Start > 300.0f);  // P4 at the far end came along
    CHECK(MaxNeighbourGap(g) < cfg::CHAIN_LENGTH * 1.36f);
    CHECK(Finite(g));
}

TEST(a_respawn_puts_all_four_back_side_by_side) {
    Game g;
    InitGame(g, "levels/level1.txt");
    SetPlayerCount(g, 4);
    g.p4.body.pos = { 3000, 100 };
    ResetGame(g);
    float spawnY = g.p1.body.pos.y;
    for (int i = 0; i < 4; i++) CHECK(fabsf(PlayerAt(g, i).body.pos.y - spawnY) < 1.0f);
    CHECK(g.p1.body.pos.x < g.p2.body.pos.x && g.p2.body.pos.x < g.p3.body.pos.x && g.p3.body.pos.x < g.p4.body.pos.x);
    SetPlayerCount(g, 3);  // someone leaves
    CHECK(g.playerCount == 3);
    Run(g, 1.0f);
    CHECK(Finite(g));
}

TEST(random_mashing_with_four_players_never_rockets_anyone) {
    float worst = 0.0f;
    for (int seed = 1; seed <= 8; seed++) {
        bool haulHeavy = seed % 2 == 0;
        Game g;
        InitGame(g, "levels/level1.txt");
        SetPlayerCount(g, seed % 3 == 0 ? 3 : 4);
        g.kaboomers.clear();
        g.pads.pads.clear();
        unsigned s = seed * 104729u;
        PlayerInput in[MAX_PLAYERS] = {};
        int hold = haulHeavy ? 60 : 15;
        for (int step = 0; step < 120 * 10; step++) {
            bool fresh = step % hold == 0;
            for (int i = 0; i < g.playerCount; i++) {
                if (fresh) in[i] = RandomInput(s, haulHeavy);
                PlayerInput a = in[i];
                a.depth = (float)((step / hold + i * 7 + seed) % 3 - 1);  // in and out of the screen too
                if (!fresh) a.jumpPressed = a.interactPressed = false;
                SetPlayerInput(PlayerAt(g, i), a);
            }
            StepGame(g);
            bool fellOut = false;
            for (int i = 0; i < g.playerCount; i++) fellOut |= PlayerAt(g, i).body.pos.y > g.mountain.level.height * TILE;
            if (fellOut) { ResetGame(g); g.kaboomers.clear(); g.pads.pads.clear(); continue; }
            for (int i = 0; i < g.playerCount; i++) worst = fmaxf(worst, Vector2Length(PlayerAt(g, i).body.vel));
        }
        CHECK(Finite(g));
    }
    CHECK(worst < 1700.0f);
}

TEST(gamepads_3_and_4_add_players_3_and_4) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 680, 460 });
    bool pads[MAX_PLAYERS] = { true, true, true, false };
    UpdateSeats(g, pads);
    CHECK(g.playerCount == 3);
    CHECK(g.p3.controls.gamepad == 2);
    pads[3] = true;
    UpdateSeats(g, pads);
    CHECK(g.playerCount == 4 && g.p4.controls.gamepad == 3);
    // Gamepad 3 unplugged: gamepad 4's player moves up to P3, where they were.
    float x = g.p4.body.pos.x;
    pads[2] = false;
    UpdateSeats(g, pads);
    CHECK(g.playerCount == 3);
    CHECK(g.p3.controls.gamepad == 3 && g.p3.body.pos.x == x);
    Run(g, 1.0f);
    CHECK(Finite(g));
}

// ---------------------------------------------------------------------------
// Depth: the floors go into the screen
// ---------------------------------------------------------------------------
static PlayerInput Walk(float move, float depth) {
    PlayerInput in;
    in.move = move;
    in.depth = depth;
    return in;
}

TEST(walking_into_the_screen_stops_at_the_edges_of_the_floor) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 680, 460 });
    g.yetis.timer = 1000.0f;
    CHECK(fabsf((g.p1.body.z) - (cfg::DEPTH_MID)) < 0.01f);
    SetPlayerInput(g.p1, Walk(0, 1));
    Run(g, 1.5f);
    CHECK(fabsf((g.p1.body.z) - (cfg::DEPTH - cfg::DEPTH_PAD)) < 0.5f);
    CHECK(g.p1.contacts.ground);
    SetPlayerInput(g.p1, Walk(0, -1));
    Run(g, 1.5f);
    CHECK(fabsf((g.p1.body.z) - (cfg::DEPTH_PAD)) < 0.5f);
    CHECK(Finite(g));
}

TEST(players_at_different_depths_walk_past_each_other) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 700, 460 });
    g.yetis.timer = 1000.0f;
    SetPlayerInput(g.p1, Walk(0, 1));   // P1 steps back...
    SetPlayerInput(g.p2, Walk(0, -1));  // ... P2 to the front
    Run(g, 1.0f);
    SetPlayerInput(g.p1, Walk(1, 0));
    SetPlayerInput(g.p2, Walk(0, 0));
    Run(g, 1.0f);
    CHECK(g.p1.body.pos.x > g.p2.body.pos.x + 60.0f);  // walked right past
    CHECK(g.p1.contacts.ground && g.p2.contacts.ground);
    // The chain in between goes from back to front.
    float mid = g.chain.links[g.chain.links.size() / 2].z;
    CHECK(mid < g.p1.body.z && mid > g.p2.body.z);
}

TEST(on_the_same_depth_you_still_bump_into_each_other) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 700, 460 });
    g.yetis.timer = 1000.0f;
    SetPlayerInput(g.p1, Walk(1, 0));
    Run(g, 1.0f);
    CHECK(g.p1.body.pos.x < g.p2.body.pos.x);
}

TEST(a_wolf_at_another_depth_cant_bite_but_follows_you_in) {
    Game g = WolfGame({ 600, 460 }, { 640, 460 }, 590);
    g.p1.body.z = g.p1.body.prevZ = cfg::DEPTH - cfg::DEPTH_PAD;  // both at the back
    g.p2.body.z = g.p2.body.prevZ = cfg::DEPTH - cfg::DEPTH_PAD;
    ResetChain(g.chain, g.p1.body.pos, g.p2.body.pos, g.p1.body.z, g.p2.body.z);
    g.wolves.wolves[0].z = cfg::DEPTH_PAD;                        // the wolf at the front
    g.wolves.wolves[0].state = WolfState::Chase;
    StepGame(g);
    CHECK(g.wolves.bites == 0);  // right under you, but in front of you
    for (int i = 0; i < 120 * 3 && g.wolves.bites == 0; i++) StepGame(g);
    CHECK(g.wolves.bites == 1);  // it came back for you
}

TEST(stepping_aside_dodges_a_gull_bomb) {
    Game g = FlatGame();
    Place(g, { 600, 460 }, { 640, 460 });
    FartBomb b;
    b.pos = { 600, 300 };
    b.vel = { 0, 0 };
    b.z = cfg::DEPTH_PAD;  // falling at the front, P1 at the middle... then the back
    g.gulls.bombs.push_back(b);
    g.p1.body.z = g.p1.body.prevZ = cfg::DEPTH - cfg::DEPTH_PAD;
    Run(g, 1.0f);
    CHECK(g.gulls.hits == 0);
}

// ---------------------------------------------------------------------------
// The van drop-off and the tutorial
// ---------------------------------------------------------------------------
TEST(the_van_drops_you_off_then_you_can_play) {
    Game g;
    InitGame(g, "levels/level1.txt");
    CHECK(g.van.state == VanState::Gone);  // tests and respawns: no van
    StartVan(g.van, g.mountain.level.start);
    Vector2 start = g.p1.body.pos;
    float t = 0.0f;
    while (VanHoldsPlayers(g.van) && t < 10.0f) {
        UpdateGame(g, 1.0f / 60);
        t += 1.0f / 60;
        CHECK(g.p1.body.pos.x == start.x && g.p1.body.pos.y == start.y);  // waiting in the van
    }
    CHECK(fabsf(t - (VAN_ARRIVE_TIME + VAN_DROP_TIME)) < 0.1f);
    CHECK(g.van.state == VanState::Leaving);
    CHECK(fabsf(g.van.x - g.mountain.level.start.x) < 1.0f);  // stopped right at the start
    for (int i = 0; i < 60 * 3; i++) UpdateGame(g, 1.0f / 60);
    CHECK(g.van.state == VanState::Gone);  // drove off
    CHECK(g.mountain.time > 2.0f);         // the clock started when you got out
}

TEST(tutorial_level_has_a_note_at_every_station) {
    Level level;
    CHECK(LoadLevel(level, "levels/tutorial.txt"));
    CHECK(level.hints.size() >= 8);
    CHECK(level.yetiOff);
    CHECK(level.hasGoal && level.padSpawns.size() == 3 && level.plantSpawns.size() == 1 && level.bowSpawns.size() == 1);
    for (const Level::Hint& h : level.hints) {
        CHECK(!h.text.empty());
        CHECK(h.pos.x > 0 && h.pos.x < level.width * TILE && h.pos.y > 0 && h.pos.y < level.height * TILE);
        // Each note sits over open air with ground right below it.
        int col = (int)(h.pos.x / TILE), row = (int)(h.pos.y / TILE);
        CHECK(!IsSolidTile(level, col, row) && IsSolidTile(level, col, row + 1));
    }
}
