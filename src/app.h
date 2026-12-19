// Screens and navigation (Josefine):
//   main menu -> levels / settings / controls
//   levels -> characters -> playing <-> paused (-> controls), playing -> won
// main.cpp just opens the window and runs the app.
#pragma once

#include <string>

#include "game.h"
#include "menu.h"
#include "sprites.h"

enum class Screen { MainMenu, LevelSelect, CharacterSelect, Settings, Controls, Playing, Paused, Won };

struct Settings {
    bool showTimer = true;     // timer in the corner while playing
    bool showControls = true;  // controls hint at the top while playing
};

// One frame of menu/navigation input (the game reads its own controls).
struct AppInput {
    bool up = false, down = false, confirm = false;
    bool back = false;     // Esc or P: pause / resume / one menu back
    bool menuKey = false;  // M: straight to the level select
    Vector2 mouse = { 0, 0 };
    bool mouseMoved = false, clicked = false;
    float wheel = 0.0f;
    // Character select: each player browses with their own keys.
    bool p1Left = false, p1Right = false, p1Ready = false;  // A, D, W
    bool p2Left = false, p2Right = false, p2Ready = false;  // Left, Right, Up
};

struct App {
    Screen screen = Screen::MainMenu;
    Screen controlsReturn = Screen::MainMenu;  // where Back on the controls screen goes
    std::string levelsDir;
    std::string levelPath;  // level being played
    Menu mainMenu, levelSelect, settingsMenu, controls, pause, won;
    Settings settings;
    int skins[2] = { SKIN_RED, SKIN_BLUE };  // chosen looks, kept between levels
    bool ready[2] = { false, false };
    std::string pendingLevel;                // chosen level, waiting for characters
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

// Character select layout (for the mouse): player 0/1, dir -1 left arrow / +1 right arrow.
Rectangle CharSelectArrowRect(int player, int dir);
Rectangle CharSelectReadyRect(int player);

void DrawApp(const App& app);
