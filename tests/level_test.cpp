#include "check.h"
#include "../src/level.h"

TEST(parse_basic) {
    Level l;
    CHECK(ParseLevel(l, "..G\n#.#\n#S#\n###"));
    CHECK(l.width == 3);
    CHECK(l.height == 4);
    CHECK(IsSolidTile(l, 0, 1));
    CHECK(!IsSolidTile(l, 1, 1));
    CHECK_NEAR(l.start.x, 1 * 40 + 20);
    CHECK_NEAR(l.start.y, 2 * 40 + 20);
    CHECK(l.hasGoal);
    CHECK_NEAR(l.goal.x, 80);
    CHECK_NEAR(l.goal.y, 0);
}

TEST(parse_ragged_and_comments) {
    Level l;
    CHECK(ParseLevel(l, "; kommentar\n#\n###S"));
    CHECK(l.width == 4);
    CHECK(l.height == 2);
    CHECK(!IsSolidTile(l, 3, 0));
    CHECK(!IsSolidTile(l, 3, 1));
}

TEST(parse_unknown_is_air) {
    Level l;
    CHECK(ParseLevel(l, "x#\nS#"));
    CHECK(!IsSolidTile(l, 0, 0));
}

TEST(parse_needs_one_start) {
    Level l;
    CHECK(!ParseLevel(l, "###"));
    CHECK(!ParseLevel(l, "S.S"));
}

TEST(outside_is_air) {
    // No invisible walls: beside, below and above the level there is only air.
    Level l;
    CHECK(ParseLevel(l, "..\nS."));
    CHECK(!IsSolidTile(l, -1, 0));
    CHECK(!IsSolidTile(l, 2, 0));
    CHECK(!IsSolidTile(l, 0, 2));
    CHECK(!IsSolidTile(l, 0, -1));
}

TEST(solid_at_pixels) {
    Level l;
    CHECK(ParseLevel(l, ".#\nS."));
    CHECK(IsSolidAt(l, { 60, 10 }));
    CHECK(!IsSolidAt(l, { 10, 10 }));
}

TEST(load_missing_file_uses_fallback) {
    Level l;
    CHECK(!LoadLevel(l, "findes/ikke.txt"));
    CHECK(l.width > 0);
    CHECK(!IsSolidAt(l, l.start));
}

TEST(checkpoints_in_order) {
    Level l;
    CHECK(ParseLevel(l, "C.\n.C\nS."));
    CHECK(l.checkpoints.size() == 2);
}

TEST(crlf_line_endings) {
    Level l;
    CHECK(ParseLevel(l, "#.\r\nS.\r\n"));
    CHECK(l.width == 2);
    CHECK(l.height == 2);
}

TEST(real_level_parses) {
    Level l;
    CHECK(LoadLevel(l, "levels/level1.txt"));
    CHECK(l.width >= 4 * 32);                   // several screens wide: the climb goes right
    CHECK(l.checkpoints.size() == 2);
    CHECK(l.hasGoal);
    CHECK(l.goal.x > l.start.x + 100 * TILE);    // goal far to the right of the start...
    CHECK(l.goal.y < l.start.y - 25 * TILE);     // ...and far above it
}

TEST(trailing_whitespace_does_not_widen_level) {
    Level l;
    CHECK(ParseLevel(l, "##  \nS# \t\n"));
    CHECK(l.width == 2);
}

#include <unistd.h>

TEST(finds_level_when_started_from_another_folder) {
    // Double-clicking the game in Finder starts it in the home folder, not the repo.
    char cwd[4096];
    CHECK(getcwd(cwd, sizeof(cwd)) != nullptr);
    CHECK(chdir("/tmp") == 0);
    Level l;
    bool ok = LoadLevel(l, "levels/level1.txt");
    CHECK(chdir(cwd) == 0);
    CHECK(ok);
    CHECK(l.width >= 4 * 32);
}

TEST(parse_decorations) {
    // Decorations stand on the ground, are drawn behind the players and are not solid.
    Level l;
    CHECK(ParseLevel(l, "Tbo>mg\nS.....\n######"));
    CHECK(l.decorations.size() == 6);
    if (l.decorations.size() == 6) {
        CHECK(l.decorations[0].kind == 'T');
        CHECK(l.decorations[5].kind == 'g');
        CHECK_NEAR(l.decorations[1].pos.x, 1 * 40 + 20);
        CHECK_NEAR(l.decorations[1].pos.y, 20);
    }
    for (int c = 0; c < 6; c++) CHECK(!IsSolidTile(l, c, 0));
}

TEST(parse_hazards_ice_crumble_gems_theme) {
    Level l;
    CHECK(ParseLevel(l, "@theme night\n.v..*.\nS^.%~.\n######"));
    CHECK(l.theme == "night");
    CHECK(l.height == 3);                 // the @ line is not part of the map
    CHECK(!IsSolidTile(l, 1, 1));         // spikes are not solid
    CHECK(!IsSolidTile(l, 1, 0));         // icicles neither
    CHECK(IsHazardTile(l, 1, 1));
    CHECK(IsHazardTile(l, 1, 0));
    CHECK(!IsHazardTile(l, 2, 1));
    CHECK(IsSolidTile(l, 3, 1));          // crumbling rock is solid (until it crumbles)
    CHECK(IsSolidTile(l, 4, 1));          // ice is solid
    CHECK(IsIceTile(l, 4, 1));
    CHECK(!IsIceTile(l, 3, 1));
    CHECK(l.gems.size() == 1);
    CHECK_NEAR(l.gems[0].x, 4 * 40 + 20);
}

TEST(theme_defaults_to_day) {
    Level l;
    CHECK(ParseLevel(l, "S\n#"));
    CHECK(l.theme == "day");
}

TEST(parse_background_directive) {
    Level l;
    CHECK(ParseLevel(l, "@background Parallax_Backgrounds_SnowyMountains 4 3\nS\n#"));
    CHECK(l.background == "Parallax_Backgrounds_SnowyMountains");
    CHECK(l.backgroundLayers.size() == 2 && l.backgroundLayers[0] == 4 && l.backgroundLayers[1] == 3);
    Level d;
    CHECK(ParseLevel(d, "S\n#"));
    CHECK(d.background.empty());
}
