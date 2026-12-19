// Screens and navigation (Josefine): level select -> playing <-> paused, and
// the win screen. main.cpp just opens the window and runs the app.
#pragma once

#include <string>

#include "game.h"
#include "menu.h"

enum class Screen { LevelSelect, Playing, Paused, Won };

// One frame of menu/navigation input (the game reads its own controls).
struct AppInput {
    bool up = false, down = false, confirm = false;
    bool back = false;     // Esc or P: pause / resume / leave the win screen
    bool menuKey = false;  // M: straight to the level select
    Vector2 mouse = { 0, 0 };
    bool mouseMoved = false, clicked = false;
    float wheel = 0.0f;
};

struct App {
    Screen screen = Screen::LevelSelect;
    std::string levelsDir;
    std::string levelPath;  // level being played
    Menu levelSelect, pause, won;
    Game game;
    bool quit = false;      // main.cpp closes the window when this is set
};

void InitApp(App& app, const char* levelsDir);

// Handles navigation and runs the game while Playing. No window needed for
// the navigation itself, so tests can drive it with AppInput.
void StepApp(App& app, const AppInput& in, float frameTime);

AppInput ReadAppInput();

// The menu shown on the current screen, or nullptr while playing.
Menu* CurrentMenu(App& app);

// The pixel cursor is only shown on menu screens.
bool CursorVisible(const App& app);

void DrawApp(const App& app);
