#include "netplay.h"
#include "font.h"  // the game's pixel font (Josefine)

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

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

// Client: lost the host.
static void Disconnect(NetPlay& net, const char* why) {
    NetClose(net.peer);
    net.inbox.clear();
    net.connected = false;
    net.helloOk = false;
    net.haveSnapshot = false;
    net.status = why;
}

static void Send(NetPlay& net, NetMsg type, const void* data, size_t len) {
    if (!net.connected) return;
    if (!NetSendMessage(net.peer, type, data, (uint32_t)len)) Disconnect(net, "Lost the host - trying again...");
}

// The level file's text, found the same way LoadLevel finds it ("" if not found).
static std::string LevelFileText(const std::string& path) {
    std::ifstream file(path);
    if (!file && !path.empty() && path[0] != '/') file.open(std::string(GetApplicationDirectory()) + path);
    if (!file) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Host: to one joined player. False if they're gone.
static bool SendTo(NetPeer& p, NetMsg type, const void* data, size_t len) {
    return NetSendMessage(p.sock, type, data, (uint32_t)len);
}

// Input on the wire: move as a float, then the buttons as bits.
struct WireInput {
    float move;
    float depth;
    uint8_t buttons;
};
enum : uint8_t { B_JUMP = 1, B_GRIP = 2, B_INTERACT_PRESSED = 4, B_INTERACT_HELD = 8, B_USE_PRESSED = 16, B_USE_HELD = 32 };

static WireInput Pack(const PlayerInput& in) {
    WireInput w = { in.move, in.depth, 0 };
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
    b.players = (uint8_t)(1 + net.peers.size());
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

static void ReadInput(const std::vector<uint8_t>& payload, PlayerInput& in) {
    if (payload.size() != sizeof(WireInput)) return;
    WireInput w;
    memcpy(&w, payload.data(), sizeof(w));
    in.move = std::isfinite(w.move) ? fmaxf(-1.0f, fminf(1.0f, w.move)) : 0.0f;
    in.depth = std::isfinite(w.depth) ? fmaxf(-1.0f, fminf(1.0f, w.depth)) : 0.0f;
    in.gripHeld = w.buttons & B_GRIP;
    in.interactHeld = w.buttons & B_INTERACT_HELD;
    in.useHeld = w.buttons & B_USE_HELD;
    // Presses add up until the game uses them, so none get lost between frames.
    in.jumpPressed |= (w.buttons & B_JUMP) != 0;
    in.interactPressed |= (w.buttons & B_INTERACT_PRESSED) != 0;
    in.usePressed |= (w.buttons & B_USE_PRESSED) != 0;
}

static void UpdateHostStatus(NetPlay& net) {
    int n = (int)net.peers.size();
    if (n == 0) net.status = "Hosting at " + net.address + " - waiting for players";
    else net.status = "Online at " + net.address + ": " + std::to_string(n) + (n == 1 ? " player" : " players") + " joined";
}

void NetHostPoll(NetPlay& net, Game& g, float frameTime) {
    net.beaconTimer -= frameTime;
    if (net.beaconTimer <= 0.0f) {  // "a game is here" on the local network
        net.beaconTimer = NET_BEACON_INTERVAL;
        SendBeacon(net);
    }
    // Newcomers (up to 3 join; then the game is full).
    NetSocket s;
    while (NetAccept(net.listener, s)) {
        if ((int)net.peers.size() >= MAX_PLAYERS - 1) {
            NetSendMessage(s, MSG_FULL, nullptr, 0);
            NetClose(s);
            continue;
        }
        NetPeer p;
        p.sock = s;
        p.id = net.nextId++;
        p.seat = -1;  // told below
        uint32_t hello[2] = { NET_PROTOCOL_VERSION, SnapshotLayoutId() };
        if (SendTo(p, MSG_HELLO, hello, sizeof(hello))) net.peers.push_back(p);
        else NetClose(p.sock);
    }
    // Their input; anyone who left is dropped.
    for (size_t i = 0; i < net.peers.size();) {
        NetPeer& p = net.peers[i];
        bool alive = NetReceive(p.sock, p.inbox);
        uint8_t type;
        std::vector<uint8_t> payload;
        int seat = (int)i + 1;
        while (NetNextMessage(p.inbox, type, payload))
            if (type == MSG_INPUT) ReadInput(payload, g.remoteInput[seat]);
        if (!alive) { NetClose(p.sock); net.peers.erase(net.peers.begin() + (long)i); }
        else i++;
    }
    // Seats in join order: 1, 2, 3. Tell anyone whose seat changed.
    g.remotePlayers = (int)net.peers.size();
    for (size_t i = 0; i < net.peers.size(); i++) {
        NetPeer& p = net.peers[i];
        int seat = (int)i + 1;
        g.remoteIds[i] = p.id;
        if (p.seat != seat) {
            if (p.seat > 0) g.remoteInput[seat] = g.remoteInput[p.seat];  // their input moves along
            p.seat = seat;
            uint8_t b = (uint8_t)seat;
            SendTo(p, MSG_WELCOME, &b, 1);
        }
    }
    for (int seat = g.remotePlayers + 1; seat < MAX_PLAYERS; seat++) g.remoteInput[seat] = PlayerInput{};
    net.connected = !net.peers.empty();
    UpdateHostStatus(net);
}

void NetHostSend(NetPlay& net, const Game& g, const std::string& levelPath, float frameTime) {
    if (net.peers.empty()) return;
    net.sendTimer += frameTime;
    bool snapshotDue = !levelPath.empty() && net.sendTimer >= NET_SNAPSHOT_INTERVAL;
    std::vector<uint8_t> snap;
    for (size_t i = 0; i < net.peers.size();) {
        NetPeer& p = net.peers[i];
        bool ok = true;
        if (!p.levelSent || levelPath != p.sentLevel) {
            // The path, then the whole level file: the joined player may not have
            // that file (yet), or have an older version of it.
            std::string msg = levelPath;
            if (!levelPath.empty()) { msg += '\0'; msg += LevelFileText(levelPath); }
            ok = SendTo(p, MSG_LEVEL, msg.data(), msg.size());
            p.sentLevel = levelPath;
            p.levelSent = true;
            snapshotDue = !levelPath.empty();  // a snapshot right after a new level
        }
        if (ok && snapshotDue) {
            if (snap.empty()) snap = SaveSnapshot(g);
            ok = SendTo(p, MSG_SNAPSHOT, snap.data(), snap.size());
        }
        if (!ok) { NetClose(p.sock); net.peers.erase(net.peers.begin() + (long)i); }  // gone: seats are redone next poll
        else i++;
    }
    if (snapshotDue) net.sendTimer = fmodf(net.sendTimer, NET_SNAPSHOT_INTERVAL);
    net.connected = !net.peers.empty();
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
        } else if (type == MSG_WELCOME && payload.size() == 1) {
            net.mySeat = payload[0];
        } else if (type == MSG_FULL) {
            Disconnect(net, "That game is full (4 players)");
            net.retryTimer = 5.0f;
        } else if (type == MSG_LEVEL && net.helloOk) {
            std::string msg(payload.begin(), payload.end());
            size_t split = msg.find('\0');
            net.level = msg.substr(0, split);
            std::string text = split == std::string::npos ? "" : msg.substr(split + 1);
            net.haveSnapshot = false;
            if (!net.level.empty()) {
                Level level;
                if (!text.empty() && ParseLevel(level, text)) InitGameFromLevel(g, level);  // the host's level, as sent
                else InitGame(g, net.level.c_str());  // (couldn't send it: our own copy of the file)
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
    in.depth = fabsf(a.depth) >= fabsf(b.depth) ? a.depth : b.depth;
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
    g.p1.controls = { KEY_A, KEY_D, KEY_SPACE, KEY_LEFT_SHIFT, KEY_Q, 0, KEY_E, KEY_W, KEY_S };
    g.p2.controls = { KEY_LEFT, KEY_RIGHT, KEY_RIGHT_SHIFT, KEY_SLASH, KEY_PERIOD, 1, KEY_ENTER, KEY_UP, KEY_DOWN };
}

void DrawNetStatus(const NetPlay& net) {
    if (net.role == NetRole::Off) return;
    std::string clientText = "Online: you are player " + std::to_string(net.mySeat + 1);
    const char* text = net.role == NetRole::Host ? net.status.c_str()
                                                 : (net.connected ? clientText.c_str() : net.status.c_str());
    int w = MeasureUI(text, 18);
    int x = cfg::SCREEN_W - w - 16, y = cfg::SCREEN_H - 30;
    DrawRectangle(x - 8, y - 4, w + 16, 26, Fade(BLACK, 0.45f));
    DrawUI(text, x, y, 18, net.connected ? Color{ 140, 230, 140, 255 } : Color{ 240, 220, 140, 255 });
}

void NetShutdown(NetPlay& net) {
    for (NetPeer& p : net.peers) NetClose(p.sock);
    net.peers.clear();
    NetClose(net.peer);
    NetClose(net.listener);
    NetClose(net.beacon);
    net.connected = false;
}
