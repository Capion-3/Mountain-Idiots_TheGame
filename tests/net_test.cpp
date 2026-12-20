// Network co-op: snapshots, the socket wrapper, and a whole host + joined
// game talking over localhost inside one test.
#include <chrono>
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
        if (hostGame.remoteP2) SetPlayerInput(hostGame.p2, TakeRemoteInput(hostGame));
        StepGame(hostGame);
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
    CHECK(hostGame.remoteP2);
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
        sawJump = hostGame.remoteP2Input.jumpPressed;
    }
    CHECK(sawJump);

    NetShutdown(client);  // the joined player leaves: P2 back on the host's keyboard
    for (int i = 0; i < 500 && hostGame.remoteP2; i++) {
        NetHostPoll(host, hostGame);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(!hostGame.remoteP2);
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
