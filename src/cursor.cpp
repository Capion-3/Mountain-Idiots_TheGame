#include "cursor.h"

// X = dark edge, o = white fill, . = transparent. Top-left is the click point.
static const char* CURSOR_ART[] = {
    "X...........",
    "XX..........",
    "XoX.........",
    "XooX........",
    "XoooX.......",
    "XooooX......",
    "XoooooX.....",
    "XooooooX....",
    "XoooooooX...",
    "XooooooooX..",
    "XoooooXXXXX.",
    "XooXooX.....",
    "XoX.XooX....",
    "XX..XooX....",
    "X....XooX...",
    ".....XooX...",
    "......XX....",
};

std::vector<CursorPixel> CursorPixels(Vector2 pos) {
    std::vector<CursorPixel> pixels;
    for (int row = 0; row < (int)(sizeof(CURSOR_ART) / sizeof(CURSOR_ART[0])); row++) {
        for (int col = 0; CURSOR_ART[row][col] != '\0'; col++) {
            char c = CURSOR_ART[row][col];
            if (c == '.') continue;
            Rectangle r = { pos.x + col * CURSOR_SCALE, pos.y + row * CURSOR_SCALE, CURSOR_SCALE, CURSOR_SCALE };
            pixels.push_back({ r, c == 'X' });
        }
    }
    return pixels;
}

bool CursorInWindow(Vector2 mouse, int screenW, int screenH) {
    return mouse.x >= 0 && mouse.y >= 0 && mouse.x < screenW && mouse.y < screenH;
}

void DrawPixelCursor() {
    Vector2 mouse = GetMousePosition();
    if (!CursorInWindow(mouse, GetScreenWidth(), GetScreenHeight())) return;
    mouse.x = (float)(int)mouse.x;  // whole pixels keep the pixel art crisp
    mouse.y = (float)(int)mouse.y;
    for (const CursorPixel& p : CursorPixels(mouse))
        DrawRectangleRec(p.rect, p.outline ? (Color){ 50, 50, 60, 255 } : RAYWHITE);
}
