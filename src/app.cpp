#include "app.h"
#include "story.h"
#include "font.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <sstream>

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
static const char* EXPED      = "expeditions";
static const char* NEXTJOB    = "nextjob";
static const char* JOBS       = "jobs";
static const char* SHOP       = "shop";
static const char* CREW       = "crew";
static const char* CAMP       = "camp";
static const char* CONTINUE   = "continue";
static const char* DIARY      = "diary";

static std::string fs_filename(const std::string& path) { return std::filesystem::path(path).filename().string(); }

static void DrawMenuBackdrop();  // defined with the expedition screens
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
             { { EXPED, "Expeditions" }, { LEVELS, "Free play" },
               hosting ? MenuItem{ STOPHOST, "Stop hosting" } : MenuItem{ HOST, "Host game (online)" },
               { JOIN, "Join game (online)" },
               { SETTINGS, "Settings" }, { CONTROLS, "Controls" }, { QUIT, "Quit game" } });
    app.mainMenu.top = 196;  // seven buttons: start under the subtitle
}

// ------------------------------------------------------------ Idiot Expeditions
static void SaveNow(const App& app) {
    if (!app.savePath.empty()) SaveCareer(app.career, app.savePath.c_str());
}

// Every levelN.txt is a job; its @ lines say who wants what and what it pays.
static void LoadJobs(App& app) {
    app.jobs.clear();
    for (const MenuItem& it : FindLevels(app.levelsDir.c_str())) {
        if (it.label.rfind("Level ", 0) != 0) continue;  // test levels aren't jobs
        Level l;
        LoadLevel(l, it.value.c_str());
        JobInfo j;
        j.path = it.value;
        j.file = fs_filename(it.value);
        j.number = std::atoi(it.label.c_str() + 6);
        j.job = l.job; j.client = l.client; j.quote = l.quote; j.cargo = l.cargo; j.pay = l.pay; j.starsNeeded = l.starsNeeded;
        for (int r = 0; r < 3; r++) j.review[r] = l.review[r];
        j.parTime = l.parTime; j.gemsTotal = (int)l.gems.size();
        app.jobs.push_back(j);
    }
}

static int BestStars(const App& app, int job) {
    auto it = app.career.stars.find(app.jobs[job].file);
    return it == app.career.stars.end() ? 0 : it->second;
}

static bool Unlocked(const App& app, int job) { return JobUnlocked(app.career, app.jobs[job].starsNeeded); }

// The job to suggest: the first unlocked one without all 3 stars (else the last unlocked).
static int NextJobIndex(const App& app) {
    int last = -1;
    for (int i = 0; i < (int)app.jobs.size(); i++) {
        if (!Unlocked(app, i)) continue;
        last = i;
        if (BestStars(app, i) < 3) return i;
    }
    return last;
}

static std::string JobLabel(const App& app, int i) {
    const JobInfo& j = app.jobs[i];
    std::string n = "Level " + std::to_string(j.number);
    // Short, so it fits on the button; stars and what's needed are in the side panel.
    if (!Unlocked(app, i)) return n + " - locked";
    return n + "   $" + std::to_string(j.pay);
}

static void ShowBaseCamp(App& app) {
    app.expedition = true;
    LoadJobs(app);
    std::vector<MenuItem> items;
    int next = NextJobIndex(app);
    if (next >= 0) items.push_back({ NEXTJOB, "Next job: Level " + std::to_string(app.jobs[next].number) });
    items.insert(items.end(), { { JOBS, "Job board" }, { SHOP, "Shop" }, { CREW, "Crew" }, { DIARY, "Diary" },
                                { MAIN, "Main menu" } });
    ShowMenu(app, app.baseCamp, Screen::BaseCamp, items);
    app.baseCamp.layoutW = cfg::SCREEN_W - 380;  // notice board on the right
}

static void ShowJobs(App& app, int select = -1) {
    std::vector<MenuItem> items;
    for (int i = 0; i < (int)app.jobs.size(); i++) items.push_back({ "job:" + std::to_string(i), JobLabel(app, i) });
    items.push_back({ BACK, "Back" });
    ShowMenu(app, app.jobsMenu, Screen::Jobs, items);
    app.jobsMenu.top = 180;
    app.jobsMenu.layoutW = cfg::SCREEN_W - 380;  // side panel on the right
    if (select >= 0) app.jobsMenu.selected = select;
}

static std::vector<MenuItem> ShopItems(const App&) {
    std::vector<MenuItem> items;
    for (int i = 0; i < GEAR_COUNT; i++) {
        // Just the name: level and price are in the side panel (keeps every button the same).
        items.push_back({ "gear:" + std::to_string(i), GearInfoFor(i).name });
    }
    items.push_back({ BACK, "Back" });
    return items;
}

static std::vector<MenuItem> CrewItems(const App& app) {
    std::vector<MenuItem> items;
    for (int i = 0; i < SKIN_COUNT; i++) {
        std::string label = std::string(SkinName(i)) + (app.career.hired[i] ? " - hired" : " - $" + std::to_string(HireCost(i)));
        items.push_back({ "hire:" + std::to_string(i), label });
    }
    items.push_back({ BACK, "Back" });
    return items;
}

static void ShowShop(App& app) { ShowMenu(app, app.shopMenu, Screen::Shop, ShopItems(app)); app.shopMenu.top = 180; app.shopMenu.layoutW = cfg::SCREEN_W - 380; }
static void ShowCrew(App& app) { ShowMenu(app, app.crewMenu, Screen::Crew, CrewItems(app)); app.crewMenu.top = 180; app.crewMenu.layoutW = cfg::SCREEN_W - 380; }

static int IndexAfter(const std::string& value, const char* prefix) {
    return value.rfind(prefix, 0) == 0 ? std::atoi(value.c_str() + std::strlen(prefix)) : -1;
}

// Network co-op (Bastian) ------------------------------------------------------

static const char* GAME_PREFIX = "game:";  // join menu: "game:<ip>:<port>" for a game found on the network

// Join menu: the games found on the network first, then Connect (typed address) and Back.
// Rebuilt as games come and go; the selected button stays selected.
static void RefreshJoinMenu(App& app) {
    std::string selected = app.joinMenu.items.empty() ? "" : app.joinMenu.items[app.joinMenu.selected].value;
    std::vector<MenuItem> items;
    for (const NetFoundGame& g : app.discovery.games) {
        std::string name = g.name.size() > 14 ? g.name.substr(0, 14) : g.name;
        std::string label = g.sameVersion ? name + " (" + std::to_string(g.players) + "/4)" : name + " (rebuild)";
        items.push_back({ GAME_PREFIX + g.ip + ":" + std::to_string(g.port), label });
    }
    items.push_back({ CONNECT, "Connect" });
    items.push_back({ BACK, "Back" });
    app.joinMenu.items = items;
    app.joinMenu.selected = 0;
    for (int i = 0; i < (int)items.size(); i++)
        if (items[i].value == selected) app.joinMenu.selected = i;
}

static void ShowJoinSetup(App& app) {
    ShowMenu(app, app.joinMenu, Screen::JoinSetup, {});
    app.joinMenu.top = 380;  // under the address field
    NetDiscoveryStart(app.discovery);
    RefreshJoinMenu(app);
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
    app.game.remotePlayers = 0;
}

void StartJoining(App& app, const std::string& address) {
    if (app.net.role == NetRole::Host) StopHosting(app);
    NetDiscoveryStop(app.discovery);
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
             { HINTS, std::string("Show controls: ") + OnOff(s.showControls) },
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
    GiveFreeSkins(app.game);  // players 3 and 4 (Bastian): looks nobody picked
    if (app.expedition) {
        // The company's gear: both players get it, then reset so the backpack's farts count.
        app.game.p1.gear = app.game.p2.gear = GearFor(app.career);
        ResetGame(app.game);
    }
    StartVan(app.game.van, app.game.mountain.level.start);  // dropped off at the start (Bastian)
    app.screen = Screen::Playing;
}

static bool SkinAllowed(const App& app, int skin) { return !app.expedition || app.career.hired[skin]; }

// Next/previous look for a player, skipping the one the other player has
// (and, on an expedition, anyone the company hasn't hired).
static void CycleSkin(App& app, int player, int dir) {
    int other = app.skins[1 - player];
    int s = app.skins[player];
    for (int tries = 0; tries < SKIN_COUNT; tries++) {
        s = (s + dir + SKIN_COUNT) % SKIN_COUNT;
        if (s != other && SkinAllowed(app, s)) break;
    }
    app.skins[player] = s;
}

static void ShowCharacterSelect(App& app, const std::string& level) {
    app.pendingLevel = level;
    app.ready[0] = app.ready[1] = false;
    // On an expedition, swap out anyone who isn't hired (Rudy and Bo always are).
    if (!SkinAllowed(app, app.skins[0])) app.skins[0] = app.skins[1] == SKIN_RUDY ? SKIN_BO : SKIN_RUDY;
    if (!SkinAllowed(app, app.skins[1]) || app.skins[1] == app.skins[0]) app.skins[1] = app.skins[0] == SKIN_BO ? SKIN_RUDY : SKIN_BO;
    app.screen = Screen::CharacterSelect;
}

static void StartJob(App& app, int job) {
    app.currentJob = job;
    ShowCharacterSelect(app, app.jobs[job].path);
}

float PaydayDuration() { return PAYDAY_LINE_TIME * 6.0f; }  // 5 lines + total
bool PaydayDone(const App& app) { return app.paydayTime >= PaydayDuration(); }

// The job right after the current one, if it's unlocked; else the suggested next job.
static int PaydayNextJob(const App& app) {
    int after = app.currentJob + 1;
    if (after < (int)app.jobs.size() && Unlocked(app, after)) return after;
    int next = NextJobIndex(app);
    return next != app.currentJob ? next : -1;
}

// The job level files in job order, for the story's act progress.
static std::vector<std::string> JobFiles(const App& app) {
    std::vector<std::string> files;
    for (const JobInfo& j : app.jobs) files.push_back(j.file);
    return files;
}

static int Summits(const App& app) {
    int n = 0;
    for (int i = 0; i < (int)app.jobs.size(); i++) n += BestStars(app, i) > 0;
    return n;
}

static void ShowPayday(App& app);

static void DoPaydayChoice(App& app, const std::string& v) {
    if (v == NEXTJOB) { int next = PaydayNextJob(app); app.currentJob = next; StartLevel(app, app.jobs[next].path); }
    else if (v == AGAIN) StartLevel(app, app.levelPath);
    else if (v == CAMP) ShowBaseCamp(app);
}

static void ShowIntro(App& app, int page) {
    app.introPage = page;
    bool last = page + 1 >= IntroPageCount();
    ShowMenu(app, app.introMenu, Screen::Intro, { { CONTINUE, last ? "Let's go!" : "Next" } });
    app.introMenu.top = 616;
}

static void ShowDiary(App& app) {
    std::vector<MenuItem> items;
    int i = 0;
    for (const DiaryEntry& e : Diary(app.career, ActsFinished(app.career, JobFiles(app)), Summits(app)))
        items.push_back({ "entry:" + std::to_string(i++), e.title });
    items.push_back({ BACK, "Back" });
    ShowMenu(app, app.diaryMenu, Screen::Diary, items);
    app.diaryMenu.top = 180;
    app.diaryMenu.layoutW = cfg::SCREEN_W - 380;  // the page on the right
}

static void ShowPayday(App& app) {
    const Mountain& m = app.game.mountain;
    JobResult r;
    r.time = m.time; r.gems = m.gemsCollected; r.gemsTotal = m.gemsTotal; r.respawns = m.respawns;
    r.pay = m.level.pay; r.parTime = m.level.parTime;
    const std::string file = app.currentJob >= 0 ? app.jobs[app.currentJob].file : "";
    app.paydayPrevStars = app.currentJob >= 0 ? BestStars(app, app.currentJob) : 0;
    r.previousStars = app.paydayPrevStars;
    app.payday = ComputePayout(r, app.career.gear[GEAR_HELMET]);
    app.career.money += app.payday.total;
    if (!file.empty()) RecordStars(app.career, file, app.payday.stars);
    SaveNow(app);
    std::vector<MenuItem> items;
    if (PaydayNextJob(app) >= 0) items.push_back({ NEXTJOB, "Next job" });
    items.push_back({ AGAIN, "Play again" });
    items.push_back({ CAMP, "Base camp" });
    ShowMenu(app, app.paydayMenu, Screen::Payday, items);
    app.paydayMenu.top = 520;
    app.paydayMenu.onDark = true;
    app.paydayTime = 0.0f;
    app.game.mountain.won = false;  // payday replaces the "You made it!" overlay
}

// Character select layout: two panels, player 1 left, player 2 right.
static float PanelCenterX(int player) { return cfg::SCREEN_W * 0.5f + (player == 0 ? -300.0f : 300.0f); }

Rectangle CharSelectArrowRect(int player, int dir) {
    float cx = PanelCenterX(player) + dir * 150.0f;
    return { cx - 28.0f, 250.0f, 56.0f, 70.0f };
}

Rectangle CharSelectReadyRect(int player) {
    return { PanelCenterX(player) - 111.0f, 500.0f, 222.0f, 48.0f };  // inside the paper, under the key help
}

static void ShowLevelSelect(App& app) {
    InitMenu(app.levelSelect, app.levelsDir.c_str());  // rescan: new level files show up
    for (int i = 0; i < (int)app.levelSelect.items.size(); i++)
        if (app.levelSelect.items[i].value == app.levelPath) app.levelSelect.selected = i;
    app.levelSelect.items.push_back({ BACK, "Back" });
    app.levelSelect.top = 196;  // room for 8 buttons above the help line (more scroll)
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
             { { RESUME, "Resume" }, { CHECKPOINT, "Last checkpoint" }, { RESTART, "Restart level" },
               { CONTROLS, "Controls" },
               app.expedition ? MenuItem{ CAMP, "Base camp" } : MenuItem{ LEVELS, "Level select" },
               { MAIN, "Main menu" } });
}

static void ShowWon(App& app) {
    app.won.items = { { AGAIN, "Play again" } };
    if (!NextLevelPath(app).empty()) app.won.items.insert(app.won.items.begin(), { NEXT, "Next level" });
    app.won.items.push_back({ LEVELS, "Level select" });
    app.won.selected = 0;
    app.won.scroll = 0;
    app.screen = Screen::Won;
}

void InitApp(App& app, const char* levelsDir, const char* savePath) {
    app.levelsDir = levelsDir;
    app.savePath = savePath ? savePath : "";
    if (app.savePath.empty()) app.career = Career{};
    else LoadCareer(app.career, app.savePath.c_str());
    app.expedition = false;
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
        case Screen::BaseCamp:    return &app.baseCamp;
        case Screen::Jobs:        return &app.jobsMenu;
        case Screen::Shop:        return &app.shopMenu;
        case Screen::Crew:        return &app.crewMenu;
        case Screen::Payday:      return &app.paydayMenu;
        case Screen::Postcard:    return &app.postcardMenu;
        case Screen::Intro:       return &app.introMenu;
        case Screen::Diary:       return &app.diaryMenu;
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

// ------------------------------------------------------------ grids (Job board, Shop)
// The things to pick lie in a grid (notes on the board, gear on the shelf); the last menu
// item is Back, a normal button under the grid. Arrows / A-D move, Enter or a click picks.
struct Grid {
    int cols;
    Rectangle first;     // the first cell
    float stepX, stepY;  // from one cell to the next
    Rectangle back;      // the Back button
};

static const Grid JOBS_GRID = { 4, { 68, 182, 168, 120 }, 192, 136, { 200, 612, 480, 48 } };
static const Grid SHOP_GRID = { 5, { 60, 214, 152, 240 }, 152, 0, { 200, 612, 480, 48 } };

static Rectangle GridCell(const Grid& g, int i) {
    return { g.first.x + (i % g.cols) * g.stepX, g.first.y + (i / g.cols) * g.stepY, g.first.width, g.first.height };
}

static std::string PickFromGrid(Menu& m, const Grid& g, const AppInput& in) {
    int n = (int)m.items.size() - 1;  // cells; index n is Back
    if (n < 0) return "";
    int& sel = m.selected;
    bool left = in.p1Left || in.p2Left, right = in.p1Right || in.p2Right;
    if (sel < n) {
        if (left && sel % g.cols > 0) sel--;
        if (right && sel % g.cols < g.cols - 1 && sel + 1 < n) sel++;
        if (in.up && sel >= g.cols) sel -= g.cols;
        else if (in.down) sel = sel + g.cols < n ? sel + g.cols : n;
    } else if (in.up && n > 0) {
        sel = ((n - 1) / g.cols) * g.cols;  // first note in the last row
    }
    if (in.mouseMoved || in.clicked) {
        for (int i = 0; i <= n; i++) {
            Rectangle r = i < n ? GridCell(g, i) : g.back;
            if (!CheckCollisionPointRec(in.mouse, r)) continue;
            sel = i;
            if (in.clicked) return m.items[i].value;
        }
    }
    return in.confirm ? m.items[sel].value : "";
}

static void StepScreens(App& app, const AppInput& in, float frameTime);

void StepApp(App& app, const AppInput& in, float frameTime) {
    bool hosting = app.net.role == NetRole::Host;
    if (hosting) NetHostPoll(app.net, app.game, frameTime);  // the joined players' input, before the game step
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
            if (v == EXPED) { if (app.career.introSeen) ShowBaseCamp(app); else ShowIntro(app, 0); }
            else if (v == LEVELS) { app.expedition = false; ShowLevelSelect(app); }
            else if (v == HOST) { app.expedition = false; if (StartHosting(app)) ShowLevelSelect(app); else ShowMainMenu(app); }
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
            if (in.back) { if (app.expedition) ShowJobs(app, app.currentJob); else ShowLevelSelect(app); break; }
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
            if (in.back) { NetDiscoveryStop(app.discovery); ShowMainMenu(app); break; }
            bool hadGames = !app.discovery.games.empty();
            NetDiscoveryUpdate(app.discovery, frameTime);
            RefreshJoinMenu(app);
            if (!hadGames && !app.discovery.games.empty()) app.joinMenu.selected = 0;  // the first game found: Enter joins it
            for (char c : in.typed) {  // an address: letters, digits, dots, colon, dash
                bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                          c == '.' || c == ':' || c == '-';
                if (ok && app.joinAddress.size() < 40) app.joinAddress += c;
            }
            if (in.backspace && !app.joinAddress.empty()) app.joinAddress.pop_back();
            // Up/down (arrow keys: W/S are letters here) + Enter, or the mouse.
            bool typing = !in.typed.empty();
            int pick = StepMenu(app.joinMenu, in.up && !typing, in.down && !typing, in.confirm && !typing);
            if (pick < 0) pick = StepMenuMouse(app.joinMenu, in.mouse, in.mouseMoved, in.clicked, in.wheel, cfg::SCREEN_W);
            std::string v = pick >= 0 ? app.joinMenu.items[pick].value : "";
            if (v == BACK) { NetDiscoveryStop(app.discovery); ShowMainMenu(app); }
            else if (v == CONNECT && !app.joinAddress.empty()) StartJoining(app, app.joinAddress);
            else if (v.rfind(GAME_PREFIX, 0) == 0) StartJoining(app, v.substr(5));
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
            if (in.menuKey) { if (app.expedition) ShowBaseCamp(app); else ShowLevelSelect(app); break; }
            UpdateGame(app.game, frameTime);
            if (app.game.mountain.won) { if (app.expedition) ShowPayday(app); else ShowWon(app); }
            break;
        case Screen::Paused: {
            if (in.back) { app.screen = Screen::Playing; break; }
            std::string v = PickFromMenu(app.pause, in);
            if (v == RESUME) app.screen = Screen::Playing;
            else if (v == CHECKPOINT) { ResetGame(app.game); app.screen = Screen::Playing; }
            else if (v == RESTART) StartLevel(app, app.levelPath);
            else if (v == CONTROLS) ShowControls(app, Screen::Paused);
            else if (v == LEVELS) ShowLevelSelect(app);
            else if (v == CAMP) ShowBaseCamp(app);
            else if (v == MAIN) ShowMainMenu(app);
            break;
        }
        case Screen::BaseCamp: {
            if (in.back) { ShowMainMenu(app); break; }
            std::string v = PickFromMenu(app.baseCamp, in);
            if (v == NEXTJOB) StartJob(app, NextJobIndex(app));
            else if (v == JOBS) ShowJobs(app, NextJobIndex(app));
            else if (v == SHOP) ShowShop(app);
            else if (v == CREW) ShowCrew(app);
            else if (v == DIARY) ShowDiary(app);
            else if (v == MAIN) ShowMainMenu(app);
            break;
        }
        case Screen::Intro: {
            std::string v = in.back ? std::string(CONTINUE) : PickFromMenu(app.introMenu, in);
            if (v.empty()) break;
            if (!in.back && app.introPage + 1 < IntroPageCount()) { ShowIntro(app, app.introPage + 1); break; }
            app.career.introSeen = true;  // Esc skips the rest
            SaveNow(app);
            ShowBaseCamp(app);
            break;
        }
        case Screen::Diary: {
            if (in.back) { ShowBaseCamp(app); break; }
            std::string v = PickFromMenu(app.diaryMenu, in);
            if (v == BACK) ShowBaseCamp(app);
            break;
        }
        case Screen::Jobs: {
            if (in.back) { ShowBaseCamp(app); break; }
            std::string v = PickFromGrid(app.jobsMenu, JOBS_GRID, in);
            int job = IndexAfter(v, "job:");
            if (job >= 0 && Unlocked(app, job)) StartJob(app, job);
            else if (v == BACK) ShowBaseCamp(app);
            break;
        }
        case Screen::Shop: {
            if (in.back) { ShowBaseCamp(app); break; }
            std::string v = PickFromGrid(app.shopMenu, SHOP_GRID, in);
            int item = IndexAfter(v, "gear:");
            if (item >= 0 && BuyGear(app.career, item)) {
                SaveNow(app);
                int sel = app.shopMenu.selected;
                app.shopMenu.items = ShopItems(app);  // new level and price
                app.shopMenu.selected = sel;
            } else if (v == BACK) ShowBaseCamp(app);
            break;
        }
        case Screen::Crew: {
            if (in.back) { ShowBaseCamp(app); break; }
            std::string v = PickFromMenu(app.crewMenu, in);
            int skin = IndexAfter(v, "hire:");
            if (skin >= 0 && Hire(app.career, skin)) {
                SaveNow(app);
                int sel = app.crewMenu.selected;
                app.crewMenu.items = CrewItems(app);
                app.crewMenu.selected = sel;
            } else if (v == BACK) ShowBaseCamp(app);
            break;
        }
        case Screen::Payday: {
            app.paydayTime += frameTime;
            if (!PaydayDone(app) && (in.confirm || in.clicked)) {  // first press skips the count-up
                app.paydayTime = PaydayDuration();
                break;
            }
            std::string v = in.back ? std::string(CAMP) : PickFromMenu(app.paydayMenu, in);
            if (v.empty()) break;
            int act = PostcardDue(app.career, ActsFinished(app.career, JobFiles(app)));
            if (act > 0) {  // a finished act: its postcard first, then carry on
                app.postcardAct = act;
                app.postcardThen = v;
                ShowMenu(app, app.postcardMenu, Screen::Postcard, { { CONTINUE, "Continue" } });
                app.postcardMenu.top = 610;
                break;
            }
            DoPaydayChoice(app, v);
            break;
        }
        case Screen::Postcard: {
            std::string v = in.back ? std::string(CONTINUE) : PickFromMenu(app.postcardMenu, in);
            if (v != CONTINUE) break;
            app.career.postcardsSeen = std::max(app.career.postcardsSeen, app.postcardAct);
            SaveNow(app);
            DoPaydayChoice(app, app.postcardThen);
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
    DrawUI(text, (cfg::SCREEN_W - MeasureUI(text, size)) / 2, y, size, color);
}

static void DrawHelp(const char* text, Color color = { 60, 60, 70, 255 }) {
    DrawCentered(text, cfg::SCREEN_H - 50, 20, color);
}

static void DrawCharacterSelect(const App& app) {
    const Color ink = { 50, 50, 60, 255 };
    const Color pc[2] = { { 220, 70, 60, 255 }, { 60, 120, 220, 255 } };
    const char* who[2] = { "Player 1", "Player 2" };
    const char* keys[2][2] = { { "A / D: choose", "W: ready" }, { "Left / Right: choose", "Up: ready" } };
    DrawMenuBackdrop();
    DrawCentered("CHOOSE YOUR IDIOT", 60, 56, ink);
    Vector2 mouse = GetMousePosition();
    for (int p = 0; p < 2; p++) {
        float cx = PanelCenterX(p);
        Rectangle panel = { cx - 200.0f, 140.0f, 400.0f, 440.0f };
        if (Sprites().loaded) DrawPaperPanel(panel);
        else DrawRectangleRounded(panel, 0.08f, 8, Fade(WHITE, app.ready[p] ? 0.75f : 0.45f));
        if (app.ready[p]) DrawRectangleRoundedLinesEx(panel, 0.08f, 8, 4.0f, pc[p]);
        int tw = MeasureUI(who[p], 30);
        DrawUI(who[p], (int)(cx - tw / 2), 155, 30, pc[p]);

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
        DrawUI(name, (int)(cx - MeasureUI(name, 36) / 2), 390, 36, ink);

        if (!app.ready[p]) {
            for (int dir = -1; dir <= 1; dir += 2) {
                Rectangle a = CharSelectArrowRect(p, dir);
                bool hover = CheckCollisionPointRec(mouse, a);
                const char* arrow = dir < 0 ? "<" : ">";
                if (Sprites().loaded) {
                    DrawWoodButton({ a.x, a.y + a.height / 2 - 24, a.width, 48 }, hover);
                    DrawUI(arrow, (int)(a.x + a.width / 2 - MeasureUI(arrow, 36) / 2), (int)(a.y + a.height / 2 - 18), 36, UI_CREAM);
                } else {
                    DrawRectangleRounded(a, 0.3f, 6, Fade(WHITE, hover ? 0.9f : 0.5f));
                    DrawUI(arrow, (int)(a.x + a.width / 2 - MeasureUI(arrow, 44) / 2), (int)a.y + 14, 44, ink);
                }
            }
        }
        Rectangle r = CharSelectReadyRect(p);
        bool hover = CheckCollisionPointRec(mouse, r);
        const char* label = app.ready[p] ? "READY!" : "Ready?";
        if (Sprites().loaded) {
            DrawWoodButton({ r.x, r.y + r.height / 2 - 24, r.width, 48 }, hover || app.ready[p]);
            DrawUI(label, (int)(r.x + r.width / 2 - MeasureUI(label, 36) / 2), (int)(r.y + r.height / 2 - 18), 36,
                   app.ready[p] ? Color{ 255, 248, 214, 255 } : UI_CREAM);
        } else {
            DrawRectangleRounded(r, 0.3f, 6, app.ready[p] ? pc[p] : Fade(WHITE, hover ? 0.9f : 0.6f));
            DrawUI(label, (int)(r.x + r.width / 2 - MeasureUI(label, 30) / 2), (int)r.y + 11, 30, app.ready[p] ? WHITE : ink);
        }
        for (int l = 0; l < 2; l++)
            DrawUI(keys[p][l], (int)(cx - MeasureUI(keys[p][l], 18) / 2), 436 + l * UILineHeight(18), 18, DARKGRAY);
    }
    DrawHelp("Both ready (or Enter): start     Esc: back to levels");
}

// ------------------------------------------------------------ Idiot Expeditions screens
static const Color INK = { 50, 50, 60, 255 };
static const Color QUOTE = { 140, 90, 60, 255 };  // the client's own words

// Menu backdrop: the same sky, mountains, clouds and birds as the levels (day theme),
// slowly scrolling, so menus and levels look like one game.
static void DrawMenuBackdrop() {
    static Mountain scenery;
    static bool ready = false;
    if (!ready) {
        Level l;
        ParseLevel(l, std::string(32, '.') + "\n" + std::string(15, '.') + "S" + std::string(16, '.') + "\n" + std::string(32, '#'));
        l.height = 18;  // pretend it's a bit taller so the mountains sit low like in a level
        l.tiles.assign((size_t)l.width * l.height, '.');
        InitMountainFromLevel(scenery, l, cfg::SCREEN_W, cfg::SCREEN_H);
        ready = true;
    }
    scenery.cam.target = { (float)GetTime() * 25.0f, scenery.level.height * TILE - cfg::SCREEN_H * 0.4f };
    DrawMountainBackground(scenery);
}
static const Color PANEL = { 255, 255, 255, 150 };

// Scaled pixel art without going through ART_SCALE (UI icons are drawn bigger).
static void DrawIcon(Texture2D t, float x, float y, float scale, Color tint = WHITE) {
    if (t.id == 0) return;
    DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { x, y, t.width * scale, t.height * scale }, { 0, 0 }, 0, tint);
}

static void DrawStars(int earned, float x, float y, float scale) {
    const SpriteSet& art = Sprites();
    for (int i = 0; i < 3; i++) {
        if (art.loaded) DrawIcon(art.star[i < earned ? 1 : 0], x + i * 13 * scale, y, scale);
        else DrawUI(i < earned ? "*" : "-", (int)(x + i * 13 * scale), (int)y, (int)(12 * scale), INK);
    }
}

// Company money and stars, always in the top-right corner.
static void DrawWallet(const App& app, Color ink = { 50, 50, 60, 255 }) {
    const SpriteSet& art = Sprites();
    const char* money = TextFormat("$%d", app.career.money);
    const char* stars = TextFormat("%d", TotalStars(app.career));
    int mw = MeasureUI(money, 32), sw = MeasureUI(stars, 32);
    int x = cfg::SCREEN_W - 30 - mw;
    DrawUI(money, x, 24, 32, ink);
    if (art.loaded) DrawIcon(art.coin, x - 34.0f, 26.0f, 2.5f);
    int sx = x - 60 - sw;
    DrawUI(stars, sx, 24, 32, ink);
    if (art.loaded) DrawIcon(art.star[1], sx - 34.0f, 26.0f, 2.5f);
}

// Simple word wrap inside a box. Returns how far down it went (so the next line can follow).
static int DrawWrapped(const std::string& text, int x, int y, int width, int size, Color color) {
    const int y0 = y;
    std::string line, word;
    std::istringstream in(text);
    while (in >> word) {
        std::string tryLine = line.empty() ? word : line + " " + word;
        if (MeasureUI(tryLine.c_str(), size) > width && !line.empty()) {
            DrawUI(line.c_str(), x, y, size, color);
            y += UILineHeight(size);
            line = word;
        } else {
            line = tryLine;
        }
    }
    if (!line.empty()) { DrawUI(line.c_str(), x, y, size, color); y += UILineHeight(size); }
    return y - y0;
}

static const Rectangle SIDE_PANEL = { 880, 170, 370, 430 };

static void DrawBaseCamp(const App& app) {
    DrawMenuBackdrop();
    DrawWallet(app);
    DrawCentered("IDIOT EXPEDITIONS", 56, 60, INK);
    DrawCentered("Base Camp - the world's worst mountain guides", 128, 24, DARKGRAY);
    if (Sprites().loaded) {
        Texture2D cabin = Sprites().cabin;
        DrawIcon(cabin, 36.0f, cfg::SCREEN_H - 40.0f - cabin.height * 6.0f, 6.0f);  // bottom left, clear of the menu
    }
    DrawMenuItems(app.baseCamp, cfg::SCREEN_W);
    // The notice board: one note that changes as the story moves on.
    Rectangle p = SIDE_PANEL;
    if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
    int x = (int)p.x + 36, y = (int)p.y + 34, w = (int)p.width - 72;
    DrawUI("Notice board", x, y, 36, INK); y += UILineHeight(36) + 10;
    DrawWrapped(StoryNote(ActsFinished(app.career, JobFiles(app)), Summits(app)), x, y, w, 20, INK);
    DrawHelp("Click or Enter: choose     Esc: main menu");
}

// The Back button under a grid: the same wooden button as in every menu.
static void DrawGridBack(const Menu& m, const Grid& g) {
    bool sel = m.selected == (int)m.items.size() - 1;
    const char* label = "Back";
    if (Sprites().loaded) DrawWoodButton(g.back, sel);
    else DrawRectangleRec(g.back, sel ? Fade(WHITE, 0.8f) : Fade(WHITE, 0.4f));
    int ty = (int)g.back.y + (MENU_BUTTON_H - 6 - UIScale(MENU_TEXT_SIZE) * 9) / 2;
    DrawUI(label, (int)(g.back.x + g.back.width / 2 - MeasureUI(label, MENU_TEXT_SIZE) / 2), ty, MENU_TEXT_SIZE,
           sel ? Color{ 255, 248, 214, 255 } : UI_CREAM);
}

static const Color MARK_GOLD = { 246, 196, 83, 255 };  // selection marker

// Job board: every job is a note pinned on a cork board (what, pay, stars; locked ones grey).
static void DrawJobNotes(const App& app) {
    const SpriteSet& art = Sprites();
    Rectangle board = { 40, 150, 800, 448 };
    if (art.loaded) Draw9Slice(art.corkBoard, board, 7, 3.0f);
    else DrawRectangleRec(board, { 197, 143, 90, 255 });
    for (int i = 0; i < (int)app.jobs.size() && i < (int)app.jobsMenu.items.size() - 1; i++) {
        const JobInfo& j = app.jobs[i];
        Rectangle r = GridCell(JOBS_GRID, i);
        bool open = Unlocked(app, i), sel = i == app.jobsMenu.selected;
        if (art.loaded) DrawIcon(open ? art.note : art.noteLocked, r.x, r.y, 3.0f);
        else DrawRectangleRec(r, open ? Color{ 241, 223, 184, 255 } : Color{ 214, 203, 179, 255 });
        if (sel) DrawRectangleLinesEx({ r.x - 3, r.y + 6, r.width + 6, r.height - 3 }, 3, MARK_GOLD);  // chosen: golden edge
        int x = (int)r.x + 18, y = (int)r.y + 22;
        DrawUI(TextFormat("Level %d", j.number), x, y, 20, INK);
        Cargo c = CargoKind(j.cargo);
        if (open && art.loaded && c != Cargo::None)
            DrawIcon(art.cargo[(int)c - 1], r.x + r.width - 60, r.y + 46, 3.0f);  // what you carry
        if (!open) {
            DrawUI("LOCKED", x, y + 34, 36, MAROON);
            DrawUI(TextFormat("%d stars", j.starsNeeded), x, y + 74, 18, DARKGRAY);
            continue;
        }
        DrawUI(TextFormat("$%d", j.pay), x, y + 34, 36, INK);
        int best = BestStars(app, i);
        for (int k = 0; k < 3; k++) {
            float sx = r.x + 18 + k * 28, sy = r.y + 86;
            if (art.loaded) DrawIcon(art.star[k < best ? 1 : 0], sx, sy, 2.0f);
            else DrawUI(k < best ? "*" : "-", (int)sx, (int)sy, 18, INK);
        }
    }
    DrawGridBack(app.jobsMenu, JOBS_GRID);
}

// Shop: Gary the goat's gear shop - a wooden wall, the gear on a shelf with price tags.
static void DrawShopShelf(const App& app) {
    const SpriteSet& art = Sprites();
    if (art.loaded) {
        for (int y = 0; y < cfg::SCREEN_H; y += 48)
            for (int x = 0; x < cfg::SCREEN_W; x += 48) DrawIcon(art.wallWood, (float)x, (float)y, 3.0f);
    } else {
        ClearBackground({ 122, 74, 44, 255 });
    }
    DrawWallet(app, UI_CREAM);
    DrawUI("SHOP", 40, 60, 56, UI_CREAM);
    DrawUI("Gary's gear: both idiots get it", 40, 124, 22, UI_CREAM);
    const float shelfY = 454;
    for (int i = 0; i < GEAR_COUNT; i++) {
        Rectangle c = GridCell(SHOP_GRID, i);
        bool sel = i == app.shopMenu.selected;
        float ix = c.x + 28, iy = shelfY - 96;
        if (sel) {  // the one you look at: a soft light behind it and a marker above
            DrawRectangle((int)c.x + 8, (int)iy - 20, (int)c.width - 16, 116, Fade(UI_CREAM, 0.18f));
            DrawUI("v", (int)(c.x + c.width / 2 - MeasureUI("v", 27) / 2), (int)iy - 64, 27, MARK_GOLD);
        }
        if (art.loaded) DrawIcon(art.gearIcon[i], ix, iy, 6.0f);
        // the price tag hanging under the shelf
        Rectangle tg = { c.x + 40, shelfY + 30, 72, 36 };
        if (art.loaded) DrawIcon(art.tag, tg.x, tg.y, 3.0f); else DrawRectangleRec(tg, UI_CREAM);
        int price = GearPrice(app.career, i);
        const char* t = price == 0 ? "MAX" : TextFormat("$%d", price);
        DrawUI(t, (int)(tg.x + tg.width / 2 - MeasureUI(t, 18) / 2), (int)tg.y + 12, 18,
               price == 0 ? Color{ 40, 140, 60, 255 } : INK);
        for (int k = 0; k < GEAR_MAX_LEVEL; k++)  // level pips under the tag
            DrawRectangle((int)(tg.x + 12 + k * 18), (int)(tg.y + 44), 12, 12,
                          k < app.career.gear[i] ? Color{ 90, 200, 80, 255 } : Color{ 214, 186, 140, 255 });
    }
    if (art.loaded) Draw9Slice(art.shelf, { 44, shelfY, 776, 30 }, 4, 3.0f);
    else DrawRectangle(44, (int)shelfY, 776, 30, { 143, 90, 54, 255 });
    if (art.loaded) DrawIcon(art.goat, 744, 584, 3.0f);  // Gary, who runs the shop
    DrawGridBack(app.shopMenu, SHOP_GRID);
}

static void DrawJobs(const App& app) {
    DrawMenuBackdrop();
    DrawWallet(app);
    DrawUI("JOB BOARD", 40, 60, 56, INK);
    DrawJobNotes(app);
    int i = app.jobsMenu.selected;
    if (i >= 0 && i < (int)app.jobs.size()) {
        const JobInfo& j = app.jobs[i];
        Rectangle p = SIDE_PANEL;
        if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
        int x = (int)p.x + 36, y = (int)p.y + 34, w = (int)p.width - 72;
        DrawUI(TextFormat("Level %d", j.number), x, y, 36, INK); y += UILineHeight(36) + 6;
        y += DrawWrapped(j.client, x, y, w, 20, INK);                                   // who
        if (!j.quote.empty()) y += DrawWrapped("\"" + j.quote + "\"", x, y, w, 20, QUOTE);  // their words
        y += 8;
        y += DrawWrapped(j.job, x, y, w, 20, DARKGRAY) + 8;                              // the job
        DrawUI(TextFormat("Pay: $%d", j.pay), x, y, 20, INK); y += UILineHeight(20);
        DrawUI(TextFormat("Gold time: %s", FormatTime(j.parTime)), x, y, 20, INK); y += UILineHeight(20);
        DrawUI(TextFormat("Gems: %d", j.gemsTotal), x, y, 20, INK); y += UILineHeight(20) + 8;
        if (JobUnlocked(app.career, j.starsNeeded)) {
            auto it = app.career.stars.find(j.file);
            DrawStars(it == app.career.stars.end() ? 0 : it->second, (float)x, (float)y, 3.0f);
            DrawWrapped("summit / all gems / gold time", x, y + 44, w, 18, DARKGRAY);
        } else {
            if (Sprites().loaded) DrawIcon(Sprites().star[1], (float)x, (float)y, 3.0f);
            DrawWrapped(TextFormat("%d/%d stars to unlock", TotalStars(app.career), j.starsNeeded), x + 46, y + 8, w - 46, 20, MAROON);
        }
    }
    DrawHelp("Arrows: pick a note   Click or Enter: take the job   Esc: back");
}

// "before -> after" for the next level of a gear item.
static std::string GearEffect(const Career& c, int item) {
    Career next = c;
    if (next.gear[item] < GEAR_MAX_LEVEL) next.gear[item]++;
    Gear a = GearFor(c), b = GearFor(next);
    bool maxed = c.gear[item] >= GEAR_MAX_LEVEL;
    switch (item) {
        case GEAR_GLOVES:   return maxed ? TextFormat("Stamina lasts %d%%", (int)(100 / a.staminaDrain))
                                         : TextFormat("Stamina lasts %d%% -> %d%%", (int)(100 / a.staminaDrain), (int)(100 / b.staminaDrain));
        case GEAR_BOOTS:    return maxed ? TextFormat("Ice grip %d%%", (int)(a.iceGrip * 100))
                                         : TextFormat("Ice grip %d%% -> %d%%", (int)(a.iceGrip * 100), (int)(b.iceGrip * 100));
        case GEAR_SPRING:   return maxed ? TextFormat("Jump height +%d%%", (int)roundf((a.jump * a.jump - 1) * 100))
                                         : TextFormat("Jump height +%d%% -> +%d%%", (int)roundf((a.jump * a.jump - 1) * 100), (int)roundf((b.jump * b.jump - 1) * 100));
        case GEAR_BACKPACK: return maxed ? TextFormat("Start with %d farts", a.startFarts)
                                         : TextFormat("Start with %d -> %d farts", a.startFarts, b.startFarts);
        default:            return maxed ? TextFormat("Pay +%d%%", (int)roundf(a.payBonus * 100))
                                         : TextFormat("Pay +%d%% -> +%d%%", (int)roundf(a.payBonus * 100), (int)roundf(b.payBonus * 100));
    }
}

static void DrawShop(const App& app) {
    DrawShopShelf(app);
    int i = app.shopMenu.selected;
    if (i >= 0 && i < GEAR_COUNT) {
        const GearInfo& g = GearInfoFor(i);
        Rectangle p = SIDE_PANEL;
        if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
        int x = (int)p.x + 36, y = (int)p.y + 34;
        if (Sprites().loaded) DrawIcon(Sprites().gearIcon[i], (float)x, (float)y, 6.0f);
        // level pips
        for (int k = 0; k < GEAR_MAX_LEVEL; k++) {
            Rectangle pip = { (float)x + 120 + k * 34, (float)y + 30, 26, 26 };
            DrawRectangleRounded(pip, 0.3f, 4, k < app.career.gear[i] ? Color{ 90, 200, 80, 255 } : Color{ 200, 200, 210, 255 });
        }
        y += 110;
        const int w = (int)p.width - 72;
        y += DrawWrapped(g.name, x, y, w, 36, INK) + 8;
        y += DrawWrapped(g.perLevel, x, y, w, 20, DARKGRAY) + 12;
        y += DrawWrapped(GearEffect(app.career, i), x, y, w, 20, { 40, 140, 60, 255 }) + 16;
        int price = GearPrice(app.career, i);
        if (price == 0) DrawUI("MAX", x, y, 36, { 40, 140, 60, 255 });
        else if (app.career.money >= price) DrawWrapped(TextFormat("Buy for $%d", price), x, y, w, 36, INK);
        else DrawWrapped(TextFormat("Need $%d more", price - app.career.money), x, y, w, 20, MAROON);
    }
    DrawHelp("Arrows: look   Click or Enter: buy   Esc: back", UI_CREAM);
}

static void DrawCrew(const App& app) {
    DrawMenuBackdrop();
    DrawWallet(app);
    DrawUI("CREW", 40, 60, 56, INK);
    DrawUI("Hire more idiots (looks only)", 40, 124, 22, DARKGRAY);
    DrawMenuItems(app.crewMenu, cfg::SCREEN_W);
    int i = app.crewMenu.selected;
    if (i >= 0 && i < SKIN_COUNT) {
        Rectangle p = SIDE_PANEL;
        if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
        bool hired = app.career.hired[i];
        if (Sprites().loaded) {
            Texture2D t = Sprites().skins[i].frames[(int)PlayerFrameFor(true, 0, 0, GetTime(), i * 0.9)];
            DrawIcon(t, p.x + p.width / 2 - 70, p.y + 30, 7.0f, hired ? WHITE : Color{ 60, 60, 80, 255 });
        }
        int y = (int)p.y + 220;
        const char* name = SkinName(i);
        DrawUI(name, (int)(p.x + p.width / 2 - MeasureUI(name, 34) / 2), y, 34, INK);
        const char* status = hired ? "On the team" :
            (app.career.money >= HireCost(i) ? TextFormat("Hire for $%d", HireCost(i)) : TextFormat("Need $%d more", HireCost(i) - app.career.money));
        Color sc = hired ? Color{ 40, 140, 60, 255 } : (app.career.money >= HireCost(i) ? INK : MAROON);
        DrawUI(status, (int)(p.x + p.width / 2 - MeasureUI(status, 26) / 2), y + 50, 26, sc);
    }
    DrawHelp("Click or Enter: hire     Esc: back");
}

static void DrawPayday(const App& app) {
    DrawGame(app.game);
    DrawRectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, Fade((Color){ 20, 24, 40, 255 }, 0.6f));
    const Payout& p = app.payday;
    const bool paper = Sprites().loaded;
    if (paper) DrawPaperPanel({ 330, 24, 620, 490 });  // the payslip
    const Color light = paper ? UI_INK : Color{ 240, 240, 250, 255 };
    const Color gold = paper ? Color{ 190, 120, 20, 255 } : Color{ 246, 196, 83, 255 };
    const char* title = "PAYDAY!";
    DrawUI(title, (cfg::SCREEN_W - MeasureUI(title, 60)) / 2, 40, 60, gold);
    if (app.currentJob >= 0) {
        const JobInfo& j = app.jobs[app.currentJob];
        // While the pay counts up: what they asked for. When it's done: their review (by stars).
        const std::string& review = j.review[ReviewIndex(p.stars)];
        bool showReview = PaydayDone(app) && !review.empty();
        const char* who = TextFormat("%s: \"%s\"", j.client.c_str(), showReview ? review.c_str() : j.job.c_str());
        DrawWrapped(who, 390, 108, 500, 20, paper ? Color{ 110, 80, 60, 255 } : LIGHTGRAY);
    }
    // std::string labels: raylib's TextFormat reuses a few buffers, so too many at once overwrite each other.
    struct Line { std::string label; int value; };
    const char* medal = p.medal == 2 ? "Gold time" : (p.medal == 1 ? "Silver time" : "No time medal");
    Line lines[5] = {
        { "Reached the summit", p.summit },
        { TextFormat("Gems %d/%d", app.game.mountain.gemsCollected, app.game.mountain.gemsTotal), p.gems },
        { TextFormat("%s (%s)", medal, FormatTime(app.game.mountain.time)), p.time },
        { TextFormat("Safety bonus (%d falls)", app.game.mountain.respawns), p.safety },
        { "Lucky helmet", p.helmet },
    };
    const int x0 = 390, x1 = 890;
    int y = 160;
    for (int i = 0; i < 5; i++) {
        float t0 = i * PAYDAY_LINE_TIME;
        if (app.paydayTime < t0) break;
        float k = fminf((app.paydayTime - t0) / PAYDAY_LINE_TIME, 1.0f);  // count up over a fixed time
        DrawUI(lines[i].label.c_str(), x0, y, 26, light);
        const char* v = TextFormat("$%d", (int)(lines[i].value * k));
        DrawUI(v, x1 - MeasureUI(v, 26), y, 26, light);
        y += 40;
    }
    if (app.paydayTime >= 5 * PAYDAY_LINE_TIME) {
        DrawLine(x0, y, x1, y, light);
        float k = fminf((app.paydayTime - 5 * PAYDAY_LINE_TIME) / PAYDAY_LINE_TIME, 1.0f);
        const char* tot = TextFormat("$%d", (int)(p.total * k));
        DrawUI(p.replay ? "TOTAL (replay: 25%)" : "TOTAL", x0, y + 10, 32, gold);
        DrawUI(tot, x1 - MeasureUI(tot, 32), y + 10, 32, gold);
        // stars light up one at a time; new ones say NEW!
        for (int s = 0; s < 3; s++) {
            bool lit = s < p.stars && app.paydayTime >= PaydayDuration() * (0.85f + 0.05f * s);
            float sx = cfg::SCREEN_W / 2.0f - 90 + s * 64;
            if (Sprites().loaded) DrawIcon(Sprites().star[lit ? 1 : 0], sx, (float)y + 52, 4.0f);
            if (lit && s >= app.paydayPrevStars) DrawUI("NEW!", (int)sx + 4, y + 102, 18, gold);
        }
    }
    if (PaydayDone(app)) DrawMenuItems(app.paydayMenu, cfg::SCREEN_W);
    const char* help = PaydayDone(app) ? "Click or Enter: choose     Esc: base camp" : "Enter or click: skip";
    DrawCentered(help, cfg::SCREEN_H - 30, 20, { 230, 230, 240, 255 });  // light: it's on the dark overlay
}

// Key reference: one row per action, both players side by side.
static void DrawControlsTable() {
    const Color ink = { 50, 50, 60, 255 };
    const Color p1 = { 220, 70, 60, 255 }, p2 = { 60, 120, 220, 255 };
    DrawUI("CONTROLS", (cfg::SCREEN_W - MeasureUI("CONTROLS", 56)) / 2, 40, 56, ink);
    const int xAction = 220, xP1 = 600, xP2 = 820, top = 115, rowH = 34, size = 24;
    DrawUI("Player 1", xP1, top, size, p1);
    DrawUI("Player 2", xP2, top, size, p2);
    const char* rows[][3] = {
        { "Move",                     "A / D",       "Left / Right" },
        { "In / out of the screen",   "W / S",       "Up / Down" },
        { "Jump",                     "Space",       "Right Shift" },
        { "Grip (+ into wall: climb)", "Left Shift",  "-" },
        { "Push / grab / haul up",    "Q",           "." },
        { "Use item (bow, whip)",     "E",           "Enter" },
    };
    int y = top + rowH + 6;
    for (auto& r : rows) {
        DrawUI(r[0], xAction, y, size, ink);
        DrawUI(r[1], xP1, y, size, ink);
        DrawUI(r[2], xP2, y, size, ink);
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
        DrawUI(r[0], xAction, y, size, ink);
        DrawUI(r[1], xP1, y, size, DARKGRAY);
        y += rowH;
    }
}

// The intro before the first mission: a picture, a title and a few lines per page.
static void DrawIntro(const App& app) {
    DrawMenuBackdrop();
    IntroPageText pg = IntroPage(app.introPage);
    Rectangle p = { 240, 40, 800, 540 };
    if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
    DrawCentered(pg.title, 76, 36, INK);
    Rectangle pic = { 300, 130, 680, 250 };
    DrawRectangleRec(pic, { 166, 206, 236, 255 });
    DrawRectangleRec({ pic.x, pic.y + pic.height - 60, pic.width, 60 }, { 238, 243, 248, 255 });
    DrawRectangleLinesEx(pic, 6, { 107, 64, 39, 255 });
    const SpriteSet& art = Sprites();
    float ground = pic.y + pic.height - 60;
    if (art.loaded) {
        if (app.introPage == 0) {          // the company: the cabin with its sign
            DrawIcon(art.cabin, pic.x + 240, ground - art.cabin.height * 6.0f + 24, 6.0f);
            DrawIcon(art.sign, pic.x + 120, ground - art.sign.height * 6.0f + 6, 6.0f);
        } else if (app.introPage == 1) {   // two idiots, one chain
            Texture2D a = art.skins[0].frames[0], b = art.skins[1].frames[0];
            DrawIcon(a, pic.x + 190, ground - a.height * 6.0f + 6, 6.0f);
            DrawIcon(b, pic.x + 370, ground - b.height * 6.0f + 6, 6.0f);
            for (int i = 0; i < 6; i++)
                DrawRectangle((int)(pic.x + 318 + i * 9), (int)(ground - 30 + (i % 2) * 3), 9, 6, { 90, 90, 104, 255 });
        } else {                           // the cargo, going up
            for (int i = 0; i < 4; i++)
                DrawIcon(art.cargo[i], pic.x + 110 + i * 130, ground - 110 - i * 24, 6.0f);
        }
    }
    DrawWrapped(pg.text, 300, 400, 680, 20, INK);
    // page dots
    for (int i = 0; i < IntroPageCount(); i++)
        DrawRectangle(640 - IntroPageCount() * 12 + i * 24, 548, 12, 12, i == app.introPage ? INK : Color{ 200, 185, 150, 255 });
    DrawMenuItems(app.introMenu, cfg::SCREEN_W);
    DrawHelp("Enter: next     Esc: skip");
}

// The company diary: every piece of story seen so far, to read again.
static void DrawDiary(const App& app) {
    DrawMenuBackdrop();
    DrawWallet(app);
    DrawUI("DIARY", 40, 60, 56, INK);
    DrawUI("The story so far", 40, 124, 22, DARKGRAY);
    DrawMenuItems(app.diaryMenu, cfg::SCREEN_W);
    auto entries = Diary(app.career, ActsFinished(app.career, JobFiles(app)), Summits(app));
    int i = app.diaryMenu.selected;
    if (i >= 0 && i < (int)entries.size()) {
        Rectangle p = SIDE_PANEL;
        if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
        int x = (int)p.x + 36, y = (int)p.y + 34, w = (int)p.width - 72;
        y += DrawWrapped(entries[i].title, x, y, w, 36, INK) + 10;
        DrawWrapped(entries[i].text, x, y, w, 20, INK);
    }
    DrawHelp("Click or Enter: read     Esc: back");
}

// The story postcard after a finished act: a picture and two lines, Continue carries on.
static void DrawPostcard(const App& app) {
    DrawMenuBackdrop();
    Postcard pc = PostcardFor(app.postcardAct);
    Rectangle p = { 300, 60, 680, 520 };
    if (Sprites().loaded) DrawPaperPanel(p); else DrawRectangleRounded(p, 0.06f, 8, PANEL);
    DrawCentered(pc.title, 96, 36, INK);
    // The picture: our flag on the summit, their helicopter landing right next to it.
    const SpriteSet& art = Sprites();
    Rectangle pic = { 372, 160, 536, 216 };
    DrawRectangleRec(pic, { 166, 206, 236, 255 });
    DrawRectangleRec({ pic.x, pic.y + pic.height - 54, pic.width, 54 }, { 238, 243, 248, 255 });  // snowy top
    DrawRectangleLinesEx(pic, 6, { 107, 64, 39, 255 });
    if (art.loaded) {
        float bob = roundf(sinf((float)GetTime() * 3.0f) * 3.0f) * 3.0f;
        if (app.postcardAct == 2) {  // the letter: Mount Impossible's yeti, and the rival already flying there
            Texture2D y = art.yeti[(int)YetiArt::ArmsUp];
            DrawIcon(y, pic.x + 60, pic.y + pic.height - 54 - y.height * 4.0f + 12, 4.0f);
            DrawIcon(art.helicopter, pic.x + 260, pic.y + 30 + bob, 6.0f);
        } else {
            DrawIcon(art.summitFlag, pic.x + 110, pic.y + pic.height - 54 - art.summitFlag.height * 6.0f + 12, 6.0f);
            DrawIcon(art.helicopter, pic.x + 230, pic.y + 30 + bob, 6.0f);
        }
    }
    DrawWrapped(pc.text, 372, 400, 536, 20, INK);
    DrawMenuItems(app.postcardMenu, cfg::SCREEN_W);
    DrawHelp("Enter: continue");
}

void DrawApp(const App& app) {
    const int W = cfg::SCREEN_W, H = cfg::SCREEN_H;
    const Color ink = { 50, 50, 60, 255 };
    const Color sky = { 180, 215, 240, 255 };
    switch (app.screen) {
        case Screen::MainMenu:
            DrawMenuBackdrop();
            DrawCentered("MOUNTAIN IDIOTS", 56, 72, ink);
            DrawCentered("a co-op climbing game for two idiots on a chain", 140, 24, DARKGRAY);
            DrawMenuItems(app.mainMenu, W);
            DrawHelp("Click or Enter: choose     Up/down, W/S or scroll: move");
            break;
        case Screen::LevelSelect:
            DrawMenuBackdrop();
            DrawCentered("LEVELS", 56, 64, ink);
            DrawCentered("Choose a level", 136, 28, DARKGRAY);
            if (app.levelSelect.items.size() <= 1) DrawCentered("No levels found in levels/", 200, 22, MAROON);
            DrawMenuItems(app.levelSelect, W);
            DrawHelp("Click or Enter: play     Esc: back");
            break;
        case Screen::CharacterSelect:
            DrawCharacterSelect(app);
            break;
        case Screen::Settings:
            DrawMenuBackdrop();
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
                DrawMenuBackdrop();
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
        case Screen::BaseCamp: DrawBaseCamp(app); break;
        case Screen::Jobs:     DrawJobs(app); break;
        case Screen::Shop:     DrawShop(app); break;
        case Screen::Crew:     DrawCrew(app); break;
        case Screen::Payday:   DrawPayday(app); break;
        case Screen::Postcard: DrawPostcard(app); break;
        case Screen::Intro:    DrawIntro(app); break;
        case Screen::Diary:    DrawDiary(app); break;
        case Screen::JoinSetup: {
            DrawMenuBackdrop();  // same scenery and style as every other menu (Josefine)
            DrawCentered("JOIN A GAME", 70, 64, ink);
            DrawCentered("Pick a game found on your network, or type an address:", 165, 20, DARKGRAY);
            DrawCentered(app.discovery.games.empty() ? "Looking for games... (the other player picks \"Host game\")"
                                                     : "Same computer: 127.0.0.1   Other computer: its IP",
                         195, 20, DARKGRAY);
            Rectangle box = { W * 0.5f - 240.0f, 240.0f, 480.0f, 84.0f };
            if (Sprites().loaded) DrawPaperPanel(box);
            else {
                DrawRectangleRounded(box, 0.2f, 6, Fade(WHITE, 0.85f));
                DrawRectangleRoundedLinesEx(box, 0.2f, 6, 3.0f, ink);
            }
            bool caret = fmodf((float)GetTime(), 1.0f) < 0.5f;
            std::string shown = app.joinAddress + (caret ? "_" : " ");
            DrawCentered(shown.c_str(), 264, 36, ink);
            DrawMenuItems(app.joinMenu, W);
            DrawHelp("Arrows + Enter: choose   Type an address + Connect   Esc: back");
            break;
        }
        case Screen::Joined:
            if (NetClientCanDraw(app.net)) {
                DrawGame(app.game);
            } else {
                DrawMenuBackdrop();
                DrawCentered("JOINING", 220, 64, ink);
                DrawCentered(app.net.status.c_str(), 310, 26, DARKGRAY);
                DrawHelp("You are player 2: WASD or the arrows (or a gamepad)     Esc: leave");
            }
            break;
    }
    DrawNetStatus(app.net);
    if (CursorVisible(app)) DrawPixelCursor();
}
