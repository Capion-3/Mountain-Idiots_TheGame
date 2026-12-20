// The cave (Josefine): job 5 is dark; you only see near the players and glowing crystals.
#include "check.h"
#include "../src/mountain.h"
#include "../src/story.h"

#include <string>

TEST(cave_theme_is_dark) {
    CHECK(IsDarkTheme("cave"));
    CHECK(!IsDarkTheme("day"));
    CHECK(!IsDarkTheme("night"));  // night has stars and moonlight: not pitch dark
}

TEST(crystals_and_stalactites_are_decorations) {
    Level l;
    CHECK(ParseLevel(l, "c.i\nS..\n###"));
    CHECK(l.decorations.size() == 2);
    CHECK(!IsSolidTile(l, 0, 0));  // just pictures, not rock
}

TEST(cave_lights_come_from_players_and_crystals) {
    Mountain m;
    CHECK(ParseLevel(m.level, "@theme cave\n@cargo lamp\nc.......\n........\nS.......\n########"));
    std::vector<LightSpot> lights = CaveLights(m, { 100, 100 }, { 300, 100 });
    CHECK(lights.size() == 3);                     // two players + one crystal
    CHECK(lights[0].radius == lights[1].radius);   // both players see equally far (Josefine)
    CHECK(lights[0].radius <= 150.0f);             // a small circle: the cave should feel dark
    CHECK(lights[2].radius < lights[1].radius);    // a crystal lights a little
}

TEST(lamp_cargo_and_its_client) {
    CHECK(CargoKind("lamp") == Cargo::Lamp);
}

TEST(job_five_is_the_cave) {
    Level l;
    CHECK(LoadLevel(l, "levels/level5.txt"));
    CHECK(l.theme == "cave");
    CHECK(CargoKind(l.cargo) == Cargo::Lamp);
    CHECK(l.yetiOff);
    int crystals = 0;
    for (const Decoration& d : l.decorations) crystals += d.kind == 'c';
    CHECK(crystals >= 5);                          // light along the way
    CHECK(!l.gems.empty());
    Level four;
    CHECK(LoadLevel(four, "levels/level4.txt"));
    CHECK(l.starsNeeded > four.starsNeeded && l.pay > four.pay);
}
