#include "app.h"

#include "config.h"
#include "cursor.h"

// Button action ids (MenuItem::value).
static const char* QUIT       = "quit";
static const char* RESUME     = "resume";
static const char* CHECKPOINT = "checkpoint";
static const char* RESTART    = "restart";
static const char* LEVELS     = "levels";
static const char* AGAIN      = "again";
static const char* NEXT       = "next";

static bool IsNumberedLevel(const MenuItem& it) { return it.label.rfind("Level ", 0) == 0; }

static void StartLevel(App& app, const std::string& path) {
    app.levelPath = path;
    InitGame(app.game, path.c_str());
    app.screen = Screen::Playing;
}

static void ShowLevelSelect(App& app) {
    InitMenu(app.levelSelect, app.levelsDir.c_str());  // rescan: new level files show up
    for (int i = 0; i < (int)app.levelSelect.items.size(); i++)
        if (app.levelSelect.items[i].value == app.levelPath) app.levelSelect.selected = i;
    app.levelSelect.items.push_back({ QUIT, "Quit game" });
    app.screen = Screen::LevelSelect;
}

// The numbered level right after the current one in the level list, or "".
static std::string NextLevelPath(const App& app) {
    const std::vector<MenuItem>& items = app.levelSelect.items;
    for (int i = 0; i + 1 < (int)items.size(); i++)
        if (items[i].value == app.levelPath && IsNumberedLevel(items[i]) && IsNumberedLevel(items[i + 1]))
            return items[i + 1].value;
    return "";
}

static void ShowPause(App& app) {
    app.pause.items = { { RESUME, "Resume" }, { CHECKPOINT, "Restart from checkpoint" },
                        { RESTART, "Restart level" }, { LEVELS, "Level select" }, { QUIT, "Quit game" } };
    app.pause.selected = 0;
    app.pause.scroll = 0;
    app.screen = Screen::Paused;
}

static void ShowWon(App& app) {
    app.won.items = { { AGAIN, "Play again" } };
    if (!NextLevelPath(app).empty()) app.won.items.insert(app.won.items.begin(), { NEXT, "Next level" });
    app.won.items.push_back({ LEVELS, "Level select" });
    app.won.selected = 0;
    app.won.scroll = 0;
    app.screen = Screen::Won;
}

void InitApp(App& app, const char* levelsDir) {
    app.levelsDir = levelsDir;
    app.levelSelect = Menu{};
    app.quit = false;
    ShowLevelSelect(app);
}

Menu* CurrentMenu(App& app) {
    switch (app.screen) {
        case Screen::LevelSelect: return &app.levelSelect;
        case Screen::Paused:      return &app.pause;
        case Screen::Won:         return &app.won;
        case Screen::Playing:     return nullptr;
    }
    return nullptr;
}

bool CursorVisible(const App& app) { return app.screen != Screen::Playing; }

// Keyboard first, then mouse. Returns the chosen item's value, or "".
static std::string PickFromMenu(Menu& m, const AppInput& in) {
    int pick = StepMenu(m, in.up, in.down, in.confirm);
    if (pick < 0) pick = StepMenuMouse(m, in.mouse, in.mouseMoved, in.clicked, in.wheel, cfg::SCREEN_W);
    return pick >= 0 ? m.items[pick].value : "";
}

void StepApp(App& app, const AppInput& in, float frameTime) {
    switch (app.screen) {
        case Screen::LevelSelect: {
            std::string v = PickFromMenu(app.levelSelect, in);
            if (v == QUIT) app.quit = true;
            else if (!v.empty()) StartLevel(app, v);
            break;
        }
        case Screen::Playing:
            if (in.back) { ShowPause(app); break; }
            if (in.menuKey) { ShowLevelSelect(app); break; }
            UpdateGame(app.game, frameTime);
            if (app.game.mountain.won) ShowWon(app);
            break;
        case Screen::Paused: {
            if (in.back) { app.screen = Screen::Playing; break; }
            std::string v = PickFromMenu(app.pause, in);
            if (v == RESUME) app.screen = Screen::Playing;
            else if (v == CHECKPOINT) { ResetGame(app.game); app.screen = Screen::Playing; }
            else if (v == RESTART) StartLevel(app, app.levelPath);
            else if (v == LEVELS) ShowLevelSelect(app);
            else if (v == QUIT) app.quit = true;
            break;
        }
        case Screen::Won: {
            if (in.back || in.menuKey) { ShowLevelSelect(app); break; }
            std::string v = PickFromMenu(app.won, in);
            if (v == NEXT) StartLevel(app, NextLevelPath(app));
            else if (v == AGAIN) StartLevel(app, app.levelPath);
            else if (v == LEVELS) ShowLevelSelect(app);
            break;
        }
    }
}

AppInput ReadAppInput() {
    AppInput in;
    in.up      = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    in.down    = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    in.confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
    in.back    = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P);
    in.menuKey = IsKeyPressed(KEY_M);
    in.mouse   = GetMousePosition();
    Vector2 d  = GetMouseDelta();
    in.mouseMoved = d.x != 0.0f || d.y != 0.0f;
    in.clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    in.wheel   = GetMouseWheelMove();
    return in;
}

static void DrawCentered(const char* text, int y, int size, Color color) {
    DrawText(text, (cfg::SCREEN_W - MeasureText(text, size)) / 2, y, size, color);
}

static void DrawHelp(const char* text) {
    DrawCentered(text, cfg::SCREEN_H - 50, 20, (Color){ 60, 60, 70, 255 });
}

void DrawApp(const App& app) {
    const int W = cfg::SCREEN_W, H = cfg::SCREEN_H;
    const Color ink = { 50, 50, 60, 255 };
    switch (app.screen) {
        case Screen::LevelSelect:
            ClearBackground({ 180, 215, 240, 255 });
            DrawCentered("MOUNTAIN IDIOTS", 90, 64, ink);
            DrawCentered("Choose a level", 170, 28, DARKGRAY);
            if (app.levelSelect.items.size() <= 1) DrawCentered("No levels found in levels/", 200, 22, MAROON);
            DrawMenuItems(app.levelSelect, W);
            DrawHelp("Click or Enter: choose     Up/down, W/S or scroll: move");
            break;
        case Screen::Playing:
            DrawGame(app.game);
            break;
        case Screen::Paused:
            DrawGame(app.game);
            DrawRectangle(0, 0, W, H, Fade((Color){ 180, 215, 240, 255 }, 0.85f));
            DrawCentered("PAUSED", 110, 64, ink);
            DrawMenuItems(app.pause, W);
            DrawHelp("Esc or P: resume     Click or Enter: choose");
            break;
        case Screen::Won:
            DrawGame(app.game);  // the HUD shows "You made it!" and the time
            DrawMenuItems(app.won, W);
            DrawHelp("Click or Enter: choose     Esc: level select");
            break;
    }
    if (CursorVisible(app)) DrawPixelCursor();
}
