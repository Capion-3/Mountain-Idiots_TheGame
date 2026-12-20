#include "app.h"

#include <cmath>

#include "config.h"
#include "cursor.h"

// Button action ids (MenuItem::value).
static const char* QUIT       = "quit";
static const char* RESUME     = "resume";
static const char* CHECKPOINT = "checkpoint";
static const char* RESTART    = "restart";
static const char* LEVELS     = "levels";
static const char* AGAIN      = "again";
static const char* NEXT       = "next";
static const char* BACK       = "back";
static const char* MAIN       = "main";
static const char* SETTINGS   = "settings";
static const char* CONTROLS   = "controls";
static const char* TIMER      = "timer";
static const char* HINTS      = "hints";
static const char* HOST       = "host";
static const char* STOPHOST   = "stophost";
static const char* JOIN       = "join";
static const char* CONNECT    = "connect";

static bool IsNumberedLevel(const MenuItem& it) { return it.label.rfind("Level ", 0) == 0; }

static void ShowMenu(App& app, Menu& m, Screen screen, std::vector<MenuItem> items) {
    m.items = std::move(items);
    m.selected = 0;
    m.scroll = 0;
    app.screen = screen;
}

static void ShowMainMenu(App& app) {
    bool hosting = app.net.role == NetRole::Host;
    ShowMenu(app, app.mainMenu, Screen::MainMenu,
             { { LEVELS, "Levels" },
               hosting ? MenuItem{ STOPHOST, "Stop hosting" } : MenuItem{ HOST, "Host game (online)" },
               { JOIN, "Join game (online)" },
               { SETTINGS, "Settings" }, { CONTROLS, "Controls" }, { QUIT, "Quit game" } });
    app.mainMenu.top = 220;  // six buttons: start a bit higher
}

static void ShowJoinSetup(App& app) {
    ShowMenu(app, app.joinMenu, Screen::JoinSetup, { { CONNECT, "Connect" }, { BACK, "Back" } });
    app.joinMenu.top = 380;  // under the address field
}

// Network co-op (Bastian) ------------------------------------------------------

bool StartHosting(App& app) {
    if (app.net.role == NetRole::Client) NetShutdown(app.net);
    if (app.net.role == NetRole::Host && app.net.listener.Open()) return true;
    int port = app.net.port;
    app.net = NetPlay{};
    app.net.port = port;
    bool ok = NetHostStart(app.net);
    if (!ok) app.net.role = NetRole::Off;
    return ok;
}

void StopHosting(App& app) {
    NetShutdown(app.net);
    int port = app.net.port;
    app.net = NetPlay{};
    app.net.port = port;
    app.game.remoteP2 = false;
}

void StartJoining(App& app, const std::string& address) {
    if (app.net.role == NetRole::Host) StopHosting(app);
    int port = app.net.port > 0 ? app.net.port : NET_DEFAULT_PORT;
    app.net = NetPlay{};
    app.net.role = NetRole::Client;
    app.net.port = port;
    NetSplitAddress(address, app.net.host, app.net.port);
    app.net.status = "Connecting...";
    PrepareJoinedGame(app.game);
    app.screen = Screen::Joined;
}

static void LeaveJoined(App& app) {
    NetShutdown(app.net);
    int port = app.net.port;
    app.net = NetPlay{};
    app.net.port = port;
    ShowMainMenu(app);
}

static const char* OnOff(bool on) { return on ? "On" : "Off"; }

static std::vector<MenuItem> SettingsItems(const Settings& s) {
    return { { TIMER, std::string("Show timer: ") + OnOff(s.showTimer) },
             { HINTS, std::string("Show controls in game: ") + OnOff(s.showControls) },
             { BACK, "Back" } };
}

static void ShowSettings(App& app) { ShowMenu(app, app.settingsMenu, Screen::Settings, SettingsItems(app.settings)); }

static void ShowControls(App& app, Screen returnTo) {
    app.controlsReturn = returnTo;
    ShowMenu(app, app.controls, Screen::Controls, { { BACK, "Back" } });
    app.controls.top = 580;  // below the key table
}

static void ApplySettings(App& app) {
    app.game.mountain.showTimer = app.settings.showTimer;
    app.game.showControls = app.settings.showControls;
}

static void StartLevel(App& app, const std::string& path) {
    app.levelPath = path;
    InitGame(app.game, path.c_str());
    ApplySettings(app);
    app.game.p1.skin = app.skins[0];
    app.game.p2.skin = app.skins[1];
    app.screen = Screen::Playing;
}

static void ShowCharacterSelect(App& app, const std::string& level) {
    app.pendingLevel = level;
    app.ready[0] = app.ready[1] = false;
    app.screen = Screen::CharacterSelect;
}

// Next/previous look for a player, skipping the one the other player has.
static void CycleSkin(App& app, int player, int dir) {
    int other = app.skins[1 - player];
    int s = app.skins[player];
    do { s = (s + dir + SKIN_COUNT) % SKIN_COUNT; } while (s == other);
    app.skins[player] = s;
}

// Character select layout: two panels, player 1 left, player 2 right.
static float PanelCenterX(int player) { return cfg::SCREEN_W * 0.5f + (player == 0 ? -300.0f : 300.0f); }

Rectangle CharSelectArrowRect(int player, int dir) {
    float cx = PanelCenterX(player) + dir * 150.0f;
    return { cx - 28.0f, 250.0f, 56.0f, 70.0f };
}

Rectangle CharSelectReadyRect(int player) {
    return { PanelCenterX(player) - 110.0f, 480.0f, 220.0f, 52.0f };
}

static void ShowLevelSelect(App& app) {
    InitMenu(app.levelSelect, app.levelsDir.c_str());  // rescan: new level files show up
    for (int i = 0; i < (int)app.levelSelect.items.size(); i++)
        if (app.levelSelect.items[i].value == app.levelPath) app.levelSelect.selected = i;
    app.levelSelect.items.push_back({ BACK, "Back" });
    app.screen = Screen::LevelSelect;
}

// The numbered level right after the current one in the level list, or "".
static std::string NextLevelPath(const App& app) {
    const std::vector<MenuItem>& items = app.levelSelect.items;
    for (int i = 0; i + 1 < (int)items.size(); i++)
        if (items[i].value == app.levelPath && IsNumberedLevel(items[i]) && IsNumberedLevel(items[i + 1]))
            return items[i + 1].value;
    return "";
}

static void ShowPause(App& app) {
    ShowMenu(app, app.pause, Screen::Paused,
             { { RESUME, "Resume" }, { CHECKPOINT, "Restart from checkpoint" }, { RESTART, "Restart level" },
               { CONTROLS, "Controls" }, { LEVELS, "Level select" }, { MAIN, "Main menu" } });
}

static void ShowWon(App& app) {
    app.won.items = { { AGAIN, "Play again" } };
    if (!NextLevelPath(app).empty()) app.won.items.insert(app.won.items.begin(), { NEXT, "Next level" });
    app.won.items.push_back({ LEVELS, "Level select" });
    app.won.selected = 0;
    app.won.scroll = 0;
    app.screen = Screen::Won;
}

void InitApp(App& app, const char* levelsDir) {
    app.levelsDir = levelsDir;
    app.levelSelect = Menu{};
    app.quit = false;
    ShowMainMenu(app);
}

Menu* CurrentMenu(App& app) {
    switch (app.screen) {
        case Screen::MainMenu:    return &app.mainMenu;
        case Screen::LevelSelect: return &app.levelSelect;
        case Screen::CharacterSelect: return nullptr;
        case Screen::Settings:    return &app.settingsMenu;
        case Screen::Controls:    return &app.controls;
        case Screen::Paused:      return &app.pause;
        case Screen::Won:         return &app.won;
        case Screen::Playing:     return nullptr;
        case Screen::JoinSetup:   return &app.joinMenu;
        case Screen::Joined:      return nullptr;
    }
    return nullptr;
}

bool CursorVisible(const App& app) { return app.screen != Screen::Playing && app.screen != Screen::Joined; }

// Keyboard first, then mouse. Returns the chosen item's value, or "".
static std::string PickFromMenu(Menu& m, const AppInput& in) {
    int pick = StepMenu(m, in.up, in.down, in.confirm);
    if (pick < 0) pick = StepMenuMouse(m, in.mouse, in.mouseMoved, in.clicked, in.wheel, cfg::SCREEN_W);
    return pick >= 0 ? m.items[pick].value : "";
}

static void StepScreens(App& app, const AppInput& in, float frameTime);

void StepApp(App& app, const AppInput& in, float frameTime) {
    bool hosting = app.net.role == NetRole::Host;
    if (hosting) NetHostPoll(app.net, app.game);  // the joined player's input, before the game step
    StepScreens(app, in, frameTime);
    if (hosting && app.net.role == NetRole::Host) {
        bool inLevel = app.screen == Screen::Playing || app.screen == Screen::Paused || app.screen == Screen::Won ||
                       (app.screen == Screen::Controls && app.controlsReturn == Screen::Paused);
        NetHostSend(app.net, app.game, inLevel ? app.levelPath : std::string(), frameTime);
    }
}

static void StepScreens(App& app, const AppInput& in, float frameTime) {
    switch (app.screen) {
        case Screen::MainMenu: {
            std::string v = PickFromMenu(app.mainMenu, in);
            if (v == LEVELS) ShowLevelSelect(app);
            else if (v == HOST) { if (StartHosting(app)) ShowLevelSelect(app); else ShowMainMenu(app); }
            else if (v == STOPHOST) { StopHosting(app); ShowMainMenu(app); }
            else if (v == JOIN) ShowJoinSetup(app);
            else if (v == SETTINGS) ShowSettings(app);
            else if (v == CONTROLS) ShowControls(app, Screen::MainMenu);
            else if (v == QUIT) app.quit = true;
            break;
        }
        case Screen::LevelSelect: {
            if (in.back) { ShowMainMenu(app); break; }
            std::string v = PickFromMenu(app.levelSelect, in);
            if (v == BACK) ShowMainMenu(app);
            else if (!v.empty()) ShowCharacterSelect(app, v);
            break;
        }
        case Screen::CharacterSelect: {
            if (in.back) { ShowLevelSelect(app); break; }
            if (in.confirm) { StartLevel(app, app.pendingLevel); break; }
            const bool left[2]  = { in.p1Left, in.p2Left };
            const bool right[2] = { in.p1Right, in.p2Right };
            bool readyKey[2]    = { in.p1Ready, in.p2Ready };
            for (int p = 0; p < 2; p++) {
                if (in.clicked) {
                    if (CheckCollisionPointRec(in.mouse, CharSelectArrowRect(p, -1))) { if (!app.ready[p]) CycleSkin(app, p, -1); }
                    else if (CheckCollisionPointRec(in.mouse, CharSelectArrowRect(p, +1))) { if (!app.ready[p]) CycleSkin(app, p, +1); }
                    else if (CheckCollisionPointRec(in.mouse, CharSelectReadyRect(p))) readyKey[p] = true;
                }
                if (!app.ready[p] && left[p]) CycleSkin(app, p, -1);
                if (!app.ready[p] && right[p]) CycleSkin(app, p, +1);
                if (readyKey[p]) app.ready[p] = !app.ready[p];
            }
            // Hosting with someone joined: they're player 2, so only the host has to get ready.
            if (app.net.role == NetRole::Host && app.net.connected) app.ready[1] = true;
            if (app.ready[0] && app.ready[1]) StartLevel(app, app.pendingLevel);
            break;
        }
        case Screen::JoinSetup: {
            if (in.back) { ShowMainMenu(app); break; }
            for (char c : in.typed) {  // an address: letters, digits, dots, colon, dash
                bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                          c == '.' || c == ':' || c == '-';
                if (ok && app.joinAddress.size() < 40) app.joinAddress += c;
            }
            if (in.backspace && !app.joinAddress.empty()) app.joinAddress.pop_back();
            // Enter connects; the mouse can click Connect or Back (W/S are letters here, not menu keys).
            int pick = StepMenuMouse(app.joinMenu, in.mouse, in.mouseMoved, in.clicked, in.wheel, cfg::SCREEN_W);
            std::string v = pick >= 0 ? app.joinMenu.items[pick].value : "";
            if (in.confirm && in.typed.empty()) v = CONNECT;
            if (v == BACK) ShowMainMenu(app);
            else if (v == CONNECT && !app.joinAddress.empty()) StartJoining(app, app.joinAddress);
            break;
        }
        case Screen::Joined:
            if (in.back) { LeaveJoined(app); break; }
            NetClientUpdate(app.net, app.game, ReadJoinedInput(app.game), frameTime);
            break;
        case Screen::Settings: {
            if (in.back) { ShowMainMenu(app); break; }
            std::string v = PickFromMenu(app.settingsMenu, in);
            if (v == TIMER) app.settings.showTimer = !app.settings.showTimer;
            else if (v == HINTS) app.settings.showControls = !app.settings.showControls;
            else if (v == BACK) { ShowMainMenu(app); break; }
            if (!v.empty()) app.settingsMenu.items = SettingsItems(app.settings);  // refresh On/Off labels
            break;
        }
        case Screen::Controls: {
            std::string v = PickFromMenu(app.controls, in);
            if (in.back || v == BACK) {
                if (app.controlsReturn == Screen::Paused) app.screen = Screen::Paused;
                else ShowMainMenu(app);
            }
            break;
        }
        case Screen::Playing:
            if (in.back) { ShowPause(app); break; }
            if (in.menuKey) { ShowLevelSelect(app); break; }
            UpdateGame(app.game, frameTime);
            if (app.game.mountain.won) ShowWon(app);
            break;
        case Screen::Paused: {
            if (in.back) { app.screen = Screen::Playing; break; }
            std::string v = PickFromMenu(app.pause, in);
            if (v == RESUME) app.screen = Screen::Playing;
            else if (v == CHECKPOINT) { ResetGame(app.game); app.screen = Screen::Playing; }
            else if (v == RESTART) StartLevel(app, app.levelPath);
            else if (v == CONTROLS) ShowControls(app, Screen::Paused);
            else if (v == LEVELS) ShowLevelSelect(app);
            else if (v == MAIN) ShowMainMenu(app);
            break;
        }
        case Screen::Won: {
            if (in.back || in.menuKey) { ShowLevelSelect(app); break; }
            std::string v = PickFromMenu(app.won, in);
            if (v == NEXT) StartLevel(app, NextLevelPath(app));
            else if (v == AGAIN) StartLevel(app, app.levelPath);
            else if (v == LEVELS) ShowLevelSelect(app);
            break;
        }
    }
}

AppInput ReadAppInput() {
    AppInput in;
    in.up      = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    in.down    = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    in.confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
    in.back    = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P);
    in.menuKey = IsKeyPressed(KEY_M);
    in.mouse   = GetMousePosition();
    Vector2 d  = GetMouseDelta();
    in.mouseMoved = d.x != 0.0f || d.y != 0.0f;
    in.clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    in.wheel   = GetMouseWheelMove();
    in.p1Left  = IsKeyPressed(KEY_A);
    in.p1Right = IsKeyPressed(KEY_D);
    in.p1Ready = IsKeyPressed(KEY_W);
    in.p2Left  = IsKeyPressed(KEY_LEFT);
    in.p2Right = IsKeyPressed(KEY_RIGHT);
    in.p2Ready = IsKeyPressed(KEY_UP);
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
        if (c < 128) in.typed += (char)c;
    in.backspace = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    return in;
}

static void DrawCentered(const char* text, int y, int size, Color color) {
    DrawText(text, (cfg::SCREEN_W - MeasureText(text, size)) / 2, y, size, color);
}

static void DrawHelp(const char* text) {
    DrawCentered(text, cfg::SCREEN_H - 50, 20, (Color){ 60, 60, 70, 255 });
}

static void DrawCharacterSelect(const App& app) {
    const Color ink = { 50, 50, 60, 255 };
    const Color pc[2] = { { 220, 70, 60, 255 }, { 60, 120, 220, 255 } };
    const char* who[2] = { "Player 1", "Player 2" };
    const char* keys[2] = { "A / D: choose   W: ready", "Left / Right: choose   Up: ready" };
    ClearBackground({ 180, 215, 240, 255 });
    DrawCentered("CHOOSE YOUR IDIOT", 60, 56, ink);
    Vector2 mouse = GetMousePosition();
    for (int p = 0; p < 2; p++) {
        float cx = PanelCenterX(p);
        Rectangle panel = { cx - 200.0f, 140.0f, 400.0f, 440.0f };
        DrawRectangleRounded(panel, 0.08f, 8, Fade(WHITE, app.ready[p] ? 0.75f : 0.45f));
        if (app.ready[p]) DrawRectangleRoundedLinesEx(panel, 0.08f, 8, 4.0f, pc[p]);
        int tw = MeasureText(who[p], 30);
        DrawText(who[p], (int)(cx - tw / 2), 155, 30, pc[p]);

        // The character, big: 20x24 art at 7x.
        const SpriteSet& art = Sprites();
        Rectangle dst = { cx - 70.0f, 200.0f, 140.0f, 168.0f };
        if (art.loaded) {
            Texture2D t = art.skins[app.skins[p]].frames[(int)PlayerFrameFor(true, 0, 0, GetTime(), p * 1.7)];
            DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, dst, { 0, 0 }, 0.0f, WHITE);
        } else {
            DrawRectangleRec(dst, pc[p]);
        }
        const char* name = SkinName(app.skins[p]);
        DrawText(name, (int)(cx - MeasureText(name, 36) / 2), 390, 36, ink);

        if (!app.ready[p]) {
            for (int dir = -1; dir <= 1; dir += 2) {
                Rectangle a = CharSelectArrowRect(p, dir);
                bool hover = CheckCollisionPointRec(mouse, a);
                DrawRectangleRounded(a, 0.3f, 6, Fade(WHITE, hover ? 0.9f : 0.5f));
                const char* arrow = dir < 0 ? "<" : ">";
                DrawText(arrow, (int)(a.x + a.width / 2 - MeasureText(arrow, 44) / 2), (int)a.y + 14, 44, ink);
            }
        }
        Rectangle r = CharSelectReadyRect(p);
        bool hover = CheckCollisionPointRec(mouse, r);
        DrawRectangleRounded(r, 0.3f, 6, app.ready[p] ? pc[p] : Fade(WHITE, hover ? 0.9f : 0.6f));
        const char* label = app.ready[p] ? "READY!" : "Ready?";
        DrawText(label, (int)(r.x + r.width / 2 - MeasureText(label, 30) / 2), (int)r.y + 11, 30,
                 app.ready[p] ? WHITE : ink);
        int kw = MeasureText(keys[p], 18);
        DrawText(keys[p], (int)(cx - kw / 2), 545, 18, DARKGRAY);
    }
    DrawHelp("Both ready (or Enter): start     Esc: back to levels");
}

// Key reference: one row per action, both players side by side.
static void DrawControlsTable() {
    const Color ink = { 50, 50, 60, 255 };
    const Color p1 = { 220, 70, 60, 255 }, p2 = { 60, 120, 220, 255 };
    DrawText("CONTROLS", (cfg::SCREEN_W - MeasureText("CONTROLS", 56)) / 2, 40, 56, ink);
    const int xAction = 220, xP1 = 600, xP2 = 820, top = 115, rowH = 34, size = 24;
    DrawText("Player 1", xP1, top, size, p1);
    DrawText("Player 2", xP2, top, size, p2);
    const char* rows[][3] = {
        { "Move",                     "A / D",       "Left / Right" },
        { "Jump",                     "W",           "Up" },
        { "Grip (+ into wall: climb)", "Left Shift",  "Right Shift" },
        { "Push / grab / haul up",    "S",           "Down" },
    };
    int y = top + rowH + 6;
    for (auto& r : rows) {
        DrawText(r[0], xAction, y, size, ink);
        DrawText(r[1], xP1, y, size, ink);
        DrawText(r[2], xP2, y, size, ink);
        y += rowH;
    }
    y += 10;
    const char* both[][2] = {
        { "Back to checkpoint", "R" },
        { "Pause",              "Esc or P" },
        { "Level select",       "M" },
        { "Reload level file",  "L" },
        { "Debug info",         "F1" },
    };
    for (auto& r : both) {
        DrawText(r[0], xAction, y, size, ink);
        DrawText(r[1], xP1, y, size, DARKGRAY);
        y += rowH;
    }
}

void DrawApp(const App& app) {
    const int W = cfg::SCREEN_W, H = cfg::SCREEN_H;
    const Color ink = { 50, 50, 60, 255 };
    const Color sky = { 180, 215, 240, 255 };
    switch (app.screen) {
        case Screen::MainMenu:
            ClearBackground(sky);
            DrawCentered("MOUNTAIN IDIOTS", 90, 72, ink);
            DrawCentered("a co-op climbing game for two idiots on a chain", 175, 24, DARKGRAY);
            DrawMenuItems(app.mainMenu, W);
            DrawHelp("Click or Enter: choose     Up/down, W/S or scroll: move");
            break;
        case Screen::LevelSelect:
            ClearBackground(sky);
            DrawCentered("LEVELS", 90, 64, ink);
            DrawCentered("Choose a level", 170, 28, DARKGRAY);
            if (app.levelSelect.items.size() <= 1) DrawCentered("No levels found in levels/", 200, 22, MAROON);
            DrawMenuItems(app.levelSelect, W);
            DrawHelp("Click or Enter: play     Esc: back");
            break;
        case Screen::CharacterSelect:
            DrawCharacterSelect(app);
            break;
        case Screen::Settings:
            ClearBackground(sky);
            DrawCentered("SETTINGS", 90, 64, ink);
            DrawCentered("Click a setting to turn it on or off", 170, 24, DARKGRAY);
            DrawMenuItems(app.settingsMenu, W);
            DrawHelp("Click or Enter: change     Esc: back");
            break;
        case Screen::Controls:
            if (app.controlsReturn == Screen::Paused) {
                DrawGame(app.game);
                DrawRectangle(0, 0, W, H, Fade(sky, 0.92f));
            } else {
                ClearBackground(sky);
            }
            DrawControlsTable();
            DrawMenuItems(app.controls, W);
            DrawHelp("Click or Enter: back     Esc: back");
            break;
        case Screen::Playing:
            DrawGame(app.game);
            break;
        case Screen::Paused:
            DrawGame(app.game);
            DrawRectangle(0, 0, W, H, Fade((Color){ 180, 215, 240, 255 }, 0.85f));
            DrawCentered("PAUSED", 110, 64, ink);
            DrawMenuItems(app.pause, W);
            DrawHelp("Esc or P: resume     Click or Enter: choose");
            break;
        case Screen::Won:
            DrawGame(app.game);  // the HUD shows "You made it!" and the time
            DrawMenuItems(app.won, W);
            DrawHelp("Click or Enter: choose     Esc: level select");
            break;
        case Screen::JoinSetup: {
            ClearBackground(sky);
            DrawCentered("JOIN A GAME", 90, 64, ink);
            DrawCentered("The other player picks \"Host game\". Type their address:", 175, 24, DARKGRAY);
            DrawCentered("same computer: 127.0.0.1     another computer: its IP, e.g. 192.168.1.20", 205, 20, GRAY);
            Rectangle box = { W * 0.5f - 220.0f, 260.0f, 440.0f, 60.0f };
            DrawRectangleRounded(box, 0.2f, 6, Fade(WHITE, 0.85f));
            DrawRectangleRoundedLinesEx(box, 0.2f, 6, 3.0f, ink);
            bool caret = fmodf((float)GetTime(), 1.0f) < 0.5f;
            std::string shown = app.joinAddress + (caret ? "_" : " ");
            DrawCentered(shown.c_str(), 274, 34, ink);
            DrawMenuItems(app.joinMenu, W);
            DrawHelp("Type the address, Enter: connect     Esc: back     You will be player 2");
            break;
        }
        case Screen::Joined:
            if (NetClientCanDraw(app.net)) {
                DrawGame(app.game);
            } else {
                ClearBackground(sky);
                DrawCentered("JOINING", 220, 64, ink);
                DrawCentered(app.net.status.c_str(), 310, 26, DARKGRAY);
                DrawHelp("You are player 2: WASD or the arrows (or a gamepad)     Esc: leave");
            }
            break;
    }
    DrawNetStatus(app.net);
    if (CursorVisible(app)) DrawPixelCursor();
}
