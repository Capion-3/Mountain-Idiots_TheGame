// Host and Join from the main menu (Bastian): two Apps in one test, talking over localhost.
#include <chrono>
#include <thread>

#include "check.h"
#include "../src/app.h"

static bool ChooseLabel(App& app, const char* label) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (int i = 0; i < (int)m->items.size(); i++) {
        if (m->items[i].label == label) {
            m->selected = i;
            AppInput in{};
            in.confirm = true;
            StepApp(app, in, 0.0f);
            return true;
        }
    }
    return false;
}

static bool HasLabel(App& app, const char* label) {
    Menu* m = CurrentMenu(app);
    if (!m) return false;
    for (const MenuItem& it : m->items) if (it.label == label) return true;
    return false;
}

static void Pump(App& host, App& joined, int frames) {
    for (int i = 0; i < frames; i++) {
        StepApp(host, AppInput{}, 0.02f);
        StepApp(joined, AppInput{}, 0.02f);
    }
}

TEST(main_menu_has_host_and_join) {
    App app;
    InitApp(app, "levels");
    CHECK(HasLabel(app, "Host game (online)"));
    CHECK(HasLabel(app, "Join game (online)"));
}

TEST(typing_an_address_in_the_join_screen) {
    App app;
    InitApp(app, "levels");
    CHECK(ChooseLabel(app, "Join game (online)"));
    CHECK(app.screen == Screen::JoinSetup);
    AppInput in{};
    for (int i = 0; i < 9; i++) { in.backspace = true; StepApp(app, in, 0.0f); }  // erase "127.0.0.1"
    CHECK(app.joinAddress.empty());
    in = AppInput{};
    in.typed = "192.168.1.2 0!";  // the space and ! aren't allowed
    StepApp(app, in, 0.0f);
    CHECK(app.joinAddress == "192.168.1.20");
    in = AppInput{};
    in.back = true;
    StepApp(app, in, 0.0f);
    CHECK(app.screen == Screen::MainMenu);
}

TEST(host_and_join_from_the_menus_and_play_together) {
    const int port = 47741;
    App host, joined;
    InitApp(host, "levels");
    InitApp(joined, "levels");
    host.net.port = port;

    // Host: main menu -> Host game -> level select.
    CHECK(ChooseLabel(host, "Host game (online)"));
    CHECK(host.net.role == NetRole::Host);
    CHECK(host.screen == Screen::LevelSelect);

    // The other one: main menu -> Join game -> type the address -> Enter.
    CHECK(ChooseLabel(joined, "Join game (online)"));
    joined.joinAddress = "127.0.0.1:" + std::to_string(port);
    AppInput enter{};
    enter.confirm = true;
    StepApp(joined, enter, 0.0f);
    CHECK(joined.screen == Screen::Joined);

    Pump(host, joined, 60);  // they find each other
    CHECK(host.net.connected && joined.net.connected);
    CHECK(!NetClientCanDraw(joined.net));  // the host is still in the menus

    // The host picks a level; player 2 is already "ready" since they joined.
    CHECK(ChooseLabel(host, "Level 1"));
    CHECK(host.screen == Screen::CharacterSelect);
    AppInput ready{};
    ready.p1Ready = true;
    StepApp(host, ready, 0.0f);
    CHECK(host.screen == Screen::Playing);

    Pump(host, joined, 30);
    CHECK(NetClientCanDraw(joined.net));
    CHECK(joined.net.level == host.levelPath);
    CHECK(fabsf(joined.game.p1.body.pos.x - host.game.p1.body.pos.x) < 1.0f);

    // Leaving with Esc: back to the main menu; the host carries on alone.
    AppInput esc{};
    esc.back = true;
    StepApp(joined, esc, 0.0f);
    CHECK(joined.screen == Screen::MainMenu);
    // (The goodbye reaches the host a moment later, so give it real time, like frames in the game.)
    for (int i = 0; i < 500 && host.net.connected; i++) {
        StepApp(host, AppInput{}, 0.02f);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(!host.net.connected);
    StepApp(host, AppInput{}, 0.02f);  // P2 goes back to the host's keyboard on the next frame
    CHECK(host.game.remotePlayers == 0);

    // Stop hosting from the main menu.
    host.screen = Screen::Playing;
    StepApp(host, esc, 0.0f);  // pause
    CHECK(ChooseLabel(host, "Main menu"));
    CHECK(ChooseLabel(host, "Stop hosting"));
    CHECK(host.net.role == NetRole::Off);
    CHECK(HasLabel(host, "Host game (online)"));
}

TEST(join_screen_finds_a_hosted_game_and_joins_it) {
    const int port = 47751;
    App host, joined;
    InitApp(host, "levels");
    InitApp(joined, "levels");
    host.net.port = port;
    CHECK(ChooseLabel(host, "Host game (online)"));
    CHECK(host.net.role == NetRole::Host);
    CHECK(!host.net.address.empty());

    CHECK(ChooseLabel(joined, "Join game (online)"));
    CHECK(joined.screen == Screen::JoinSetup);
    // The host announces itself every half second; give it real time.
    bool found = false;
    for (int i = 0; i < 300 && !found; i++) {
        StepApp(host, AppInput{}, 0.02f);
        StepApp(joined, AppInput{}, 0.02f);
        for (const NetFoundGame& g : joined.discovery.games) found |= g.port == port;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    CHECK(found);
    // Its button is in the join menu, selected; Enter joins it.
    std::string value = joined.joinMenu.items[joined.joinMenu.selected].value;
    CHECK(value.rfind("game:", 0) == 0);
    CHECK(value.find(":" + std::to_string(port)) != std::string::npos);
    AppInput enter{};
    enter.confirm = true;
    StepApp(joined, enter, 0.0f);
    CHECK(joined.screen == Screen::Joined);
    for (int i = 0; i < 100 && !(host.net.connected && joined.net.connected); i++) {
        StepApp(host, AppInput{}, 0.02f);
        StepApp(joined, AppInput{}, 0.02f);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(host.net.connected && joined.net.connected);
    NetShutdown(joined.net);
    StopHosting(host);
}
