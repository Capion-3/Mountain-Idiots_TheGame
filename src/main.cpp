// MountainIdiots: two players chained together, climbing a mountain.

#include "config.h"
#include "game.h"
#include "raylib.h"

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "MountainIdiots");
    SetTargetFPS(144);

    Game game;
    InitGame(game, "levels/bjerg1.txt");

    while (!WindowShouldClose()) {
        UpdateGame(game, GetFrameTime());
        BeginDrawing();
        DrawGame(game);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
