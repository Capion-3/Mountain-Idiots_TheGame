#include "check.h"
#include "../src/app.h"

#include <cstdio>
#include <filesystem>

namespace fs = std::filesystem;

static std::string MakeLevels(std::initializer_list<const char*> files) {
    fs::path dir = fs::temp_directory_path() / "mountainidiots_app_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    for (const char* f : files) {
        FILE* fp = std::fopen((dir / f).string().c_str(), "w");
        std::fputs("........\n...S....\n########\n", fp);
        std::fclose(fp);
    }
    return dir.string();
}

static AppInput None() { return AppInput{}; }
static AppInput Back() { AppInput in{}; in.back = true; return in; }
static AppInput MenuKey() { AppInput in{}; in.menuKey = true; return in; }

// Selects the item with this label in the current menu and presses Enter.
static bool Choose(App& app, const char* label) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (int i = 0; i < (int)m->items.size(); i++) {
        if (m->items[i].label == label) {
            m->selected = i;
            AppInput in{};
            in.confirm = true;
            StepApp(app, in, 0.0f);
            return true;
        }
    }
    return false;
}

static bool HasItem(App& app, const char* label) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (const MenuItem& it : m->items) if (it.label == label) return true;
    return false;
}

TEST(app_starts_in_level_select_with_quit) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    CHECK(app.screen == Screen::LevelSelect);
    CHECK(app.levelSelect.items.size() == 3);
    CHECK(app.levelSelect.items.back().label == "Quit game");
    CHECK(CursorVisible(app));
}

TEST(app_picking_a_level_starts_it_and_hides_cursor) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    CHECK(Choose(app, "Level 2"));
    CHECK(app.screen == Screen::Playing);
    CHECK(fs::path(app.levelPath).filename() == "level2.txt");
    CHECK(!CursorVisible(app));
}

TEST(app_quit_from_level_select) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    CHECK(Choose(app, "Quit game"));
    CHECK(app.quit);
}

TEST(app_esc_pauses_and_resumes) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::Paused);
    CHECK(CursorVisible(app));
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::Playing);
}

TEST(app_pause_stops_time) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    float t = app.game.mountain.time;
    StepApp(app, None(), 1.0f);
    CHECK_NEAR(app.game.mountain.time, t);
}

TEST(app_pause_resume_button) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Resume"));
    CHECK(app.screen == Screen::Playing);
}

TEST(app_pause_restart_level_resets_time) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    app.game.mountain.time = 42.0f;
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Restart level"));
    CHECK(app.screen == Screen::Playing);
    CHECK_NEAR(app.game.mountain.time, 0.0f);
}

TEST(app_pause_restart_from_checkpoint_keeps_time) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    app.game.mountain.time = 42.0f;
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Restart from checkpoint"));
    CHECK(app.screen == Screen::Playing);
    CHECK_NEAR(app.game.mountain.time, 42.0f);
}

TEST(app_pause_to_level_select_keeps_level_selected) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    Choose(app, "Level 2");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Level select"));
    CHECK(app.screen == Screen::LevelSelect);
    CHECK(app.levelSelect.items[app.levelSelect.selected].label == "Level 2");
}

TEST(app_pause_quit) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Quit game"));
    CHECK(app.quit);
}

TEST(app_m_goes_to_level_select) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Level 1");
    StepApp(app, MenuKey(), 0.0f);
    CHECK(app.screen == Screen::LevelSelect);
}

TEST(app_winning_offers_next_level) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt", "kloefter.txt" }).c_str());
    Choose(app, "Level 1");
    app.game.mountain.won = true;
    StepApp(app, None(), 0.0f);
    CHECK(app.screen == Screen::Won);
    CHECK(CursorVisible(app));
    CHECK(HasItem(app, "Play again"));
    CHECK(Choose(app, "Next level"));
    CHECK(app.screen == Screen::Playing);
    CHECK(fs::path(app.levelPath).filename() == "level2.txt");
}

TEST(app_last_level_has_no_next) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt", "kloefter.txt" }).c_str());
    Choose(app, "Level 2");
    app.game.mountain.won = true;
    StepApp(app, None(), 0.0f);
    CHECK(!HasItem(app, "Next level"));  // the test level after it is not a "next level"
    CHECK(Choose(app, "Play again"));
    CHECK(app.screen == Screen::Playing);
    CHECK(!app.game.mountain.won);
}
