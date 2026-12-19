// Level select menu (Josefine): lists every .txt file in levels/ so new levels
// show up without touching the code. level<N>.txt is shown as "Level N",
// every other .txt file as "Testbane: <name>".
#pragma once

#include <string>
#include <vector>

struct LevelEntry {
    std::string path;  // file to load
    std::string name;  // shown in the menu
};

struct Menu {
    std::vector<LevelEntry> levels;
    int selected = 0;
};

// "level12.txt" -> "Level 12"; any other file is a test level: "kloefter.txt" -> "Testbane: kloefter".
std::string LevelDisplayName(const std::string& fileName);

// All .txt files in dir: level<N> first by number, then other names alphabetically.
// A relative dir that doesn't exist here is also looked for next to the game binary.
std::vector<LevelEntry> FindLevels(const char* dir);

// (Re)scans dir and keeps the same level selected if it still exists.
void InitMenu(Menu& m, const char* dir);

// Pure menu logic. Returns the index of the level to play, or -1.
int StepMenu(Menu& m, bool up, bool down, bool confirm);

// Same as StepMenu, reading the keyboard (W/S or arrows, Enter).
int UpdateMenu(Menu& m);

void DrawMenu(const Menu& m, int screenW, int screenH);
