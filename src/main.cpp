// MountainIdiots: two players chained together, climbing a mountain.

#include <string>

#include "app.h"
#include "config.h"
#include "netplay.h"
#include "raylib.h"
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

    App app;
    InitApp(app, "levels");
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

    UnloadSprites();
    CloseWindow();
    return 0;
}
