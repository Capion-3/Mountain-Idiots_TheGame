// Level select menu (Josefine): lists every .txt file in levels/ so new levels
// show up without touching the code. level<N>.txt is shown as "Level N",
// every other .txt file as "Test level: <name>".
#pragma once

#include <string>
#include <vector>

#include "raylib.h"

struct LevelEntry {
    std::string path;  // file to load
    std::string name;  // shown in the menu
};

struct Menu {
    std::vector<LevelEntry> levels;
    int selected = 0;
    int scroll = 0;  // first visible row (the list scrolls only to keep the selection visible)
};

// "level12.txt" -> "Level 12"; any other file is a test level: "kloefter.txt" -> "Test level: kloefter".
std::string LevelDisplayName(const std::string& fileName);

// All .txt files in dir: level<N> first by number, then other names alphabetically.
// A relative dir that doesn't exist here is also looked for next to the game binary.
std::vector<LevelEntry> FindLevels(const char* dir);

// (Re)scans dir and keeps the same level selected if it still exists.
void InitMenu(Menu& m, const char* dir);

// Pure menu logic. Returns the index of the level to play, or -1.
int StepMenu(Menu& m, bool up, bool down, bool confirm);

// Where row i is on screen. False if it is scrolled out of view.
bool MenuRowRect(const Menu& m, int i, int screenW, Rectangle& out);

// Mouse: hovering (only when the mouse moved) selects a row, clicking a row
// starts it, the wheel moves the selection. Returns the level to play, or -1.
int StepMenuMouse(Menu& m, Vector2 mouse, bool mouseMoved, bool clicked, float wheel, int screenW);

// Keyboard (W/S or arrows, Enter) and mouse together.
int UpdateMenu(Menu& m, int screenW);

void DrawMenu(const Menu& m, int screenW, int screenH);
