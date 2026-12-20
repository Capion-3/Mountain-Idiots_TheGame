// The cave (Josefine): job 5 is dark; you only see near the players and glowing crystals.
#include "check.h"
#include "../src/mountain.h"
#include "../src/story.h"

#include <fstream>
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

// Job 6 (Josefine): the wolf valley. Wolves can't climb, so walls and ledges are safe.
TEST(job_six_is_the_wolf_valley) {
    Level l;
    CHECK(LoadLevel(l, "levels/level6.txt"));
    CHECK(CargoKind(l.cargo) == Cargo::Camera);
    CHECK(l.yetiOff);
    std::ifstream f("levels/level6.txt");
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    int wolves = 0, tracks = 0;
    for (char c : text) wolves += c == 'w';
    for (const Decoration& d : l.decorations) tracks += d.kind == 'f';
    CHECK(wolves >= 5);                 // a few packs
    CHECK(tracks >= 4);                 // the yeti tracks you came to photograph
    CHECK(l.checkpoints.size() >= 3);
    CHECK(l.gems.size() == 3);
    Level five;
    CHECK(LoadLevel(five, "levels/level5.txt"));
    CHECK(l.starsNeeded > five.starsNeeded && l.pay > five.pay);
}

TEST(yeti_tracks_are_decorations) {
    Level l;
    CHECK(ParseLevel(l, "f.\nS.\n##"));
    CHECK(l.decorations.size() == 1);
}

TEST(every_player_has_light_in_the_cave) {
    Mountain m;
    CHECK(ParseLevel(m.level, "@theme cave\n........\nS.......\n########"));
    std::vector<LightSpot> lights = CaveLights(m, std::vector<Vector2>{ { 10, 10 }, { 20, 10 }, { 30, 10 }, { 40, 10 } });
    CHECK(lights.size() == 4);  // players 3 and 4 aren't left in the dark
}
