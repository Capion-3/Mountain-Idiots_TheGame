// MountainIdiots: two players chained together, climbing a mountain.

#include <string>

#include "app.h"

#include <string>
#include "config.h"
#include "netplay.h"
#include "raylib.h"
#include "font.h"
#include "sprites.h"

int main(int argc, char** argv) {
    // Network co-op (Bastian): --host, or --join <address>. See netplay.h.
    NetPlay net;
    if (!ParseNetArgs(argc, argv, net)) return 1;

    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    const char* title = net.role == NetRole::Host ? "MountainIdiots (host)"
                      : net.role == NetRole::Client ? "MountainIdiots (joined)" : "MountainIdiots";
    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, title);
    SetTargetFPS(144);
    SetExitKey(KEY_NULL);  // Esc pauses instead of closing; quit from the menus
    HideCursor();          // the app draws a pixel cursor on menu screens
    LoadSprites();         // pixel art from assets/ (falls back to shapes if missing)
    LoadUIFont();          // our pixel font (falls back to raylib's if missing)

    App app;
    // Idiot Expeditions saves the company (money, gear, crew, stars) next to the game.
    std::string save = std::string(GetApplicationDirectory()) + "savegame.txt";
    InitApp(app, "levels", save.c_str());
    app.net.port = net.port;
    if (net.role == NetRole::Host) StartHosting(app);  // then pick a level as usual
    if (net.role == NetRole::Client) StartJoining(app, net.host + ":" + std::to_string(net.port));

    while (!WindowShouldClose() && !app.quit) {
        StepApp(app, ReadAppInput(), GetFrameTime());
        BeginDrawing();
        DrawApp(app);
        EndDrawing();
    }
    NetShutdown(app.net);

    UnloadUIFont();
    UnloadSprites();
    CloseWindow();
    return 0;
}
