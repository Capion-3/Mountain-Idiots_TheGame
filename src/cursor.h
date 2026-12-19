// Pixel-art mouse cursor (Josefine). The system cursor is hidden and this one
// is drawn on top of everything, in the menu and in the game.
#pragma once

#include <vector>

#include "raylib.h"

constexpr float CURSOR_SCALE = 2.0f;  // screen pixels per cursor pixel

struct CursorPixel {
    Rectangle rect;
    bool outline;  // true = dark edge, false = white fill
};

// The cursor's pixels with its tip (top-left pixel) at pos.
std::vector<CursorPixel> CursorPixels(Vector2 pos);

// Is the mouse over the window? (Checked by position: raylib's IsCursorOnScreen
// stays false until the mouse has moved into the window at least once.)
bool CursorInWindow(Vector2 mouse, int screenW, int screenH);

// Draws the cursor at the mouse, if the mouse is inside the window.
void DrawPixelCursor();
