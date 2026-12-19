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

TEST(player_frame_in_the_air) {
    CHECK(PlayerFrameFor(false, 0.0f, -300.0f, 0.0) == PlayerFrame::Jump);  // going up
    CHECK(PlayerFrameFor(false, 0.0f, 300.0f, 0.0) == PlayerFrame::Fall);   // coming down
}

TEST(player_frame_standing_blinks_now_and_then) {
    int blinks = 0, idles = 0;
    for (double t = 0; t < 10.0; t += 0.01) {
        PlayerFrame f = PlayerFrameFor(true, 0.0f, 0.0f, t);
        CHECK(f == PlayerFrame::Idle || f == PlayerFrame::Blink);
        (f == PlayerFrame::Blink ? blinks : idles)++;
    }
    CHECK(blinks > 0);
    CHECK(blinks * 10 < idles);  // eyes open most of the time
}

TEST(player_frame_walk_cycle_uses_both_steps) {
    bool a = false, b = false, idle = false;
    for (double t = 0; t < 1.0; t += 0.02) {
        PlayerFrame f = PlayerFrameFor(true, 200.0f, 0.0f, t);
        a |= f == PlayerFrame::StepA;
        b |= f == PlayerFrame::StepB;
        idle |= f == PlayerFrame::Idle;
    }
    CHECK(a && b && idle);
}

TEST(player_frame_blink_differs_per_player) {
    // Two players standing still shouldn't blink in sync.
    int same = 0, n = 0;
    for (double t = 0; t < 10.0; t += 0.01, n++)
        same += (PlayerFrameFor(true, 0, 0, t, 0.0) == PlayerFrameFor(true, 0, 0, t, 1.7));
    CHECK(same < n);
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

TEST(tile_art_for_ice_and_crumbling_rock) {
    Level l = Make("S...\n~~%#\n~~%#");
    CHECK(TileArtAt(l, 0, 1) == TileArt::IceTop);   // ice with air above: frosty top
    CHECK(TileArtAt(l, 0, 2) == TileArt::Ice);
    CHECK(TileArtAt(l, 2, 1) == TileArt::Crumble);
    CHECK(TileArtAt(l, 2, 2) == TileArt::Crumble);
    CHECK(TileArtAt(l, 3, 2) != TileArt::Crumble);
}

TEST(theme_sky_colours_differ) {
    CHECK(ColorToInt(ThemeSkyTop("night")) != ColorToInt(ThemeSkyTop("day")));
    CHECK(ColorToInt(ThemeSkyTop("dusk")) != ColorToInt(ThemeSkyTop("day")));
    CHECK(ColorToInt(ThemeSkyTop("whatever")) == ColorToInt(ThemeSkyTop("day")));
}
