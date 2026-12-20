#include "check.h"
#include "../src/player.h"

// Speed left after sliding to a stop for a moment with no input on this floor.
static float SlideSpeed(const char* floor) {
    Level l;
    std::string text = std::string("S.......\n") + floor + "\n";
    ParseLevel(l, text);
    Player p;
    ResetPlayer(p, { 100, 20 });
    p.contacts.ground = true;
    p.body.vel = { 300, 0 };
    for (int i = 0; i < 12; i++) PlayerPreStep(p, l, false, 1.0f / 120.0f);  // 0.1 s
    return p.body.vel.x;
}

TEST(ice_is_slippery) {
    float rock = SlideSpeed("########");
    float ice = SlideSpeed("~~~~~~~~");
    CHECK(rock < 250.0f);
    CHECK(ice > 280.0f);   // barely slows down on ice
}

static bool CanGripWall(char wall) {
    Level l;
    std::string text = std::string("S.") + wall + "\n.." + wall + "\n..." ;
    ParseLevel(l, text);
    Player p;
    ResetPlayer(p, { 60, 60 });  // in the air, right next to the wall at column 2
    p.input.gripHeld = true;
    PlayerPreStep(p, l, false, 1.0f / 120.0f);
    return p.gripping;
}

TEST(rock_can_be_gripped_ice_cannot) {
    CHECK(CanGripWall('#'));
    CHECK(!CanGripWall('~'));
}

TEST(spiked_boots_grip_on_ice) {
    Level l;
    ParseLevel(l, "S.......\n~~~~~~~~\n");
    Player p;
    ResetPlayer(p, { 100, 20 });
    p.gear.iceGrip = 1.0f;  // fully upgraded: like normal ground
    p.contacts.ground = true;
    p.body.vel = { 300, 0 };
    for (int i = 0; i < 12; i++) PlayerPreStep(p, l, false, 1.0f / 120.0f);
    CHECK(p.body.vel.x < 250.0f);
}

TEST(spring_boots_jump_higher) {
    Level l;
    ParseLevel(l, "S.......\n########\n");
    float speeds[2];
    for (int k = 0; k < 2; k++) {
        Player p;
        ResetPlayer(p, { 100, 20 });
        p.gear.jump = k == 0 ? 1.0f : 1.1f;
        p.contacts.ground = true;
        p.jumpBuffer = 0.1f;
        PlayerPreStep(p, l, false, 1.0f / 120.0f);
        speeds[k] = -p.body.vel.y;
    }
    CHECK(speeds[1] > speeds[0] * 1.05f);
}

TEST(cabbage_backpack_gives_farts_on_reset) {
    Player p;
    p.gear.startFarts = 2;
    ResetPlayer(p, { 100, 20 });
    CHECK(p.farts == 2);
}
