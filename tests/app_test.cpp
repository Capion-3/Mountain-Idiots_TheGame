#include "check.h"
#include "../src/app.h"
#include "../src/font.h"
#include "../src/menu.h"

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

static AppInput Enter() { AppInput in{}; in.confirm = true; return in; }

// Main menu -> Levels -> the level with this label -> characters (Enter = go).
static bool Play(App& app, const char* level) {
    if (!(Choose(app, "Free play") && Choose(app, level))) return false;
    if (app.screen != Screen::CharacterSelect) return false;
    StepApp(app, Enter(), 0.0f);
    return app.screen == Screen::Playing;
}

static bool HasItem(App& app, const char* label) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (const MenuItem& it : m->items) if (it.label == label) return true;
    return false;
}

TEST(app_starts_in_main_menu) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    CHECK(app.screen == Screen::MainMenu);
    CHECK(HasItem(app, "Free play"));
    CHECK(HasItem(app, "Settings"));
    CHECK(HasItem(app, "Controls"));
    CHECK(HasItem(app, "Quit game"));
    CHECK(CursorVisible(app));
}

TEST(app_level_select_has_back_to_main) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    CHECK(Choose(app, "Free play"));
    CHECK(app.screen == Screen::LevelSelect);
    CHECK(app.levelSelect.items.size() == 3);
    CHECK(app.levelSelect.items.back().label == "Back");
    CHECK(Choose(app, "Back"));
    CHECK(app.screen == Screen::MainMenu);
}

TEST(app_esc_in_submenu_goes_back_to_main) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::MainMenu);
    Choose(app, "Settings");
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::MainMenu);
    Choose(app, "Controls");
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::MainMenu);
}

TEST(app_settings_toggle_timer) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Settings");
    CHECK(app.screen == Screen::Settings);
    CHECK(Choose(app, "Show timer: Off"));   // off by default
    CHECK(app.settings.showTimer);
    CHECK(HasItem(app, "Show timer: On"));
    CHECK(Choose(app, "Back"));
    Play(app, "Level 1");
    CHECK(app.game.mountain.showTimer);   // the setting reaches the game
}

TEST(app_settings_toggle_controls_hint) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Settings");
    CHECK(Choose(app, "Show controls: On"));
    CHECK(!app.settings.showControls);
    Choose(app, "Back");
    Play(app, "Level 1");
    CHECK(!app.game.showControls);
}

TEST(app_controls_from_pause_returns_to_pause) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Controls"));
    CHECK(app.screen == Screen::Controls);
    CHECK(Choose(app, "Back"));
    CHECK(app.screen == Screen::Paused);
}

TEST(app_pause_to_main_menu) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Main menu"));
    CHECK(app.screen == Screen::MainMenu);
}

TEST(app_picking_a_level_starts_it_and_hides_cursor) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    CHECK(Play(app, "Level 2"));
    CHECK(app.screen == Screen::Playing);
    CHECK(fs::path(app.levelPath).filename() == "level2.txt");
    CHECK(!CursorVisible(app));
}

TEST(app_quit_from_main_menu) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    CHECK(Choose(app, "Quit game"));
    CHECK(app.quit);
}

TEST(app_esc_pauses_and_resumes) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::Paused);
    CHECK(CursorVisible(app));
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::Playing);
}

TEST(app_pause_stops_time) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    float t = app.game.mountain.time;
    StepApp(app, None(), 1.0f);
    CHECK_NEAR(app.game.mountain.time, t);
}

TEST(app_pause_resume_button) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Resume"));
    CHECK(app.screen == Screen::Playing);
}

TEST(app_pause_restart_level_resets_time) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    app.game.mountain.time = 42.0f;
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Restart level"));
    CHECK(app.screen == Screen::Playing);
    CHECK_NEAR(app.game.mountain.time, 0.0f);
}

TEST(app_pause_restart_from_checkpoint_keeps_time) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    app.game.mountain.time = 42.0f;
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Last checkpoint"));
    CHECK(app.screen == Screen::Playing);
    CHECK_NEAR(app.game.mountain.time, 42.0f);
}

TEST(app_pause_to_level_select_keeps_level_selected) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    Play(app, "Level 2");
    StepApp(app, Back(), 0.0f);
    CHECK(Choose(app, "Level select"));
    CHECK(app.screen == Screen::LevelSelect);
    CHECK(app.levelSelect.items[app.levelSelect.selected].label == "Level 2");
}


TEST(app_m_goes_to_level_select) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Play(app, "Level 1");
    StepApp(app, MenuKey(), 0.0f);
    CHECK(app.screen == Screen::LevelSelect);
}

TEST(app_winning_offers_next_level) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt", "kloefter.txt" }).c_str());
    Play(app, "Level 1");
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
    Play(app, "Level 2");
    app.game.mountain.won = true;
    StepApp(app, None(), 0.0f);
    CHECK(!HasItem(app, "Next level"));  // the test level after it is not a "next level"
    CHECK(Choose(app, "Play again"));
    CHECK(app.screen == Screen::Playing);
    CHECK(!app.game.mountain.won);
}

TEST(app_level_goes_to_character_select) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    CHECK(app.screen == Screen::CharacterSelect);
    CHECK(CursorVisible(app));
    CHECK(app.skins[0] == SKIN_RUDY);
    CHECK(app.skins[1] == SKIN_BO);
}

TEST(app_character_select_cycles_and_skips_partner) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    AppInput right{}; right.p1Right = true;
    StepApp(app, right, 0.0f);
    CHECK(app.skins[0] == SKIN_BJORN);  // skips Blue, which player 2 has
    AppInput left{}; left.p1Left = true;
    StepApp(app, left, 0.0f);
    StepApp(app, left, 0.0f);
    CHECK(app.skins[0] == SKIN_GRUMBO);  // Red -> wraps around to the last one
}

TEST(app_both_ready_starts_with_chosen_looks) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    AppInput r1{}; r1.p1Right = true;
    StepApp(app, r1, 0.0f);                     // P1: Anchor
    AppInput ready1{}; ready1.p1Ready = true;
    StepApp(app, ready1, 0.0f);
    CHECK(app.screen == Screen::CharacterSelect);  // still waiting for player 2
    AppInput r2{}; r2.p2Right = true; r2.p2Right = true;
    StepApp(app, r2, 0.0f);                     // P2: Blue -> Hopper (Anchor taken)
    AppInput ready2{}; ready2.p2Ready = true;
    StepApp(app, ready2, 0.0f);
    CHECK(app.screen == Screen::Playing);
    CHECK(app.game.p1.skin == SKIN_BJORN);
    CHECK(app.game.p2.skin == SKIN_ZIPPY);
}

TEST(app_ready_player_cannot_change) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    AppInput ready1{}; ready1.p1Ready = true;
    StepApp(app, ready1, 0.0f);
    AppInput right{}; right.p1Right = true;
    StepApp(app, right, 0.0f);
    CHECK(app.skins[0] == SKIN_RUDY);
    StepApp(app, ready1, 0.0f);  // pressing again un-readies
    StepApp(app, right, 0.0f);
    CHECK(app.skins[0] == SKIN_BJORN);
}

TEST(app_character_select_esc_back_to_levels) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    StepApp(app, Back(), 0.0f);
    CHECK(app.screen == Screen::LevelSelect);
}

TEST(app_click_arrow_changes_character) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    Rectangle r = CharSelectArrowRect(1, +1);  // player 2's right arrow
    AppInput click{};
    click.mouse = { r.x + r.width / 2, r.y + r.height / 2 };
    click.clicked = true;
    StepApp(app, click, 0.0f);
    CHECK(app.skins[1] == SKIN_BJORN);
}

TEST(app_play_again_keeps_characters) {
    App app;
    InitApp(app, MakeLevels({ "level1.txt", "level2.txt" }).c_str());
    Choose(app, "Free play");
    Choose(app, "Level 1");
    AppInput r1{}; r1.p1Right = true;
    StepApp(app, r1, 0.0f);
    StepApp(app, Enter(), 0.0f);
    app.game.mountain.won = true;
    StepApp(app, None(), 0.0f);
    CHECK(Choose(app, "Next level"));
    CHECK(app.screen == Screen::Playing);  // no character select in between
    CHECK(app.game.p1.skin == SKIN_BJORN);
}

// ---------------------------------------------------------------- Idiot Expeditions

// Main menu -> Expeditions, past the intro (shown the first time) -> Base camp.
static bool OpenExpeditions(App& app) {
    if (!Choose(app, "Expeditions")) return false;
    for (int i = 0; i < 10 && app.screen == Screen::Intro; i++) {
        AppInput in{};
        in.confirm = true;
        StepApp(app, in, 0.0f);
    }
    return app.screen == Screen::BaseCamp;
}
static std::string MakeJobs() {
    fs::path dir = fs::temp_directory_path() / "mountainidiots_jobs_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const char* lv[] = {
        "@job Pizza\n@client Hikers\n@pay 200\n@par 60\n@stars 0\n........\n...S..G.\n########\n",
        "@job Selfie stick\n@pay 300\n@stars 2\n........\n...S..G.\n########\n",
    };
    for (int i = 0; i < 2; i++) {
        FILE* fp = std::fopen((dir / ("level" + std::to_string(i + 1) + ".txt")).string().c_str(), "w");
        std::fputs(lv[i], fp);
        std::fclose(fp);
    }
    return dir.string();
}
static std::string FreshSave() {
    std::string p = (fs::temp_directory_path() / "mountainidiots_save_app_test.txt").string();
    std::remove(p.c_str());
    return p;
}
static bool HasItemStarting(App& app, const char* prefix) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (const MenuItem& it : m->items) if (it.label.rfind(prefix, 0) == 0) return true;
    return false;
}
static bool ChooseStarting(App& app, const char* prefix) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (int i = 0; i < (int)m->items.size(); i++) {
        if (m->items[i].label.rfind(prefix, 0) == 0) {
            m->selected = i;
            AppInput in{};
            in.confirm = true;
            StepApp(app, in, 0.0f);
            return true;
        }
    }
    return false;
}
// Win the current job and let the payday count-up finish.
static void WinJob(App& app) {
    app.game.mountain.won = true;
    app.game.mountain.time = 30.0f;
    StepApp(app, None(), 0.0f);
    StepApp(app, None(), 10.0f);
}

TEST(expedition_base_camp) {
    App app;
    InitApp(app, MakeJobs().c_str(), FreshSave().c_str());
    CHECK(OpenExpeditions(app));
    CHECK(app.screen == Screen::BaseCamp);
    CHECK(app.career.money == 0);
    CHECK(HasItemStarting(app, "Next job"));
    CHECK(HasItem(app, "Shop"));
    CHECK(HasItem(app, "Crew"));
}

TEST(expedition_job_board_locks_by_stars) {
    App app;
    InitApp(app, MakeJobs().c_str(), FreshSave().c_str());
    OpenExpeditions(app);
    CHECK(Choose(app, "Job board"));
    CHECK(app.screen == Screen::Jobs);
    CHECK(app.jobs.size() == 2);
    CHECK(JobUnlocked(app.career, app.jobs[0].starsNeeded));
    CHECK(!JobUnlocked(app.career, app.jobs[1].starsNeeded));
    CHECK(ChooseStarting(app, "Level 2"));
    CHECK(app.screen == Screen::Jobs);  // locked: nothing happens
    CHECK(ChooseStarting(app, "Level 1"));
    CHECK(app.screen == Screen::CharacterSelect);
}

TEST(expedition_win_pays_saves_and_shows_payday) {
    std::string save = FreshSave();
    App app;
    InitApp(app, MakeJobs().c_str(), save.c_str());
    OpenExpeditions(app);
    ChooseStarting(app, "Next job");
    StepApp(app, Enter(), 0.0f);  // characters: go
    CHECK(app.screen == Screen::Playing);
    WinJob(app);
    CHECK(app.screen == Screen::Payday);
    CHECK(app.payday.total > 200);       // summit pay + gold time + safety
    CHECK(app.career.money == app.payday.total);
    CHECK(app.career.stars["level1.txt"] == 3);  // summit, all 0 gems, gold
    Career saved;
    CHECK(LoadCareer(saved, save.c_str()));
    CHECK(saved.money == app.career.money);
    CHECK(HasItemStarting(app, "Next job"));  // 3 stars unlocked level 2
    CHECK(ChooseStarting(app, "Next job"));
    CHECK(app.screen == Screen::Playing);
}

TEST(expedition_payday_count_up_can_be_skipped) {
    App app;
    InitApp(app, MakeJobs().c_str(), FreshSave().c_str());
    OpenExpeditions(app);
    ChooseStarting(app, "Next job");
    StepApp(app, Enter(), 0.0f);
    app.game.mountain.won = true;
    StepApp(app, None(), 0.0f);
    CHECK(app.screen == Screen::Payday);
    CHECK(!PaydayDone(app));
    StepApp(app, Enter(), 0.0f);   // first Enter skips the count-up, doesn't pick a button
    CHECK(PaydayDone(app));
    CHECK(app.screen == Screen::Payday);
}

TEST(expedition_shop_buys_and_applies_gear) {
    std::string save = FreshSave();
    App app;
    InitApp(app, MakeJobs().c_str(), save.c_str());
    app.career.money = 1000;
    OpenExpeditions(app);
    CHECK(Choose(app, "Shop"));
    CHECK(app.screen == Screen::Shop);
    CHECK(ChooseStarting(app, "Spring boots"));
    CHECK(app.career.gear[GEAR_SPRING] == 1);
    CHECK(app.career.money == 1000 - 200);
    Career saved;
    LoadCareer(saved, save.c_str());
    CHECK(saved.gear[GEAR_SPRING] == 1);
    CHECK(Choose(app, "Back"));
    ChooseStarting(app, "Next job");
    StepApp(app, Enter(), 0.0f);
    CHECK_NEAR(app.game.p1.gear.jump, 1.05f);
    CHECK_NEAR(app.game.p2.gear.jump, 1.05f);
}

TEST(expedition_crew_hire_and_only_hired_can_climb) {
    App app;
    InitApp(app, MakeJobs().c_str(), FreshSave().c_str());
    app.career.money = 300;
    OpenExpeditions(app);
    CHECK(Choose(app, "Crew"));
    CHECK(app.screen == Screen::Crew);
    CHECK(ChooseStarting(app, "Big Bjorn"));
    CHECK(app.career.hired[SKIN_BJORN]);
    CHECK(app.career.money == 0);
    Choose(app, "Back");
    ChooseStarting(app, "Next job");
    AppInput right{}; right.p1Right = true;
    StepApp(app, right, 0.0f);
    CHECK(app.skins[0] == SKIN_BJORN);   // Bo is taken by player 2
    StepApp(app, right, 0.0f);
    CHECK(app.skins[0] == SKIN_RUDY);    // Zippy, Ace, Grumbo aren't hired: skipped
}

// UX rule (Josefine): every menu button is the same size with the same text size, so
// every label on every screen must fit on a button at that size.
static bool AllLabelsFit(App& app, const char* where) {
    bool ok = true;
    for (const MenuItem& it : CurrentMenu(app)->items)
        if (!MenuLabelFits(it.label)) { std::printf("  too long on %s: '%s'\n", where, it.label.c_str()); ok = false; }
    return ok;
}

TEST(every_menu_label_fits_on_a_button) {
    CHECK(LoadUIFontMetrics("assets/ui/font.txt"));
    App app;
    InitApp(app, MakeJobs().c_str(), FreshSave().c_str());
    CHECK(AllLabelsFit(app, "main menu"));
    CHECK(Choose(app, "Settings"));    CHECK(AllLabelsFit(app, "settings"));    StepApp(app, Back(), 0);
    CHECK(Choose(app, "Free play"));   CHECK(AllLabelsFit(app, "levels"));      StepApp(app, Back(), 0);
    CHECK(OpenExpeditions(app)); CHECK(AllLabelsFit(app, "base camp"));
    CHECK(Choose(app, "Job board"));   CHECK(AllLabelsFit(app, "job board"));   StepApp(app, Back(), 0);
    CHECK(Choose(app, "Shop"));        CHECK(AllLabelsFit(app, "shop"));        StepApp(app, Back(), 0);
    CHECK(Choose(app, "Crew"));        CHECK(AllLabelsFit(app, "crew"));        StepApp(app, Back(), 0);
    // the real levels too (test levels show as "Test: <name>")
    App real;
    InitApp(real, "levels", FreshSave().c_str());
    CHECK(Choose(real, "Free play"));  CHECK(AllLabelsFit(real, "real levels"));
}

// Story (Josefine): finishing the last job of an act shows that act's postcard once,
// then carries on to where you were going; it's saved, so it never shows again.
static std::string MakeActJobs() {
    fs::path dir = fs::temp_directory_path() / "mountainidiots_act_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    for (int i = 1; i <= 4; i++) {
        FILE* fp = std::fopen((dir / ("level" + std::to_string(i) + ".txt")).string().c_str(), "w");
        std::fputs("@job J\n@client C\n@review1 bad\n@review2 ok\n@review3 great\n@pay 100\n@par 60\n"
                   "........\n...S..G.\n########\n", fp);
        std::fclose(fp);
    }
    return dir.string();
}

TEST(finishing_act_one_shows_the_postcard_once) {
    std::string save = FreshSave();
    App app;
    InitApp(app, MakeActJobs().c_str(), save.c_str());
    for (const char* f : { "level1.txt", "level2.txt", "level3.txt" }) RecordStars(app.career, f, 1);
    OpenExpeditions(app);
    CHECK(Choose(app, "Job board"));
    CHECK(ChooseStarting(app, "Level 4"));
    StepApp(app, Enter(), 0.0f);           // characters: go
    WinJob(app);
    CHECK(app.screen == Screen::Payday);
    StepApp(app, None(), 10.0f);           // let the count-up finish
    CHECK(Choose(app, "Base camp"));
    CHECK(app.screen == Screen::Postcard); // the act is done: postcard first
    CHECK(Choose(app, "Continue"));
    CHECK(app.screen == Screen::BaseCamp); // then where we were going
    CHECK(app.career.postcardsSeen == 1);
    Career saved;
    CHECK(LoadCareer(saved, save.c_str()));
    CHECK(saved.postcardsSeen == 1);
}

// Story (Josefine): the first time you open Expeditions you get the intro (we're a
// delivery company), then Base camp. Never again after that; the Diary has it.
TEST(intro_before_the_first_mission_then_never_again) {
    std::string save = FreshSave();
    App app;
    InitApp(app, MakeJobs().c_str(), save.c_str());
    CHECK(Choose(app, "Expeditions"));
    CHECK(app.screen == Screen::Intro);
    for (int i = 0; i < 10 && app.screen == Screen::Intro; i++) StepApp(app, Enter(), 0.0f);
    CHECK(app.screen == Screen::BaseCamp);
    CHECK(app.career.introSeen);
    CHECK(Choose(app, "Main menu"));
    CHECK(Choose(app, "Expeditions"));
    CHECK(app.screen == Screen::BaseCamp);    // not again
    CHECK(Choose(app, "Diary"));
    CHECK(app.screen == Screen::Diary);
    CHECK(HasItem(app, "How it started"));
}

// Job board = notes on a cork board, Shop = items on a shelf (Josefine): both are grids,
// moved around with the arrow keys / A-D, with Back under them.
static AppInput Key(bool up, bool down, bool left, bool right) {
    AppInput in{};
    in.up = up; in.down = down; in.p2Left = left; in.p2Right = right;
    return in;
}

TEST(job_board_and_shop_are_grids) {
    App app;
    InitApp(app, MakeJobs().c_str(), FreshSave().c_str());
    CHECK(OpenExpeditions(app));
    CHECK(Choose(app, "Job board"));
    Menu* m = CurrentMenu(app);
    m->selected = 0;
    StepApp(app, Key(false, false, false, true), 0); CHECK(m->selected == 1);   // right: next note
    StepApp(app, Key(false, false, false, true), 0); CHECK(m->selected == 1);   // no note further right
    StepApp(app, Key(false, false, true, false), 0); CHECK(m->selected == 0);   // left
    StepApp(app, Key(false, true, false, false), 0);                            // down: under the board
    CHECK(m->items[m->selected].label == "Back");
    StepApp(app, Key(true, false, false, false), 0);                            // up: back to the notes
    CHECK(m->items[m->selected].label != "Back");
    StepApp(app, AppInput{ .back = true }, 0);
    CHECK(Choose(app, "Shop"));
    m = CurrentMenu(app);
    m->selected = 0;
    for (int i = 0; i < 6; i++) StepApp(app, Key(false, false, false, true), 0);
    CHECK(m->selected == GEAR_COUNT - 1);                                       // the last thing on the shelf
}
