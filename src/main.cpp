// MountainIdiots: two players chained together, climbing a mountain.

#include "config.h"
#include "cursor.h"
#include "game.h"
#include "menu.h"
#include "raylib.h"

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "MountainIdiots");
    SetTargetFPS(144);
    HideCursor();  // we draw our own pixel cursor

    // Starts in the level menu; M in the game goes back to it.
    Menu menu;
    InitMenu(menu, "levels");
    Game game;
    bool playing = false;

    while (!WindowShouldClose()) {
        if (!playing) {
            int pick = UpdateMenu(menu, cfg::SCREEN_W);
            if (pick >= 0) {
                InitGame(game, menu.levels[pick].path.c_str());
                playing = true;
            }
        } else if (IsKeyPressed(KEY_M)) {
            InitMenu(menu, "levels");  // rescan, so new level files show up
            playing = false;
        } else {
            UpdateGame(game, GetFrameTime());
        }

        BeginDrawing();
        if (playing) DrawGame(game);
        else DrawMenu(menu, cfg::SCREEN_W, cfg::SCREEN_H);
        DrawPixelCursor();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
