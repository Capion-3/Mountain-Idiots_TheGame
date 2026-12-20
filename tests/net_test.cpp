// Network co-op: snapshots, the socket wrapper, and a whole host + joined
// game talking over localhost inside one test.
#include <chrono>
#include <cstdio>
#include <cmath>
#include <string>
#include <thread>

#include "check.h"
#include "../src/game.h"
#include "../src/net.h"
#include "../src/netplay.h"
#include "../src/snapshot.h"

static const int TEST_PORT = 47731;

static void PumpBoth(NetPlay& host, Game& hostGame, NetPlay& client, Game& clientGame,
                     const std::string& level, const PlayerInput& clientInput, int frames) {
    for (int i = 0; i < frames; i++) {
        NetHostPoll(host, hostGame);
        UpdateGame(hostGame, cfg::FIXED_DT);  // seats + input + one step, like the real game
        NetHostSend(host, hostGame, level, cfg::FIXED_DT * 2.0f);
        NetClientUpdate(client, clientGame, clientInput, 0.02f);
    }
}

TEST(snapshot_round_trip_gives_the_same_game) {
    Game a;
    InitGame(a, "levels/level1.txt");
    SetPlayerInput(a.p1, { 1.0f, true });
    for (int i = 0; i < 200; i++) StepGame(a);
    std::vector<uint8_t> snap = SaveSnapshot(a);
    CHECK(snap.size() > 1000);

    Game b;
    InitGame(b, "levels/level1.txt");
    CHECK(LoadSnapshot(b, snap));
    CHECK(b.p1.body.pos.x == a.p1.body.pos.x && b.p1.body.pos.y == a.p1.body.pos.y);
    CHECK(b.chain.links.size() == a.chain.links.size());
    CHECK(SaveSnapshot(b) == snap);  // nothing lost on the way
}

TEST(snapshot_rejects_cut_off_data) {
    Game a;
    InitGame(a, "levels/level1.txt");
    std::vector<uint8_t> snap = SaveSnapshot(a);
    snap.resize(snap.size() / 2);
    Game b;
    InitGame(b, "levels/level1.txt");
    CHECK(!LoadSnapshot(b, snap));
}

TEST(messages_get_through_a_localhost_connection) {
    NetSocket listener, server, client;
    CHECK(NetListen(listener, TEST_PORT));
    CHECK(NetConnect(client, "127.0.0.1", TEST_PORT));
    bool accepted = false;
    for (int i = 0; i < 200 && !accepted; i++) accepted = NetAccept(listener, server);
    CHECK(accepted);

    std::vector<uint8_t> big(50000);
    for (size_t i = 0; i < big.size(); i++) big[i] = (uint8_t)(i * 7);
    CHECK(NetSendMessage(client, 9, "hi", 2));
    CHECK(NetSendMessage(client, 10, big.data(), (uint32_t)big.size()));

    std::vector<uint8_t> inbox, payload;
    uint8_t type = 0;
    std::vector<std::pair<uint8_t, std::vector<uint8_t>>> got;
    for (int i = 0; i < 2000 && got.size() < 2; i++) {
        CHECK(NetReceive(server, inbox));
        while (NetNextMessage(inbox, type, payload)) got.push_back({ type, payload });
    }
    CHECK(got.size() == 2);
    if (got.size() == 2) {
        CHECK(got[0].first == 9 && std::string(got[0].second.begin(), got[0].second.end()) == "hi");
        CHECK(got[1].first == 10 && got[1].second == big);
    }
    NetClose(client);  // the server notices the other side is gone
    bool closed = false;
    for (int i = 0; i < 500 && !closed; i++) {
        closed = !NetReceive(server, inbox);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(closed);
    NetClose(server);
    NetClose(listener);
}

TEST(joined_player_controls_p2_and_sees_the_hosts_game) {
    NetPlay host, client;
    host.port = client.port = TEST_PORT + 1;
    CHECK(NetHostStart(host));
    Game hostGame, clientGame;
    const std::string level = "levels/level1.txt";
    InitGame(hostGame, level.c_str());
    float p2Start = hostGame.p2.body.pos.x;

    PumpBoth(host, hostGame, client, clientGame, level, PlayerInput{}, 20);  // connect, get the level
    CHECK(host.connected && client.connected);
    CHECK(hostGame.remotePlayers == 1);
    CHECK(client.level == level);
    CHECK(NetClientCanDraw(client));

    PlayerInput right;
    right.move = 1.0f;
    PumpBoth(host, hostGame, client, clientGame, level, right, 60);
    CHECK(hostGame.p2.body.pos.x > p2Start + 30.0f);  // the joined player walked P2 right
    PumpBoth(host, hostGame, client, clientGame, level, PlayerInput{}, 3);
    CHECK(fabsf(clientGame.p2.body.pos.x - hostGame.p2.body.pos.x) < 20.0f);  // and sees it
    CHECK(client.snapshotsReceived > 30);

    // A jump press is never lost, even if it arrives between the host's frames.
    PlayerInput jump;
    jump.jumpPressed = true;
    NetClientUpdate(client, clientGame, jump, 0.02f);
    NetClientUpdate(client, clientGame, PlayerInput{}, 0.02f);
    bool sawJump = false;
    for (int i = 0; i < 50 && !sawJump; i++) {
        NetHostPoll(host, hostGame);
        sawJump = hostGame.remoteInput[1].jumpPressed;
    }
    CHECK(sawJump);

    NetShutdown(client);  // the joined player leaves: P2 back on the host's keyboard
    for (int i = 0; i < 500 && hostGame.remotePlayers > 0; i++) {
        NetHostPoll(host, hostGame);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(hostGame.remotePlayers == 0);
    NetShutdown(host);
}

TEST(join_with_address_and_port_on_the_command_line) {
    NetPlay a;
    char prog[] = "mountainidiots", join[] = "--join", addr[] = "192.168.1.20:9000";
    char* argv1[] = { prog, join, addr };
    CHECK(ParseNetArgs(3, argv1, a));
    CHECK(a.role == NetRole::Client && a.host == "192.168.1.20" && a.port == 9000);
    NetPlay b;
    char host[] = "--host";
    char* argv2[] = { prog, host };
    CHECK(ParseNetArgs(2, argv2, b));
    CHECK(b.role == NetRole::Host && b.port == NET_DEFAULT_PORT);
}

TEST(snapshot_carries_four_players) {
    Game a;
    InitGame(a, "levels/level1.txt");
    SetPlayerCount(a, 4);
    for (int i = 0; i < 60; i++) StepGame(a);
    Game b;
    InitGame(b, "levels/level1.txt");
    CHECK(LoadSnapshot(b, SaveSnapshot(a)));
    CHECK(b.playerCount == 4);
    CHECK(b.p4.body.pos.x == a.p4.body.pos.x && b.chain34.links.size() == a.chain34.links.size());
}

// Host + several joined players, all pumped together.
static void PumpAll(NetPlay& host, Game& hostGame, NetPlay* clients, Game* clientGames, int n,
                    const std::string& level, const PlayerInput* inputs, int frames) {
    for (int i = 0; i < frames; i++) {
        NetHostPoll(host, hostGame);
        UpdateGame(hostGame, cfg::FIXED_DT);
        NetHostSend(host, hostGame, level, cfg::FIXED_DT * 2.0f);
        for (int c = 0; c < n; c++) NetClientUpdate(clients[c], clientGames[c], inputs[c], 0.02f);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

TEST(three_join_over_the_network_and_play_players_2_to_4) {
    NetPlay host;
    host.port = TEST_PORT + 5;
    CHECK(NetHostStart(host));
    Game hostGame;
    const std::string level = "levels/level1.txt";
    InitGame(hostGame, level.c_str());

    NetPlay clients[4];
    Game clientGames[4];
    PlayerInput idle[4] = {};
    for (NetPlay& c : clients) c.port = host.port;
    // One at a time, so the seats are given out in a known order.
    for (int n = 1; n <= 3; n++) PumpAll(host, hostGame, clients, clientGames, n, level, idle, 25);
    CHECK(hostGame.remotePlayers == 3);
    CHECK(hostGame.playerCount == 4);
    for (int c = 0; c < 3; c++) CHECK(clients[c].connected && clients[c].mySeat == c + 1);
    CHECK(clientGames[2].playerCount == 4);  // the joined players see all four

    // A fourth is turned away: the game is full.
    PumpAll(host, hostGame, clients, clientGames, 4, level, idle, 25);
    CHECK(!clients[3].connected);
    CHECK(hostGame.remotePlayers == 3);

    // Player 4 (the third to join) walks right.
    float p4Start = hostGame.p4.body.pos.x;
    PlayerInput walk[4] = {};
    walk[2].move = 1.0f;
    PumpAll(host, hostGame, clients, clientGames, 3, level, walk, 60);
    CHECK(hostGame.p4.body.pos.x > p4Start + 30.0f);

    // The second one leaves: the third moves up to player 3 and keeps their player.
    float theirX = hostGame.p4.body.pos.x;
    NetShutdown(clients[1]);
    for (int i = 0; i < 500 && hostGame.remotePlayers > 2; i++) {
        PumpAll(host, hostGame, clients, clientGames, 1, level, idle, 1);
        NetClientUpdate(clients[2], clientGames[2], idle[2], 0.02f);
    }
    CHECK(hostGame.remotePlayers == 2);
    CHECK(hostGame.playerCount == 3);
    CHECK(fabsf(hostGame.p3.body.pos.x - theirX) < 40.0f);
    PumpAll(host, hostGame, clients, clientGames, 1, level, idle, 5);
    for (int i = 0; i < 20; i++) NetClientUpdate(clients[2], clientGames[2], idle[2], 0.02f);
    CHECK(clients[2].mySeat == 2);

    for (NetPlay& c : clients) NetShutdown(c);
    NetShutdown(host);
}

TEST(the_joined_player_walks_into_the_screen_too) {
    NetPlay host, client;
    host.port = client.port = TEST_PORT + 6;
    CHECK(NetHostStart(host));
    Game hostGame, clientGame;
    const std::string level = "levels/level1.txt";
    InitGame(hostGame, level.c_str());
    PumpBoth(host, hostGame, client, clientGame, level, PlayerInput{}, 20);
    float z0 = hostGame.p2.body.z;
    PlayerInput back;
    back.depth = 1.0f;
    PumpBoth(host, hostGame, client, clientGame, level, back, 40);
    CHECK(hostGame.p2.body.z > z0 + 20.0f);
    PumpBoth(host, hostGame, client, clientGame, level, PlayerInput{}, 3);
    CHECK(fabsf(clientGame.p2.body.z - hostGame.p2.body.z) < 10.0f);  // and the others see it
    NetShutdown(client);
    NetShutdown(host);
}

TEST(the_joined_player_gets_the_level_even_without_the_file) {
    // A level only the host has (Josefine's new job, not pulled yet on the other computer).
    const char* path = "net_test_only_on_host.txt";
    std::string text;
    for (int r = 0; r < 9; r++) text += std::string(40, '.') + "\n";
    text += std::string(5, '.') + "S" + std::string(34, '.') + "\n";
    text += std::string(40, '#') + "\n";
    { FILE* f = std::fopen(path, "w"); std::fputs(text.c_str(), f); std::fclose(f); }

    NetPlay host, client;
    host.port = client.port = TEST_PORT + 7;
    CHECK(NetHostStart(host));
    Game hostGame, clientGame;
    InitGame(hostGame, path);
    for (int i = 0; i < 200 && !(client.connected && host.connected); i++) {  // connect, still in the menus
        NetHostPoll(host, hostGame);
        NetHostSend(host, hostGame, "", cfg::FIXED_DT);
        NetClientUpdate(client, clientGame, PlayerInput{}, 0.02f);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    NetHostPoll(host, hostGame);
    NetHostSend(host, hostGame, path, cfg::FIXED_DT);  // the host starts the level...
    std::remove(path);                                 // ...which the other computer doesn't have
    for (int i = 0; i < 200 && client.level != path; i++) {
        NetClientUpdate(client, clientGame, PlayerInput{}, 0.02f);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(client.level == path);
    CHECK(clientGame.mountain.level.width == 40);  // the host's level, not the little fallback one
    CHECK(clientGame.mountain.level.height == 11);
    NetShutdown(client);
    NetShutdown(host);
}
