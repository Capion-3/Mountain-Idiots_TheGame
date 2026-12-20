#pragma once

#include <vector>

#include "chain.h"
#include "effects.h"
#include "enemy.h"
#include "mountain.h"
#include "gull.h"
#include "items.h"
#include "pad.h"
#include "wolf.h"
#include "yeti.h"
#include "plant.h"
#include "rocks.h"
#include "van.h"
#include "player.h"

// Seat owners: who controls a player.
constexpr int SEAT_NOBODY  = -1;
constexpr int SEAT_P1_KEYS = 0;     // WASD (+ gamepad 1)
constexpr int SEAT_P2_KEYS = 1;     // arrows (+ gamepad 2)
constexpr int SEAT_GAMEPAD = 10;    // + gamepad index (2 or 3: the 3rd and 4th gamepad)
constexpr int SEAT_REMOTE  = 100;   // + remote id (someone who joined over the network)

struct Game {
    Mountain mountain;  // Josefine: level tiles, camera, checkpoints, goal, timer
    Player   p1, p2;
    Player   p3, p4;            // players 3 and 4, when playerCount says so
    int      playerCount = 2;   // 2..4, all in one long chain: P1-P2-P3-P4
    Chain    chain;             // P1-P2
    Chain    chain23, chain34;  // P2-P3, P3-P4
    std::vector<Kaboomer> kaboomers;
    std::vector<Plant> plants;  // cabbage: eat it for fart double jumps
    Pads     pads;      // jump pads: land on one to get launched
    Items    items;     // bow and whip pickups, arrows
    Gulls    gulls;     // seagulls flying past, dropping fart bombs
    Wolves   wolves;    // wolves ('w') that hunt you when they see you
    Yetis    yetis;     // a yeti shows up now and then and yeets you
	Rock rock; 
    Van      van;       // drops you off when a level starts (StartVan)
    Effects  effects;   // fart clouds (visual only)
    float    accumulator = 0.0f;
    bool     debug = false;
    bool     showControls = true;  // controls hint at the top (Settings)
    // Who plays which player ("seat"): P1 here on the keyboard; then the players
    // who joined over the network (netplay.*); P2 on this keyboard if nobody
    // joined; then gamepads 3 and 4. See UpdateSeats.
    int         remotePlayers = 0;                 // seats 1..remotePlayers are played from other computers
    int         remoteIds[MAX_PLAYERS - 1] = {};   // who they are (stays the same if their seat changes)
    PlayerInput remoteInput[MAX_PLAYERS];          // their latest input; presses gathered until used
    int         seatOwner[MAX_PLAYERS] = { SEAT_P1_KEYS, SEAT_P2_KEYS, SEAT_NOBODY, SEAT_NOBODY };
};

// Player i (0..3) and chain k (links player k and k+1).
Player&       PlayerAt(Game& g, int i);
const Player& PlayerAt(const Game& g, int i);
Chain&        ChainAt(Game& g, int k);
const Chain&  ChainAt(const Game& g, int k);
// All players in the game now, for systems that treat them alike.
PlayerList    Players(Game& g);
PlayerList    Players(const Game& g);  // (only read from it)

// Changes how many play (2..4). A new player appears next to the last one in
// the chain (and gets chained to them); leaving players just disappear.
void SetPlayerCount(Game& g, int count);
// Players 3 and 4 get looks that players 1 and 2 don't have.
void GiveFreeSkins(Game& g);

void InitGame(Game& g, const char* levelPath);
void InitGameFromLevel(Game& g, const Level& level);  // for tests

// Puts both players (and the enemies) back at the current respawn point.
void ResetGame(Game& g);

// One fixed gameplay step (cfg::FIXED_DT). No window needed, so tests can run it.
void StepGame(Game& g);

// Per rendered frame: reads input, runs as many fixed steps as needed, then
// lets the mountain update the camera, checkpoints and falls.
void UpdateGame(Game& g, float frameTime);

// A remote seat's input for this frame; clears the gathered presses (jump,
// grab, use) so each press counts once.
PlayerInput TakeRemoteInput(Game& g, int seat);

// Decides who plays which player and how many play: P1, the remote players,
// P2 on the keyboard if nobody joined, then the extra gamepads (index 2, 3)
// that are connected. Someone whose seat number changes keeps their own
// player (position, look...). Newcomers appear next to the last player.
void UpdateSeats(Game& g, const bool gamepadConnected[MAX_PLAYERS]);
void DrawGame(const Game& g);
