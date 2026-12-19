#include "check.h"
#include "../src/sprites.h"

#include <cmath>
#include <string>

static Level Make(const char* text) { Level l; ParseLevel(l, text); return l; }

TEST(tile_art_snow_on_top) {
    // ....
    // S###   <- row 1: top row of rock gets snow, corners where air is beside it
    // ####
    Level l = Make("....\nS###\n####");
    CHECK(TileArtAt(l, 1, 1) == TileArt::SnowCornerLeft);
    CHECK(TileArtAt(l, 2, 1) == TileArt::SnowTop);
    CHECK(TileArtAt(l, 3, 1) == TileArt::SnowCornerRight);  // air outside the level on the right
}

TEST(tile_art_sides_and_inside) {
    Level l = Make("S...\n.##.\n.##.\n####");
    CHECK(TileArtAt(l, 1, 2) == TileArt::RockLeft);
    CHECK(TileArtAt(l, 2, 2) == TileArt::RockRight);
    TileArt inside = TileArtAt(l, 1, 3);
    CHECK(inside == TileArt::Rock || inside == TileArt::RockStone || inside == TileArt::RockCrack);
}

TEST(tile_art_air_is_none) {
    Level l = Make("S.\n##");
    CHECK(TileArtAt(l, 1, 0) == TileArt::None);
}

TEST(tile_art_inside_varies_but_is_stable) {
    std::string text = "S" + std::string(29, '.') + "\n";
    for (int i = 0; i < 4; i++) text += std::string(30, '#') + "\n";
    Level l = Make(text.c_str());
    int plain = 0, other = 0;
    for (int c = 1; c < 29; c++) {
        TileArt a = TileArtAt(l, c, 3);
        CHECK(a == TileArtAt(l, c, 3));  // same tile every frame
        (a == TileArt::Rock ? plain : other)++;
    }
    CHECK(plain > other);  // mostly plain rock
    CHECK(other > 0);      // but some stones and cracks
}

TEST(player_frame_choice) {
    CHECK(PlayerFrameFor(false, 0.0f, 0.0) == PlayerFrame::Jump);     // in the air
    CHECK(PlayerFrameFor(true, 0.0f, 0.0) == PlayerFrame::Idle);      // standing still
    // walking alternates between idle and step
    bool sawStep = false, sawIdle = false;
    for (double t = 0; t < 1.0; t += 0.05) {
        PlayerFrame f = PlayerFrameFor(true, 200.0f, t);
        sawStep |= f == PlayerFrame::Step;
        sawIdle |= f == PlayerFrame::Idle;
    }
    CHECK(sawStep && sawIdle);
}

TEST(tile_art_stones_do_not_clump) {
    // No two special tiles (stone/crack) right next to each other in a big block of rock.
    std::string text = "S" + std::string(39, '.') + "\n";
    for (int i = 0; i < 30; i++) text += std::string(40, '#') + "\n";
    Level l = Make(text.c_str());
    int clumps = 0;
    for (int r = 2; r < 29; r++)
        for (int c = 1; c < 38; c++)
            if (TileArtAt(l, c, r) != TileArt::Rock && TileArtAt(l, c + 1, r) != TileArt::Rock) clumps++;
    CHECK(clumps <= 3);
}

TEST(skins_have_personal_names) {
    CHECK(std::string(SkinName(SKIN_RUDY)) == "Rudy");
    CHECK(std::string(SkinName(SKIN_BO)) == "Bo");
    CHECK(std::string(SkinName(SKIN_BJORN)) == "Big Bjorn");
    CHECK(std::string(SkinName(SKIN_ZIPPY)) == "Zippy");
    CHECK(std::string(SkinName(SKIN_ACE)) == "Ace");
    CHECK(std::string(SkinName(SKIN_GRUMBO)) == "Grumbo");
}

TEST(kaboomer_face_follows_mood) {
    CHECK(KaboomerFaceFor(0.0f, false) == KaboomerFace::Calm);
    CHECK(KaboomerFaceFor(0.2f, false) == KaboomerFace::Calm);
    CHECK(KaboomerFaceFor(0.6f, false) == KaboomerFace::Angry);
    CHECK(KaboomerFaceFor(1.0f, true) == KaboomerFace::AngryFlash);   // fuse blinking
    CHECK(KaboomerFaceFor(0.0f, true) == KaboomerFace::CalmFlash);
}

TEST(kaboomer_pupil_looks_at_target_in_whole_pixels) {
    Vector2 o = KaboomerPupilOffset({ 0, 0 }, { 100, 0 }, 1.0f);   // target far to the right
    CHECK(o.x > 0 && o.y == 0);
    CHECK(fmodf(o.x, ART_SCALE) == 0.0f);                          // snapped to art pixels
    Vector2 calm = KaboomerPupilOffset({ 0, 0 }, { 0, -100 }, 0.0f);  // calm: the lid covers the top
    CHECK(calm.y >= 0);
}
