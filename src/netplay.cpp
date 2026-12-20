#include "netplay.h"
#include "font.h"  // the game's pixel font (Josefine)

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "config.h"
#include "raylib.h"
#include "snapshot.h"

// --- Command line ---

bool ParseNetArgs(int argc, char** argv, NetPlay& net) {
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        bool hasValue = i + 1 < argc && argv[i + 1][0] != '-';
        if (a == "--host") {
            net.role = NetRole::Host;
            if (hasValue) net.port = atoi(argv[++i]);
        } else if (a == "--join") {
            net.role = NetRole::Client;
            if (hasValue) NetSplitAddress(argv[++i], net.host, net.port);
        } else {
            printf("usage: %s [--host [port]] [--join [address[:port]]]\n", argv[0]);
            printf("  --host           host a game; the other player joins with --join\n");
            printf("  --join 127.0.0.1 join a game (same computer: 127.0.0.1, default port %d)\n", NET_DEFAULT_PORT);
            return false;
        }
    }
    if (net.port <= 0 || net.port > 65535) net.port = NET_DEFAULT_PORT;
    return true;
}

// --- Messages ---

static void Disconnect(NetPlay& net, const char* why) {
    NetClose(net.peer);
    net.inbox.clear();
    net.connected = false;
    net.levelSent = false;
    net.helloOk = false;
    net.haveSnapshot = false;
    net.status = why;
}

static void Send(NetPlay& net, NetMsg type, const void* data, size_t len) {
    if (!net.connected) return;
    if (!NetSendMessage(net.peer, type, data, (uint32_t)len)) {
        Disconnect(net, net.role == NetRole::Host ? "Player 2 left - waiting for someone to join"
                                                  : "Lost the host - trying again...");
    }
}

// Input on the wire: move as a float, then the buttons as bits.
struct WireInput {
    float move;
    uint8_t buttons;
};
enum : uint8_t { B_JUMP = 1, B_GRIP = 2, B_INTERACT_PRESSED = 4, B_INTERACT_HELD = 8, B_USE_PRESSED = 16, B_USE_HELD = 32 };

static WireInput Pack(const PlayerInput& in) {
    WireInput w = { in.move, 0 };
    if (in.jumpPressed) w.buttons |= B_JUMP;
    if (in.gripHeld) w.buttons |= B_GRIP;
    if (in.interactPressed) w.buttons |= B_INTERACT_PRESSED;
    if (in.interactHeld) w.buttons |= B_INTERACT_HELD;
    if (in.usePressed) w.buttons |= B_USE_PRESSED;
    if (in.useHeld) w.buttons |= B_USE_HELD;
    return w;
}

// --- Finding games: the host's announcement ---

// What a host shouts on the local network every half second.
struct Beacon {
    char magic[8];       // "MIDIOTS"
    uint32_t protocol;
    uint32_t layout;     // SnapshotLayoutId(): same build?
    uint16_t port;       // where to connect
    uint8_t players;     // in the game now
    uint8_t pad;
    char name[32];       // host computer's name
};
static const char BEACON_MAGIC[8] = "MIDIOTS";

static void SendBeacon(NetPlay& net) {
    Beacon b = {};
    memcpy(b.magic, BEACON_MAGIC, sizeof(b.magic));
    b.protocol = NET_PROTOCOL_VERSION;
    b.layout = SnapshotLayoutId();
    b.port = (uint16_t)net.port;
    b.players = (uint8_t)(1 + (net.connected ? 1 : 0));
    std::string name = NetComputerName();
    strncpy(b.name, name.c_str(), sizeof(b.name) - 1);
    NetUdpBroadcast(net.beacon, NET_DISCOVERY_PORT, &b, sizeof(b));
    NetUdpSendTo(net.beacon, "127.0.0.1", NET_DISCOVERY_PORT, &b, sizeof(b));  // windows on this computer
}

bool NetDiscoveryStart(NetDiscovery& d) {
    d.games.clear();
    return d.sock.Open() || NetUdpOpen(d.sock, NET_DISCOVERY_PORT);
}

void NetDiscoveryUpdate(NetDiscovery& d, float frameTime) {
    for (NetFoundGame& g : d.games) g.age += frameTime;
    Beacon b;
    std::string from;
    int n;
    while ((n = NetUdpReceive(d.sock, &b, sizeof(b), from)) > 0) {
        if (n != (int)sizeof(Beacon) || memcmp(b.magic, BEACON_MAGIC, sizeof(b.magic)) != 0) continue;
        b.name[sizeof(b.name) - 1] = 0;
        // The same game can be heard twice (broadcast and 127.0.0.1): same name and port = same game.
        NetFoundGame* found = nullptr;
        for (NetFoundGame& g : d.games)
            if (g.name == b.name && g.port == b.port) found = &g;
        if (!found) {
            d.games.push_back(NetFoundGame{});
            found = &d.games.back();
            found->ip = from;
        }
        if (from != "127.0.0.1") found->ip = from;  // prefer the real address (works from anywhere)
        found->port = b.port;
        found->name = b.name;
        found->sameVersion = b.protocol == NET_PROTOCOL_VERSION && b.layout == SnapshotLayoutId();
        found->players = b.players;
        found->age = 0.0f;
    }
    for (size_t i = 0; i < d.games.size();)
        if (d.games[i].age > 3.0f) d.games.erase(d.games.begin() + (long)i);
        else i++;
}

void NetDiscoveryStop(NetDiscovery& d) {
    NetClose(d.sock);
    d.games.clear();
}

// --- Host ---

bool NetHostStart(NetPlay& net) {
    net.role = NetRole::Host;
    if (!NetListen(net.listener, net.port)) {
        net.status = TextFormat("Can't host: port %d is taken", net.port);
        return false;
    }
    NetUdpOpen(net.beacon, 0);
    net.beaconTimer = 0.0f;
    net.address = NetLocalAddress();
    net.status = TextFormat("Hosting at %s - waiting for players", net.address.c_str());
    return true;
}

void NetHostPoll(NetPlay& net, Game& g, float frameTime) {
    net.beaconTimer -= frameTime;
    if (net.beaconTimer <= 0.0f) {  // "a game is here" on the local network
        net.beaconTimer = NET_BEACON_INTERVAL;
        SendBeacon(net);
    }
    if (!net.connected && NetAccept(net.listener, net.peer)) {
        net.connected = true;
        net.inbox.clear();
        net.levelSent = false;
        net.status = "Player 2 joined";
        uint32_t hello[2] = { NET_PROTOCOL_VERSION, SnapshotLayoutId() };
        Send(net, MSG_HELLO, hello, sizeof(hello));
    }
    if (net.connected && !NetReceive(net.peer, net.inbox)) {
        Disconnect(net, "Player 2 left - waiting for someone to join");
    }
    uint8_t type;
    std::vector<uint8_t> payload;
    while (NetNextMessage(net.inbox, type, payload)) {
        if (type != MSG_INPUT || payload.size() != sizeof(WireInput)) continue;
        WireInput w;
        memcpy(&w, payload.data(), sizeof(w));
        PlayerInput& in = g.remoteP2Input;
        in.move = std::isfinite(w.move) ? fmaxf(-1.0f, fminf(1.0f, w.move)) : 0.0f;
        in.gripHeld = w.buttons & B_GRIP;
        in.interactHeld = w.buttons & B_INTERACT_HELD;
        in.useHeld = w.buttons & B_USE_HELD;
        // Presses add up until the game uses them, so none get lost between frames.
        in.jumpPressed |= (w.buttons & B_JUMP) != 0;
        in.interactPressed |= (w.buttons & B_INTERACT_PRESSED) != 0;
        in.usePressed |= (w.buttons & B_USE_PRESSED) != 0;
    }
    if (!net.connected) g.remoteP2Input = PlayerInput{};
    g.remoteP2 = net.connected;  // while nobody has joined, P2 plays on this keyboard
}

void NetHostSend(NetPlay& net, const Game& g, const std::string& levelPath, float frameTime) {
    if (!net.connected) return;
    if (!net.levelSent || levelPath != net.sentLevel) {
        Send(net, MSG_LEVEL, levelPath.data(), levelPath.size());
        net.sentLevel = levelPath;
        net.levelSent = true;
        net.sendTimer = NET_SNAPSHOT_INTERVAL;  // a snapshot right after a new level
    }
    if (levelPath.empty()) return;
    net.sendTimer += frameTime;
    if (net.sendTimer < NET_SNAPSHOT_INTERVAL) return;
    net.sendTimer = fmodf(net.sendTimer, NET_SNAPSHOT_INTERVAL);
    std::vector<uint8_t> snap = SaveSnapshot(g);
    Send(net, MSG_SNAPSHOT, snap.data(), snap.size());
}

// --- Client ---

void NetClientUpdate(NetPlay& net, Game& g, const PlayerInput& input, float frameTime) {
    net.role = NetRole::Client;
    if (!net.connected) {
        // Try to (re)connect about once a second, so it doesn't matter who starts first.
        net.retryTimer -= frameTime;
        if (net.retryTimer > 0.0f) return;
        net.retryTimer = 1.0f;
        if (!NetConnect(net.peer, net.host.c_str(), net.port, 300)) {
            net.status = TextFormat("Looking for a host at %s:%d...", net.host.c_str(), net.port);
            return;
        }
        net.connected = true;
        net.inbox.clear();
        net.status = "Connected - waiting for the host";
    }
    if (!NetReceive(net.peer, net.inbox)) {
        Disconnect(net, "Lost the host - trying again...");
        net.level.clear();
        return;
    }
    uint8_t type;
    std::vector<uint8_t> payload;
    while (net.connected && NetNextMessage(net.inbox, type, payload)) {
        if (type == MSG_HELLO) {
            uint32_t hello[2] = { 0, 0 };
            if (payload.size() == sizeof(hello)) memcpy(hello, payload.data(), sizeof(hello));
            net.helloOk = hello[0] == NET_PROTOCOL_VERSION && hello[1] == SnapshotLayoutId();
            if (!net.helloOk) {
                Disconnect(net, "The host runs a different version of the game - rebuild both");
                net.retryTimer = 5.0f;
            }
        } else if (type == MSG_LEVEL && net.helloOk) {
            net.level.assign(payload.begin(), payload.end());
            net.haveSnapshot = false;
            if (!net.level.empty()) {
                InitGame(g, net.level.c_str());  // same level file as the host
                g.showControls = false;          // the key hint is the host's two key sets
                net.status = "Playing";
            } else {
                net.status = "Connected - the host is picking a level";
            }
        } else if (type == MSG_SNAPSHOT && net.helloOk && !net.level.empty()) {
            if (LoadSnapshot(g, payload)) {
                net.haveSnapshot = true;
                net.snapshotsReceived++;
            }
        }
    }
    if (net.connected && net.helloOk) {
        WireInput w = Pack(input);
        Send(net, MSG_INPUT, &w, sizeof(w));
    }
}

bool NetClientCanDraw(const NetPlay& net) {
    return net.connected && !net.level.empty() && net.haveSnapshot;
}

PlayerInput ReadJoinedInput(const Game& g) {
    // Either key set works (and the first gamepad, through P1's controls).
    PlayerInput a = ReadPlayerInput(g.p1.controls);
    PlayerInput b = ReadPlayerInput(g.p2.controls);
    PlayerInput in;
    in.move = fabsf(a.move) >= fabsf(b.move) ? a.move : b.move;
    in.jumpPressed = a.jumpPressed || b.jumpPressed;
    in.gripHeld = a.gripHeld || b.gripHeld;
    in.interactPressed = a.interactPressed || b.interactPressed;
    in.interactHeld = a.interactHeld || b.interactHeld;
    in.usePressed = a.usePressed || b.usePressed;
    in.useHeld = a.useHeld || b.useHeld;
    return in;
}

void PrepareJoinedGame(Game& g) {
    g = Game{};
    // Controls to read keys with until the first level arrives (then InitGame sets the same).
    g.p1.controls = { KEY_A, KEY_D, KEY_W, KEY_LEFT_SHIFT, KEY_S, 0, KEY_E };
    g.p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_RIGHT_SHIFT, KEY_DOWN, 1, KEY_ENTER };
}

void DrawNetStatus(const NetPlay& net) {
    if (net.role == NetRole::Off) return;
    std::string hostText = net.connected ? "Online at " + net.address + ": player 2 joined" : net.status;
    const char* text = net.role == NetRole::Host ? hostText.c_str()
                                                 : (net.connected ? "Online: you are player 2" : net.status.c_str());
    int w = MeasureUI(text, 18);
    int x = cfg::SCREEN_W - w - 16, y = cfg::SCREEN_H - 30;
    DrawRectangle(x - 8, y - 4, w + 16, 26, Fade(BLACK, 0.45f));
    DrawUI(text, x, y, 18, net.connected ? Color{ 140, 230, 140, 255 } : Color{ 240, 220, 140, 255 });
}

void NetShutdown(NetPlay& net) {
    NetClose(net.peer);
    NetClose(net.listener);
    NetClose(net.beacon);
    net.connected = false;
}
