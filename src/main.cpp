// MountainIdiots: two players chained together, climbing a mountain.

#include "app.h"

#include <string>
#include "config.h"
#include "raylib.h"
#include "font.h"
#include "sprites.h"

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "MountainIdiots");
    SetTargetFPS(144);
    SetExitKey(KEY_NULL);  // Esc pauses instead of closing; quit from the menus
    HideCursor();          // the app draws a pixel cursor on menu screens
    LoadSprites();         // pixel art from assets/ (falls back to shapes if missing)
    LoadUIFont();          // our pixel font (falls back to raylib's if missing)

    App app;
    // Idiot Expeditions saves the company (money, gear, crew, stars) next to the game.
    std::string save = std::string(GetApplicationDirectory()) + "savegame.txt";
    InitApp(app, "levels", save.c_str());

    while (!WindowShouldClose() && !app.quit) {
        StepApp(app, ReadAppInput(), GetFrameTime());
        BeginDrawing();
        DrawApp(app);
        EndDrawing();
    }

    UnloadUIFont();
    UnloadSprites();
    CloseWindow();
    return 0;
}
