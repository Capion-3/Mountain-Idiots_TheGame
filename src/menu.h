// Menus (Josefine): a list of rows you pick with keyboard or mouse. Used for the
// level select (every .txt file in levels/, so new levels show up without
// touching the code) and for the pause and win buttons. level<N>.txt is shown as "Level N",
// every other .txt file as "Test: <name>".
#pragma once

#include <string>
#include <vector>

#include "raylib.h"

// One row in a menu: a level (value = file to load) or a button (value = action id).
struct MenuItem {
    std::string value;
    std::string label;  // shown in the menu
};

struct Menu {
    std::vector<MenuItem> items;
    int selected = 0;
    int scroll = 0;  // first visible row (the list scrolls only to keep the selection visible)
    int top = 240;   // y of the first row on screen
    int layoutW = 0; // > 0: centre the rows in the left layoutW pixels (room for a side panel)
    bool onDark = false;  // light text, for menus drawn over a dark background
};

// "level12.txt" -> "Level 12"; any other file is a test level: "kloefter.txt" -> "Test: kloefter".
std::string LevelDisplayName(const std::string& fileName);

// All .txt files in dir: level<N> first by number, then other names alphabetically.
// A relative dir that doesn't exist here is also looked for next to the game binary.
std::vector<MenuItem> FindLevels(const char* dir);

// (Re)scans dir and keeps the same level selected if it still exists.
void InitMenu(Menu& m, const char* dir);

// Pure menu logic. Returns the index of the level to play, or -1.
int StepMenu(Menu& m, bool up, bool down, bool confirm);

// Where row i is on screen. False if it is scrolled out of view.
bool MenuRowRect(const Menu& m, int i, int screenW, Rectangle& out);

// All menu buttons everywhere: one size, one text size (Josefine: UI/UX must never jump).
constexpr int MENU_BUTTON_W = 480, MENU_BUTTON_H = 48, MENU_TEXT_SIZE = 27;  // 160 x 16 art pixels at 3x
bool MenuLabelFits(const std::string& label);  // fits on a button at MENU_TEXT_SIZE

// Mouse: hovering (only when the mouse moved) selects a row, clicking a row
// starts it, the wheel moves the selection. Returns the level to play, or -1.
int StepMenuMouse(Menu& m, Vector2 mouse, bool mouseMoved, bool clicked, float wheel, int screenW);

// Draws the rows (highlighting the selected one) and scroll arrows. The screen
// around it (background, title, help text) is drawn by app.cpp.
void DrawMenuItems(const Menu& m, int screenW);
