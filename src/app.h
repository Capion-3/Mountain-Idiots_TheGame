// Screens and navigation (Josefine):
//   main menu -> levels / settings / controls
//   levels -> characters -> playing <-> paused (-> controls), playing -> won
// main.cpp just opens the window and runs the app.
#pragma once

#include <string>

#include "career.h"
#include "game.h"
#include "menu.h"
#include "netplay.h"
#include "sprites.h"

enum class Screen { MainMenu, LevelSelect, CharacterSelect, Settings, Controls, Playing, Paused, Won,
                    BaseCamp, Jobs, Shop, Crew, Payday,   // Idiot Expeditions (Josefine)
                    Postcard,    // story postcard after a finished act (Josefine)
                    Intro,       // "we're a delivery company": before the first mission
                    Diary,       // the company diary: the story so far
                    JoinSetup,   // typing the host's address (Bastian: network co-op)
                    Joined };    // playing P2 on someone else's game


// One job on the job board: a numbered level and what its file says about the job.
struct JobInfo {
    std::string path, file;  // "levels/level2.txt", "level2.txt"
    int number = 0;
    std::string job, client, quote, cargo;
    std::string review[3];   // the client's review for 0-1, 2 and 3 stars
    int pay = 0, starsNeeded = 0, gemsTotal = 0;
    float parTime = 0.0f;
};

constexpr float PAYDAY_LINE_TIME = 0.45f;  // count-up time per payday line

struct Settings {
    bool showTimer = false;    // timer in the corner while playing (off: Payday shows the time)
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
    // Typing (the join address).
    std::string typed;     // characters typed this frame
    bool backspace = false;
};

struct App {
    Screen screen = Screen::MainMenu;
    Screen controlsReturn = Screen::MainMenu;  // where Back on the controls screen goes
    std::string levelsDir;
    std::string levelPath;  // level being played
    Menu mainMenu, levelSelect, settingsMenu, controls, pause, won;
    Settings settings;
    int skins[2] = { SKIN_RUDY, SKIN_BO };  // chosen looks, kept between levels
    bool ready[2] = { false, false };
    std::string pendingLevel;                // chosen level, waiting for characters
    Game game;
    NetPlay net;                             // network co-op: hosting, or joined to a host
    Menu joinMenu;                           // games found on the network, Connect, Back
    NetDiscovery discovery;                  // listens for hosts on the local network (join screen)
    std::string joinAddress = "127.0.0.1";   // what's typed in the join screen
    bool quit = false;      // main.cpp closes the window when this is set

    // Idiot Expeditions (career mode)
    bool expedition = false;    // true while playing jobs for money, false in Free play
    Career career;
    std::string savePath;       // empty = don't save (tests that don't care)
    std::vector<JobInfo> jobs;
    int currentJob = -1;
    Menu baseCamp, jobsMenu, shopMenu, crewMenu, paydayMenu, postcardMenu, introMenu, diaryMenu;
    int introPage = 0;
    int postcardAct = 0;          // the postcard on screen
    std::string postcardThen;     // the Payday choice to carry out after it
    Payout payday;
    int paydayPrevStars = 0;
    float paydayTime = 0.0f;    // count-up animation clock
};

// savePath: where Idiot Expeditions keeps the company's money, gear, crew and stars.
void InitApp(App& app, const char* levelsDir, const char* savePath = "");

// Payday count-up finished (or skipped)?
bool PaydayDone(const App& app);
float PaydayDuration();

// Handles navigation and runs the game while Playing. No window needed for
// the navigation itself, so tests can drive it with AppInput.
void StepApp(App& app, const AppInput& in, float frameTime);

// Network co-op from the command line or the main menu (Bastian).
bool StartHosting(App& app);   // false if the port is taken
void StopHosting(App& app);
void StartJoining(App& app, const std::string& address);  // goes to the Joined screen

AppInput ReadAppInput();

// The menu shown on the current screen, or nullptr while playing.
Menu* CurrentMenu(App& app);

// The pixel cursor is only shown on menu screens.
bool CursorVisible(const App& app);

// Character select layout (for the mouse): player 0/1, dir -1 left arrow / +1 right arrow.
Rectangle CharSelectArrowRect(int player, int dir);
Rectangle CharSelectReadyRect(int player);

void DrawApp(const App& app);
