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
    CHECK(LevelDisplayName("kloefter.txt") == "Test level: kloefter");
}

TEST(finds_levels_sorted_by_number) {
    fs::path dir = MakeLevelDir({ "level10.txt", "level2.txt", "level1.txt", "kloefter.txt", "noter.md" });
    std::vector<MenuItem> levels = FindLevels(dir.string().c_str());
    CHECK(levels.size() == 4);  // only .txt files
    if (levels.size() == 4) {
        CHECK(levels[0].label == "Level 1");
        CHECK(levels[1].label == "Level 2");
        CHECK(levels[2].label == "Level 10");
        CHECK(levels[3].label == "Test level: kloefter");  // other names are test levels, after the numbered ones
        CHECK(fs::exists(levels[0].value));
    }
    fs::remove_all(dir);
}

TEST(missing_folder_gives_no_levels) {
    CHECK(FindLevels("/tmp/findes/ikke/levels").empty());
}

TEST(menu_moves_and_wraps) {
    Menu m;
    m.items = { { "a", "Level 1" }, { "b", "Level 2" }, { "c", "Level 3" } };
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
    m.items = { { "a", "Level 1" }, { "b", "Level 2" } };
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
    CHECK(m.items.size() == 4);
    CHECK(m.items[m.selected].label == "Level 3");
    fs::remove_all(dir);
}

static Menu MenuWith(int count) {
    Menu m;
    for (int i = 0; i < count; i++) m.items.push_back({ "p" + std::to_string(i), "Level " + std::to_string(i + 1) });
    return m;
}
static Vector2 Center(Rectangle r) { return { r.x + r.width / 2, r.y + r.height / 2 }; }

TEST(clicking_a_row_starts_that_level) {
    Menu m = MenuWith(3);
    Rectangle row;
    CHECK(MenuRowRect(m, 2, 1280, row));
    CHECK(StepMenuMouse(m, Center(row), true, true, 0.0f, 1280) == 2);
    CHECK(m.selected == 2);
}

TEST(hovering_selects_without_starting) {
    Menu m = MenuWith(3);
    Rectangle row;
    MenuRowRect(m, 1, 1280, row);
    CHECK(StepMenuMouse(m, Center(row), true, false, 0.0f, 1280) == -1);
    CHECK(m.selected == 1);
}

TEST(resting_mouse_does_not_steal_keyboard_selection) {
    Menu m = MenuWith(3);
    Rectangle row;
    MenuRowRect(m, 1, 1280, row);
    m.selected = 2;  // chosen with the keyboard
    StepMenuMouse(m, Center(row), false, false, 0.0f, 1280);
    CHECK(m.selected == 2);
}

TEST(click_outside_rows_does_nothing) {
    Menu m = MenuWith(3);
    CHECK(StepMenuMouse(m, { 5, 5 }, true, true, 0.0f, 1280) == -1);
    CHECK(m.selected == 0);
}

TEST(wheel_moves_selection) {
    Menu m = MenuWith(3);
    StepMenuMouse(m, { 5, 5 }, false, false, -1.0f, 1280);  // scroll down
    CHECK(m.selected == 1);
    StepMenuMouse(m, { 5, 5 }, false, false, 1.0f, 1280);   // scroll up
    CHECK(m.selected == 0);
}

TEST(only_visible_rows_are_clickable) {
    Menu m = MenuWith(15);
    m.selected = 14;  // list scrolled to the bottom
    Rectangle row;
    CHECK(MenuRowRect(m, 14, 1280, row));
    CHECK(!MenuRowRect(m, 0, 1280, row));
}

TEST(menu_rows_start_at_menu_top) {
    Menu m = MenuWith(2);
    m.top = 580;
    Rectangle row;
    CHECK(MenuRowRect(m, 0, 1280, row));
    CHECK(row.y >= 570 && row.y <= 580);
}

TEST(menu_rows_can_be_laid_out_left_of_centre) {
    Menu m = MenuWith(2);
    m.layoutW = 900;  // list centred in the left 900 px (a side panel on the right)
    Rectangle row;
    CHECK(MenuRowRect(m, 0, 1280, row));
    CHECK_NEAR(row.x + row.width / 2, 450.0f);
}
