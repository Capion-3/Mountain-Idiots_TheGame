#include "check.h"
#include "../src/menu.h"

#include <cstdio>
#include <filesystem>

namespace fs = std::filesystem;

static fs::path MakeLevelDir(std::initializer_list<const char*> files) {
    fs::path dir = fs::temp_directory_path() / "mountainidiots_menu_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    for (const char* f : files) {
        FILE* fp = std::fopen((dir / f).string().c_str(), "w");
        std::fputs("S\n#\n", fp);
        std::fclose(fp);
    }
    return dir;
}

TEST(display_name_numbered) {
    CHECK(LevelDisplayName("level1.txt") == "Level 1");
    CHECK(LevelDisplayName("level12.txt") == "Level 12");
    CHECK(LevelDisplayName("kloefter.txt") == "Testbane: kloefter");
}

TEST(finds_levels_sorted_by_number) {
    fs::path dir = MakeLevelDir({ "level10.txt", "level2.txt", "level1.txt", "kloefter.txt", "noter.md" });
    std::vector<LevelEntry> levels = FindLevels(dir.string().c_str());
    CHECK(levels.size() == 4);  // only .txt files
    if (levels.size() == 4) {
        CHECK(levels[0].name == "Level 1");
        CHECK(levels[1].name == "Level 2");
        CHECK(levels[2].name == "Level 10");
        CHECK(levels[3].name == "Testbane: kloefter");  // other names are test levels, after the numbered ones
        CHECK(fs::exists(levels[0].path));
    }
    fs::remove_all(dir);
}

TEST(missing_folder_gives_no_levels) {
    CHECK(FindLevels("/tmp/findes/ikke/levels").empty());
}

TEST(menu_moves_and_wraps) {
    Menu m;
    m.levels = { { "a", "Level 1" }, { "b", "Level 2" }, { "c", "Level 3" } };
    CHECK(m.selected == 0);
    CHECK(StepMenu(m, false, true, false) == -1);
    CHECK(m.selected == 1);
    StepMenu(m, true, false, false);
    StepMenu(m, true, false, false);
    CHECK(m.selected == 2);  // up from the top wraps to the bottom
    StepMenu(m, false, true, false);
    CHECK(m.selected == 0);  // down from the bottom wraps to the top
}

TEST(menu_enter_picks_selected) {
    Menu m;
    m.levels = { { "a", "Level 1" }, { "b", "Level 2" } };
    m.selected = 1;
    CHECK(StepMenu(m, false, false, true) == 1);
}

TEST(menu_enter_with_no_levels_does_nothing) {
    Menu m;
    CHECK(StepMenu(m, false, true, true) == -1);
    CHECK(m.selected == 0);
}

TEST(refresh_keeps_selected_level) {
    fs::path dir = MakeLevelDir({ "level1.txt", "level2.txt", "level3.txt" });
    Menu m;
    InitMenu(m, dir.string().c_str());
    m.selected = 2;  // Level 3
    FILE* fp = std::fopen((dir / "level0.txt").string().c_str(), "w");  // a new level shows up first
    std::fputs("S\n#\n", fp);
    std::fclose(fp);
    InitMenu(m, dir.string().c_str());
    CHECK(m.levels.size() == 4);
    CHECK(m.levels[m.selected].name == "Level 3");
    fs::remove_all(dir);
}
