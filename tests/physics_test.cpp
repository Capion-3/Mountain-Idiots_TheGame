// Headless physics tests: run the real simulation without a window and check
// that the chain/player behaviour stays sane. Run with `make test`.

#include <cmath>
#include <cstdio>

#include "../src/config.h"
#include "../src/game.h"
#include "raymath.h"

static int failures = 0;

static void Check(bool ok, const char* what) {
    std::printf("  [%s] %s\n", ok ? " OK " : "FAIL", what);
    if (!ok) failures++;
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

// A ledge on the left with a bottomless drop to the right of x = 400.
static void SetupLedge(Game& g) {
    InitGame(g);
    g.level.solids = { { 0.0f, 300.0f, 400.0f, 2000.0f } };
    g.level.killY = 1e9f;
}

static void Place(Game& g, Vector2 a, Vector2 b) {
    g.kaboomers.clear();  // chain tests run without enemies
    ResetPlayer(g.p1, a);
    ResetPlayer(g.p2, b);
    ResetChain(g.chain, a, b);
}

static int Steps(float seconds) { return (int)(seconds / cfg::FIXED_DT); }

static void TestHangFromGrip() {
    std::printf("Hang: P1 grips the ledge edge, P2 drops off and hangs\n");
    Game g;
    SetupLedge(g);
    Place(g, { 380.0f, 280.0f }, { 425.0f, 280.0f });
    g.p1.input.gripHeld = true;

    float peak = 0.0f;
    for (int i = 0; i < Steps(8.0f); i++) {
        StepGame(g);
        if (i > Steps(0.5f)) peak = fmaxf(peak, Stretch(g));
    }
    float stretch = Stretch(g);
    float speed = Vector2Length(g.p2.body.vel);
    std::printf("  peak stretch %.1f%%, resting stretch %.1f%%, P2 speed after 8s %.1f px/s\n",
                (peak - 1) * 100, (stretch - 1) * 100, speed);
    Check(Finite(g), "simulation stays finite");
    Check(g.p1.gripping, "P1 is still gripping");
    Check(g.p2.body.pos.y > g.p1.body.pos.y + 150.0f, "P2 hangs below P1");
    Check(stretch > 1.03f && stretch < 1.25f, "chain is a bit elastic under one player's weight (3-25%)");
    Check(peak <= 1.0f + cfg::CHAIN_MAX_STRETCH + 0.01f, "never stretches past the hard cap");
    Check(speed < 20.0f, "bouncing settles down");
}

static void TestDropSnap() {
    std::printf("Snap: P2 free-falls the full chain length below a gripping P1\n");
    Game g;
    SetupLedge(g);
    Place(g, { 380.0f, 280.0f }, { 440.0f, 200.0f });  // P2 starts above, so it falls far
    g.p1.input.gripHeld = true;

    float peak = 0.0f;
    int bounces = 0;
    float prevVy = 0.0f;
    for (int i = 0; i < Steps(6.0f); i++) {
        StepGame(g);
        peak = fmaxf(peak, Stretch(g));
        float vy = g.p2.body.vel.y;
        if (prevVy > 30.0f && vy <= 30.0f) bounces++;
        prevVy = vy;
    }
    std::printf("  peak stretch %.1f%%, bounces %d\n", (peak - 1) * 100, bounces);
    Check(Finite(g), "simulation stays finite");
    Check(peak > 1.08f, "the chain visibly gives when caught (elastic, not rigid)");
    Check(peak <= 1.0f + cfg::CHAIN_MAX_STRETCH + 0.01f, "never stretches past the hard cap");
    Check(bounces >= 1 && bounces <= 6, "a few bounces, then it settles");
}

static void TestStandStill() {
    std::printf("Rest: both players stand on flat ground with a slack chain\n");
    Game g;
    InitGame(g);
    g.level.solids = { { -1000.0f, 500.0f, 3000.0f, 100.0f } };
    Place(g, { 300.0f, 480.0f }, { 400.0f, 480.0f });

    for (int i = 0; i < Steps(4.0f); i++) StepGame(g);
    float drift = fabsf(g.p1.body.pos.x - 300.0f) + fabsf(g.p2.body.pos.x - 400.0f);
    float maxLinkSpeed = 0.0f;
    for (const Body& l : g.chain.links) maxLinkSpeed = fmaxf(maxLinkSpeed, Vector2Length(l.vel));
    std::printf("  player drift %.2f px, fastest link %.2f px/s\n", drift, maxLinkSpeed);
    Check(Finite(g), "simulation stays finite");
    Check(drift < 1.0f, "players don't drift");
    Check(g.p1.contacts.ground && g.p2.contacts.ground, "both players grounded");
    Check(maxLinkSpeed < 5.0f, "chain comes to rest");
}

static void TestDrag() {
    std::printf("Drag: P1 walks away, P2 stands still and gets pulled along\n");
    Game g;
    InitGame(g);
    g.level.solids = { { -1000.0f, 500.0f, 5000.0f, 100.0f } };
    Place(g, { 300.0f, 480.0f }, { 200.0f, 480.0f });

    g.p1.input.move = 1.0f;
    for (int i = 0; i < Steps(3.0f); i++) StepGame(g);
    std::printf("  P1 moved %.0f px, P2 dragged %.0f px, stretch %.1f%%\n",
                g.p1.body.pos.x - 300.0f, g.p2.body.pos.x - 200.0f, (Stretch(g) - 1) * 100);
    Check(Finite(g), "simulation stays finite");
    Check(g.p2.body.pos.x > 400.0f, "P2 was dragged along");
    Check(g.p1.body.pos.x - 300.0f < 3.0f * cfg::GROUND_SPEED, "dragging someone slows P1 down");
}

static void TestSwingPump() {
    std::printf("Swing: P2 hangs from gripping P1 and pumps left/right\n");
    Game g;
    SetupLedge(g);
    Place(g, { 380.0f, 280.0f }, { 425.0f, 280.0f });
    g.p1.input.gripHeld = true;
    for (int i = 0; i < Steps(4.0f); i++) StepGame(g);  // settle first

    float hangY = g.p2.body.pos.y;
    float highest = hangY, furthest = g.p2.body.pos.x;
    for (int i = 0; i < Steps(8.0f); i++) {
        // Pump in the direction of motion (what a player naturally does).
        g.p2.input.move = g.p2.body.vel.x >= 0.0f ? 1.0f : -1.0f;
        StepGame(g);
        highest = fminf(highest, g.p2.body.pos.y);
        furthest = fmaxf(furthest, g.p2.body.pos.x);
    }
    std::printf("  rose %.0f px above the hanging point, reached x=%.0f (ledge edge at 400)\n",
                hangY - highest, furthest);
    Check(Finite(g), "simulation stays finite");
    Check(hangY - highest > 100.0f, "pumping builds up a real swing");
}

static void TestNoGripSlide() {
    std::printf("Edge: P1 stands (no grip) near the edge while P2 hangs over it\n");
    Game g;
    SetupLedge(g);
    Place(g, { 300.0f, 280.0f }, { 425.0f, 280.0f });

    float startX = g.p1.body.pos.x;
    int steps = 0;
    for (; steps < Steps(5.0f); steps++) {
        StepGame(g);
        if (g.p1.body.pos.x > 420.0f) break;
    }
    std::printf("  P1 slid %.0f px in %.2fs\n", g.p1.body.pos.x - startX, steps * cfg::FIXED_DT);
    Check(Finite(g), "simulation stays finite");
    Check(g.p1.body.pos.x > startX + 20.0f, "a hanging partner pulls you toward the edge if you don't grip");
}

static void TestJumpOffGrip() {
    std::printf("Wall jump: P1 grips a wall, then jumps off it\n");
    Game g;
    InitGame(g);
    g.level.solids = { { 500.0f, 0.0f, 200.0f, 1000.0f } };  // a wall to the right
    g.level.killY = 1e9f;
    Place(g, { 480.0f - 1.0f, 300.0f }, { 380.0f, 300.0f });
    g.p1.input.gripHeld = true;
    for (int i = 0; i < 30; i++) StepGame(g);
    Check(g.p1.gripping, "P1 grips the wall");

    SetPlayerInput(g.p1, { 0.0f, true, true });  // jump while still holding grip
    StepGame(g);
    Check(!g.p1.gripping, "jumping releases the grip");
    Check(g.p1.body.vel.y < -300.0f && g.p1.body.vel.x < -100.0f, "kicks up and away from the wall");
}

static void TestKaboomer() {
    std::printf("Kaboomer: walks to the players, blinks, explodes and launches them\n");
    Game g;
    InitGame(g);
    g.level.solids = { { -1000.0f, 500.0f, 5000.0f, 100.0f } };
    g.level.killY = 1e9f;
    g.level.kaboomerSpawns = { { 100.0f, 500.0f - cfg::KABOOMER_SIZE * 0.5f } };
    g.level.spawn1 = { 400.0f, 480.0f };
    g.level.spawn2 = { 520.0f, 480.0f };
    ResetGame(g);
    g.p1.input.gripHeld = true;  // P1 holds on to the ground: the blast should knock it loose

    bool fused = false, exploded = false;
    float highestP1 = g.p1.body.pos.y;
    float p1XAtBlast = 0.0f, maxP1X = 0.0f;
    for (int i = 0; i < Steps(8.0f); i++) {
        StepGame(g);
        const Kaboomer& k = g.kaboomers[0];
        if (k.state == KaboomerState::Fuse) fused = true;
        if (k.state == KaboomerState::Exploded && !exploded) {
            exploded = true;
            p1XAtBlast = g.p1.body.pos.x;
        }
        if (exploded) {
            highestP1 = fminf(highestP1, g.p1.body.pos.y);
            maxP1X = fmaxf(maxP1X, g.p1.body.pos.x);
        }
    }
    std::printf("  P1 launched %.0f px up and %.0f px sideways\n", 480.0f - highestP1, maxP1X - p1XAtBlast);
    Check(Finite(g), "simulation stays finite");
    Check(fused, "it walked close enough to light the fuse");
    Check(exploded, "it exploded");
    Check(480.0f - highestP1 > 60.0f, "the blast throws the player into the air");
    Check(maxP1X - p1XAtBlast > 30.0f, "and away from the bomb");
}

int main() {
    TestKaboomer();
    TestHangFromGrip();
    TestDropSnap();
    TestStandStill();
    TestDrag();
    TestSwingPump();
    TestNoGripSlide();
    TestJumpOffGrip();
    std::printf("\n%s (%d failure%s)\n", failures ? "FAILED" : "ALL PASSED", failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
