// Our own chunky pixel font (Josefine): capitals only, drawn at whole-number
// scales so it's always crisp. Made by art/font.py (assets/ui/font.png + font.txt).
// Without the font (tests, missing file) it falls back to raylib's DrawText.
#pragma once

#include "raylib.h"

bool LoadUIFontMetrics(const char* txtPath);   // glyph widths only (no window needed)
bool LoadUIFont();                             // metrics + texture (needs a window)
void UnloadUIFont();

int UIScale(int size);                         // art pixels -> screen: 2 (size<=30), 3 (<=48) or 6
int UILineHeight(int size);                    // one line of text incl. a little gap
int MeasureUI(const char* text, int size);
void DrawUI(const char* text, int x, int y, int size, Color color);
