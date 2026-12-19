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
