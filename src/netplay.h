#pragma once
// Network co-op (localhost or the local network), Bastian.
//
//   Main menu: "Host game" / "Join game", or from the command line:
//   ./mountainidiots --host            host: the normal game; P2 is whoever joins
//   ./mountainidiots --join 127.0.0.1  join: you play P2 on the host's game
//
// The host runs the whole game, exactly as when you play on one keyboard,
// and picks the level in the menus. The joined player only sends their keys
// and draws what the host sends back (a snapshot, ~60 times a second). So the
// two can never get out of sync, and nothing in the game has to be
// deterministic. The joined player can use either key set (WASD or arrows)
// or a gamepad.

#include <cstdint>
#include <string>
#include <vector>

#include "game.h"
#include "net.h"

enum class NetRole { Off, Host, Client };

// Message types (the first byte of every message).
enum NetMsg : uint8_t {
    MSG_HELLO = 1,     // host -> client on connect: protocol version + snapshot layout
    MSG_LEVEL = 2,     // host -> client: level path, '\0', the level file's text ("" = in the menus)
    MSG_INPUT = 3,     // client -> host: the joined player's input
    MSG_SNAPSHOT = 4,  // host -> client: the game to draw
    MSG_WELCOME = 5,   // host -> client: which player you are (seat 1..3)
    MSG_FULL = 6,      // host -> client: 4 players already, sorry
};

constexpr uint32_t NET_PROTOCOL_VERSION = 4;  // 3: depth, 4: the level file is sent along
constexpr float NET_SNAPSHOT_INTERVAL = 1.0f / 60.0f;

// A game found on the local network (from the host's announcements).
struct NetFoundGame {
    std::string ip;
    int port = NET_DEFAULT_PORT;
    std::string name;        // the host computer's name
    bool sameVersion = true; // false: rebuild before joining
    int players = 1;         // in the game now
    float age = 0.0f;        // seconds since it was last heard
};

// The join screen listens for hosts announcing themselves.
struct NetDiscovery {
    NetSocket sock;
    std::vector<NetFoundGame> games;
};
bool NetDiscoveryStart(NetDiscovery& d);
void NetDiscoveryUpdate(NetDiscovery& d, float frameTime);  // forgets games not heard for 3 s
void NetDiscoveryStop(NetDiscovery& d);

constexpr float NET_BEACON_INTERVAL = 0.5f;

// Host: one player who joined.
struct NetPeer {
    NetSocket sock;
    std::vector<uint8_t> inbox;
    int id = 0;                       // stays the same while connected
    int seat = 1;                     // which player they are (1..3), last told
    bool levelSent = false;
    std::string sentLevel;
};

struct NetPlay {
    NetRole role = NetRole::Off;
    int port = NET_DEFAULT_PORT;
    std::string host = "127.0.0.1";  // client: where to connect
    NetSocket listener, peer;         // host: listener; client: peer = the host
    std::vector<uint8_t> inbox;       // client
    bool connected = false;           // host: someone joined; client: connected to the host
    std::string status;               // a line to show on screen

    // Host
    std::vector<NetPeer> peers;       // the players who joined (up to 3), in seat order
    int nextId = 1;
    NetSocket beacon;                 // announces the game on the local network
    float beaconTimer = 0.0f;
    std::string address;              // this computer's address, shown on screen
    float sendTimer = 0.0f;

    // Client
    int mySeat = 1;                   // which player I am (from the host)
    bool helloOk = false;
    std::string level;                // the level the host is playing ("" = menus)
    bool haveSnapshot = false;
    float retryTimer = 0.0f;
    int snapshotsReceived = 0;
};

// From the command line: --host [port] or --join [address[:port]]. False if
// the arguments don't make sense (then usage is printed).
bool ParseNetArgs(int argc, char** argv, NetPlay& net);

// --- Host ---
bool NetHostStart(NetPlay& net);  // false if the port is taken
// Before UpdateGame: accepts a joining player, reads their input into the game.
void NetHostPoll(NetPlay& net, Game& g, float frameTime = 1.0f / 60.0f);
// After UpdateGame: tells the client which level is on and sends snapshots.
// `levelPath` is "" while the host is in the menus.
void NetHostSend(NetPlay& net, const Game& g, const std::string& levelPath, float frameTime);

// --- Client ---
// Connects (and reconnects), sends `input`, and applies what the host sends to `g`.
void NetClientUpdate(NetPlay& net, Game& g, const PlayerInput& input, float frameTime);
// Ready to draw: in a level and a snapshot has arrived.
bool NetClientCanDraw(const NetPlay& net);

// The joined player's keys: either key set or the first gamepad.
PlayerInput ReadJoinedInput(const Game& g);

// Gets a game ready to read the joined player's keys before the first level arrives.
void PrepareJoinedGame(Game& g);

// Small status line in the corner (host and client).
void DrawNetStatus(const NetPlay& net);

void NetShutdown(NetPlay& net);
