#include "check.h"
#include "../src/level.h"

static Level Make(const char* text) { Level l; ParseLevel(l, text); return l; }
static const Vector2 BOX = { 40, 40 };

TEST(lands_on_floor) {
    Level l = Make("....\n....\nS...\n####");
    Vector2 pos = { 60, 125 }, vel = { 0, 300 };
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK_NEAR(pos.y, 100);
    CHECK_NEAR(vel.y, 0);
    CHECK(c.grounded);
}

TEST(stops_at_wall) {
    Level l = Make("..#\nS.#\n###");
    Vector2 pos = { 65, 60 }, vel = { 200, 0 };
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK_NEAR(pos.x, 60);
    CHECK_NEAR(vel.x, 0);
    CHECK(c.wallRight);
    CHECK(!c.wallLeft);
}

TEST(touching_wall_without_pushing) {
    Level l = Make("..#\nS.#\n###");
    Vector2 pos = { 59.5f, 60 }, vel = { 0, 0 };
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK(c.wallRight);
    CHECK_NEAR(pos.x, 59.5f);
}

TEST(hits_ceiling) {
    Level l = Make("###\nS..\n###");
    Vector2 pos = { 60, 55 }, vel = { 0, -300 };  // 5 px up into the ceiling
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK_NEAR(pos.y, 60);
    CHECK_NEAR(vel.y, 0);
    CHECK(c.ceiling);
}

TEST(corner_not_tunneling) {
    Level l = Make("....\nS...\n.###");
    Vector2 pos = { 82, 85 }, vel = { 300, 300 };
    Contact c = CollideBox(l, pos, vel, BOX);
    const float e = 0.01f;
    CHECK(!IsSolidAt(l, { pos.x - 20 + e, pos.y - 20 + e }));
    CHECK(!IsSolidAt(l, { pos.x + 20 - e, pos.y - 20 + e }));
    CHECK(!IsSolidAt(l, { pos.x - 20 + e, pos.y + 20 - e }));
    CHECK(!IsSolidAt(l, { pos.x + 20 - e, pos.y + 20 - e }));
    CHECK(c.grounded);
}

TEST(can_leave_the_level_sideways) {
    // Walking off the left edge is not stopped by an invisible wall.
    Level l = Make("S.\n##");
    Vector2 pos = { 10, 20 }, vel = { -100, 0 };
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK_NEAR(pos.x, 10);
    CHECK_NEAR(vel.x, -100);
    CHECK(!c.wallLeft);
}

TEST(nothing_below_the_level) {
    Level l = Make("S.");
    Vector2 pos = { 20, 60 }, vel = { 0, 300 };  // fully below the bottom row
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK_NEAR(pos.y, 60);
    CHECK(!c.grounded);
}

TEST(standing_still_on_floor_is_grounded) {
    Level l = Make("....\nS...\n####");
    Vector2 pos = { 60, 60 }, vel = { 0, 0 };
    Contact c = CollideBox(l, pos, vel, BOX);
    CHECK(c.grounded);
    CHECK_NEAR(pos.y, 60);
}
