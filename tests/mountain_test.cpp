#include "check.h"
#include "../src/mountain.h"

#include <cstdio>

// 8x6 tiles: G at (4,0), C at (1,2), S at (3,4), floor on row 5.
static const char* SMALL = "....G...\n........\n.C......\n........\n...S....\n########\n";

static Mountain Make(int screenW = 320, int screenH = 160) {
    Level l;
    ParseLevel(l, SMALL);
    Mountain m;
    InitMountainFromLevel(m, l, screenW, screenH);
    return m;
}
static PlayerView At(float x, float y, bool grounded = true) { return { { x, y }, grounded }; }

TEST(checkpoint_activates) {
    Mountain m = Make();
    CHECK(m.activeCheckpoint == -1);
    StepMountain(m, At(60, 100), At(140, 180), 0.01f, false, false);  // p1 on the C tile
    CHECK(m.activeCheckpoint == 0);
    CHECK_NEAR(RespawnPoint(m).x, 60);
    CHECK_NEAR(RespawnPoint(m).y, 100);
}

TEST(respawn_defaults_to_start) {
    Mountain m = Make();
    CHECK_NEAR(RespawnPoint(m).x, 140);
    CHECK_NEAR(RespawnPoint(m).y, 180);
}

TEST(reset_keeps_time) {
    Mountain m = Make();
    m.time = 5;
    CHECK(StepMountain(m, At(140, 180), At(180, 180), 0.01f, true, false));
    CHECK(m.time >= 5);
}

TEST(big_fall_respawns) {
    Mountain m = Make();
    StepMountain(m, At(140, 1000), At(180, 1000), 0.01f, false, false);
    CHECK(!StepMountain(m, At(140, 1000), At(180, 1000 + 319, false), 0.01f, false, false));
    CHECK(StepMountain(m, At(140, 1000), At(180, 1000 + 321, false), 0.01f, false, false));
}

TEST(hanging_is_not_big_fall) {
    Mountain m = Make();
    StepMountain(m, At(140, 1000), At(180, 1000), 0.01f, false, false);
    CHECK(!StepMountain(m, At(140, 1000), At(180, 1000 + 220, false), 0.01f, false, false));
}

TEST(big_fall_resets_fall_tracking) {
    Mountain m = Make();
    StepMountain(m, At(140, 1000), At(180, 1000), 0.01f, false, false);
    CHECK(StepMountain(m, At(140, 1000), At(180, 1400, false), 0.01f, false, false));
    // After the respawn the players are at the start; a short airborne moment there is no fall.
    CHECK(!StepMountain(m, At(140, 180, false), At(180, 180, false), 0.01f, false, false));
}

TEST(win_needs_both) {
    Mountain m = Make();
    StepMountain(m, At(180, 20), At(140, 180), 0.01f, false, false);
    CHECK(!m.won);
    StepMountain(m, At(180, 20), At(150, 20), 0.01f, false, false);
    CHECK(m.won);
    float t = m.time;
    StepMountain(m, At(180, 20), At(150, 20), 1.0f, false, false);
    CHECK_NEAR(m.time, t);
}

TEST(reset_after_win_starts_over) {
    Mountain m = Make();
    m.activeCheckpoint = 0;
    m.time = 12;
    m.won = true;
    CHECK(StepMountain(m, At(180, 20), At(150, 20), 0.01f, true, false));
    CHECK(!m.won);
    CHECK_NEAR(m.time, 0);
    CHECK(m.activeCheckpoint == -1);
}

TEST(reload_resets_checkpoint) {
    const char* path = "/tmp/mountainidiots_test_level.txt";
    FILE* f = std::fopen(path, "w");
    std::fputs("..\nS.\n##\n", f);
    std::fclose(f);
    Mountain m = Make();
    m.path = path;
    m.activeCheckpoint = 0;
    m.time = 3;
    CHECK(StepMountain(m, At(140, 180), At(180, 180), 0.01f, false, true));
    CHECK(m.activeCheckpoint == -1);
    CHECK_NEAR(m.time, 0);
    CHECK(m.level.width == 2);
    std::remove(path);
}

TEST(camera_clamped) {
    Mountain m = Make(320, 160);
    for (int i = 0; i < 500; i++) StepMountain(m, At(140, 200), At(180, 200), 0.05f, false, false);
    CHECK(m.cam.target.y - m.cam.offset.y >= -0.01f);
    CHECK(m.cam.target.y + (160 - m.cam.offset.y) <= 240.01f);
    for (int i = 0; i < 500; i++) StepMountain(m, At(140, 20), At(180, 20), 0.05f, false, false);
    CHECK(m.cam.target.y - m.cam.offset.y >= -0.01f);
}

TEST(camera_follows_up) {
    Level l;
    std::string tall;
    for (int i = 0; i < 40; i++) tall += "........\n";
    tall += "...S....\n########\n";
    ParseLevel(l, tall);
    Mountain m;
    InitMountainFromLevel(m, l, 320, 160);
    float startY = m.cam.target.y;
    for (int i = 0; i < 200; i++) StepMountain(m, At(140, 400), At(180, 400), 0.05f, false, false);
    CHECK(m.cam.target.y < startY);
    CHECK(m.cam.target.y > 390 && m.cam.target.y < 410);
}

TEST(caught_by_lower_partner_is_not_big_fall) {
    // p1 last stood one ledge (120 px) above p2, slips and hangs 220 px below p2.
    Mountain m = Make();
    StepMountain(m, At(140, 880), At(180, 1000), 0.01f, false, false);
    CHECK(!StepMountain(m, At(140, 1220, false), At(180, 1000), 0.01f, false, false));
}

TEST(camera_follows_right) {
    Level l;
    std::string wide;
    for (int i = 0; i < 6; i++) wide += std::string(40, '.') + "\n";
    wide += "S" + std::string(39, '.') + "\n" + std::string(40, '#') + "\n";
    ParseLevel(l, wide);  // 40 tiles = 1600 px wide, screen is 320
    Mountain m;
    InitMountainFromLevel(m, l, 320, 160);
    float startX = m.cam.target.x;
    for (int i = 0; i < 200; i++) StepMountain(m, At(800, 260), At(840, 260), 0.05f, false, false);
    CHECK(m.cam.target.x > startX + 500);
    CHECK(m.cam.target.x > 810 && m.cam.target.x < 830);
}
