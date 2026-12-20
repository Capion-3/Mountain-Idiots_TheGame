#include "check.h"
#include "../src/mountain.h"

#include <cmath>
#include <string>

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

// 8 x 40 tiles (1600 px tall): start near the bottom, lots of room to fall inside the level.
static Mountain MakeTall() {
    std::string text;
    for (int i = 0; i < 37; i++) text += "........\n";
    text += "...S....\n########\n########\n";
    Level l;
    ParseLevel(l, text);
    Mountain m;
    InitMountainFromLevel(m, l, 320, 160);
    return m;
}

TEST(long_fall_inside_level_does_not_respawn) {
    // Falling from the top of the level all the way down just lands you lower.
    Mountain m = MakeTall();
    StepMountain(m, At(140, 20), At(180, 20), 0.01f, false, false);
    CHECK(!StepMountain(m, At(140, 20), At(180, 1500, false), 0.01f, false, false));
}

TEST(falling_out_of_the_level_respawns) {
    Mountain m = MakeTall();
    const float bottom = 40 * TILE;
    CHECK(!StepMountain(m, At(140, 1480), At(180, bottom + FALL_OUT_DEPTH - 1, false), 0.01f, false, false));
    CHECK(StepMountain(m, At(140, 1480), At(180, bottom + FALL_OUT_DEPTH + 1, false), 0.01f, false, false));
}

TEST(hanging_below_the_bottom_edge_is_not_out) {
    // Hanging on the chain (240 px) under a partner on the lowest ledge is not falling out.
    Mountain m = MakeTall();
    const float bottom = 40 * TILE;
    CHECK(!StepMountain(m, At(140, bottom - 20), At(180, bottom - 20 + 240, false), 0.01f, false, false));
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

// 10 x 6: spikes at (5,4), crumbling rock at (2..3,5), gem at (7,4).
static const char* HAZARDS = "..........\n..........\n..........\n..........\n.S...^.*..\n##%%######\n";
static Mountain MakeHaz() {
    Level l;
    ParseLevel(l, HAZARDS);
    Mountain m;
    InitMountainFromLevel(m, l, 320, 160);
    return m;
}

TEST(touching_spikes_sends_back) {
    Mountain m = MakeHaz();
    CHECK(!StepMountain(m, At(60, 180), At(100, 180), 0.01f, false, false));
    CHECK(StepMountain(m, At(60, 180), At(220, 180), 0.01f, false, false));  // p2 in the spike tile
}

TEST(crumbling_rock_breaks_after_standing_on_it) {
    Mountain m = MakeHaz();
    CHECK(IsSolidTile(m.level, 2, 5));
    StepMountain(m, At(100, 180), At(300, 180), 0.5f, false, false);   // p1 stands on (2,5)
    CHECK(IsSolidTile(m.level, 2, 5));                                 // shaking, still there
    StepMountain(m, At(100, 180), At(300, 180), 0.3f, false, false);
    CHECK(!IsSolidTile(m.level, 2, 5));                                // gone
    CHECK(IsSolidTile(m.level, 3, 5));                                 // its neighbour wasn't stood on... yet
}

TEST(crumbled_rock_comes_back_when_nobody_is_in_it) {
    Mountain m = MakeHaz();
    StepMountain(m, At(100, 180), At(300, 180), 0.8f, false, false);
    CHECK(!IsSolidTile(m.level, 2, 5));
    StepMountain(m, At(100, 220), At(300, 180), 5.0f, false, false);   // p1 is inside the hole
    CHECK(!IsSolidTile(m.level, 2, 5));
    StepMountain(m, At(300, 180), At(340, 180), 0.1f, false, false);   // hole is empty again
    CHECK(IsSolidTile(m.level, 2, 5));
}

TEST(gems_are_collected_once) {
    Mountain m = MakeHaz();
    CHECK(m.gemsTotal == 1);
    StepMountain(m, At(300, 180), At(340, 180), 0.01f, false, false);  // p1 at the gem
    CHECK(m.gemsCollected == 1);
    StepMountain(m, At(300, 180), At(300, 180), 0.01f, false, false);
    CHECK(m.gemsCollected == 1);
}

TEST(checkpoint_respawn_keeps_gems_and_restores_crumbled_rock) {
    Mountain m = MakeHaz();
    StepMountain(m, At(300, 180), At(340, 180), 0.01f, false, false);  // gem
    StepMountain(m, At(100, 180), At(340, 180), 0.8f, false, false);   // crumble (2,5)
    CHECK(StepMountain(m, At(60, 180), At(340, 180), 0.01f, true, false));  // R
    CHECK(m.gemsCollected == 1);
    CHECK(IsSolidTile(m.level, 2, 5));
}

TEST(restore_crumbles_brings_back_rock) {
    Mountain m = MakeHaz();
    StepMountain(m, At(100, 180), At(300, 180), 0.8f, false, false);
    CHECK(!IsSolidTile(m.level, 2, 5));
    RestoreCrumbles(m);
    CHECK(IsSolidTile(m.level, 2, 5));
}

TEST(hazards_only_hurt_where_they_are_drawn) {
    // Icicles hang in the top half of their tile, spikes stand in the bottom half.
    Level l;
    ParseLevel(l, "....\n.v..\n....\nS.^.\n####");
    Mountain m;
    InitMountainFromLevel(m, l, 320, 160);
    CHECK(!StepMountain(m, At(60, 84), At(20, 140), 0.01f, false, false));   // head in the empty lower half of the icicle tile
    CHECK(StepMountain(m, At(60, 70), At(20, 140), 0.01f, false, false));    // jumped up into the icicles
    CHECK(!StepMountain(m, At(100, 110), At(20, 140), 0.01f, false, false)); // feet in the empty top of the spike tile
    CHECK(StepMountain(m, At(100, 140), At(20, 140), 0.01f, false, false));  // standing in them
}

TEST(respawns_are_counted_for_the_safety_bonus) {
    Mountain m = MakeHaz();
    CHECK(m.respawns == 0);
    StepMountain(m, At(60, 180), At(220, 180), 0.01f, false, false);   // spikes
    CHECK(m.respawns == 1);
    StepMountain(m, At(60, 180), At(100, 180), 0.01f, true, false);    // R
    CHECK(m.respawns == 2);
    StepMountain(m, At(60, 180), At(100, 180), 0.01f, false, false);   // nothing
    CHECK(m.respawns == 2);
}

TEST(time_is_shown_as_minutes_and_seconds) {
    CHECK(std::string(FormatTime(64.9f)) == "01:04");
    CHECK(std::string(FormatTime(5.0f)) == "00:05");
    CHECK(std::string(FormatTime(600.0f)) == "10:00");
}

TEST(camera_for_drawing_snaps_to_whole_pixels) {
    Mountain m = Make();
    m.cam.target = { 100.37f, 50.62f };
    Camera2D c = PixelCamera(m);
    CHECK(c.target.x == floorf(c.target.x));
    CHECK(c.target.y == floorf(c.target.y));
}
