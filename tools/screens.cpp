// make screens: screenshots of EVERY screen, so UI/UX can be checked after any change
// (Josefine: buttons must not overlap titles, no text outside its frame, one pixel font,
// every button the same). Writes screens/<name>.png and screens/_all.png (one sheet).
#include "app.h"
#include "config.h"
#include "font.h"
#include "sprites.h"
#include "wolf.h"
#include "yeti.h"
#include "raylib.h"

#include <cstdio>
#include <string>

static AppInput Go() { AppInput in{}; in.confirm = true; return in; }
static AppInput Esc() { AppInput in{}; in.back = true; return in; }

static bool Pick(App& app, const char* prefix) {
    Menu* m = CurrentMenu(app);
    if (m)
        for (int i = 0; i < (int)m->items.size(); i++)
            if (m->items[i].label.rfind(prefix, 0) == 0) { m->selected = i; StepApp(app, Go(), 0); return true; }
    std::printf("screens: no menu item starting with '%s'\n", prefix);
    return false;
}

static void Shot(App& app, const char* name) {
    for (int i = 0; i < 3; i++) { BeginDrawing(); DrawApp(app); EndDrawing(); }
    TakeScreenshot(TextFormat("%s.png", name));  // raylib saves in the current folder; make moves them
}

static void Frames(App& app, int n) { for (int i = 0; i < n; i++) StepApp(app, AppInput{}, 1.0f / 60); }

int main() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "screens");
    LoadSprites();
    LoadUIFont();
    const char* save = "screens/savegame.txt";
    std::remove(save);

    App app;
    InitApp(app, "levels", save);
    Shot(app, "01_main");
    Pick(app, "Settings");  Shot(app, "02_settings"); StepApp(app, Esc(), 0);
    Pick(app, "Controls");  Shot(app, "03_controls"); StepApp(app, Esc(), 0);
    Pick(app, "Join game"); Shot(app, "04_join");     StepApp(app, Esc(), 0);

    // Idiot Expeditions with some money and stars, so every panel has content
    app.career.money = 520;
    RecordStars(app.career, "level1.txt", 2);
    Pick(app, "Expeditions"); Shot(app, "04b_intro");           // first time: the intro
    StepApp(app, Go(), 0); Shot(app, "04c_intro2");
    StepApp(app, Go(), 0); Shot(app, "04d_intro3");
    StepApp(app, Go(), 0); Shot(app, "05_basecamp");
    Pick(app, "Diary"); Shot(app, "05b_diary"); StepApp(app, Esc(), 0);
    Pick(app, "Job board"); app.jobsMenu.selected = 2; Shot(app, "06_jobs"); StepApp(app, Esc(), 0);
    Pick(app, "Shop");      app.shopMenu.selected = 3; Shot(app, "07_shop"); StepApp(app, Esc(), 0);
    Pick(app, "Crew");      app.crewMenu.selected = 2; Shot(app, "08_crew"); StepApp(app, Esc(), 0);
    Pick(app, "Next job");  Shot(app, "09_chars");
    StepApp(app, Go(), 0);
    Frames(app, 90);
    Game& g = app.game;
    SpawnYetiNear(g.yetis, g.p1.body.pos, 1, g.mountain.level);
    SpawnWolfNear(g.wolves, g.p1.body.pos, -1, g.mountain.level);
    Frames(app, 40);
    Shot(app, "10_play");
    StepApp(app, Esc(), 0); Shot(app, "11_pause"); StepApp(app, Esc(), 0);
    g.mountain.won = true; g.mountain.gemsCollected = 1; g.mountain.respawns = 2;
    StepApp(app, AppInput{}, 0);
    Frames(app, 400);
    Shot(app, "12_payday");

    // the story postcard after act 1
    app.postcardAct = 1;
    app.postcardMenu.items = { { "continue", "Continue" } };
    app.postcardMenu.selected = 0;
    app.postcardMenu.top = 610;
    app.screen = Screen::Postcard;
    Shot(app, "16_postcard");
    app.postcardAct = 2;
    Shot(app, "16b_postcard2");

    App free;
    InitApp(free, "levels", save);
    Pick(free, "Free play"); Shot(free, "13_levels");
    Pick(free, "Level 1"); StepApp(free, Go(), 0); Frames(free, 30);
    free.game.mountain.won = true; StepApp(free, AppInput{}, 0); Frames(free, 30);
    Shot(free, "14_won");

    App join;
    InitApp(join, "levels", save);
    StartJoining(join, "127.0.0.1:1");
    Shot(join, "15_joining");

    std::remove(save);
    UnloadUIFont();
    UnloadSprites();
    CloseWindow();
    return 0;
}
