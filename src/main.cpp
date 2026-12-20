// MountainIdiots: two players chained together, climbing a mountain.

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

    if (net.role == NetRole::Client) {  // the joined player only draws what the host sends
        int code = RunJoined(net);
        UnloadSprites();
        CloseWindow();
        return code;
    }

    App app;
    InitApp(app, "levels");
    if (net.role == NetRole::Host) NetHostStart(net);

    while (!WindowShouldClose() && !app.quit) {
        float dt = GetFrameTime();
        if (net.role == NetRole::Host) NetHostPoll(net, app.game);  // P2's input from the network
        StepApp(app, ReadAppInput(), dt);
        if (net.role == NetRole::Host) {
            bool inLevel = app.screen == Screen::Playing || app.screen == Screen::Paused || app.screen == Screen::Won;
            NetHostSend(net, app.game, inLevel ? app.levelPath : std::string(), dt);
        }
        BeginDrawing();
        DrawApp(app);
        DrawNetStatus(net);
        EndDrawing();
    }
    NetShutdown(net);

    UnloadSprites();
    CloseWindow();
    return 0;
}
