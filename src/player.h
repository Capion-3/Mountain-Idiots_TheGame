#pragma once

#include "config.h"
#include "gear.h"

#include "level.h"
#include "physics.h"
#include "raylib.h"

// What a player wants to do this frame (from keyboard/gamepad, or a test script).
struct PlayerInput {
    float move        = 0.0f;   // -1 .. 1
    bool  jumpPressed = false;  // pressed this frame
    bool  gripHeld    = false;
    bool  interactPressed = false;  // push/grab button pressed this frame
    bool  interactHeld    = false;
    bool  usePressed  = false;  // use item (bow / whip)
    bool  useHeld     = false;
    float depth       = 0.0f;   // -1 (towards the front) .. 1 (further back)
};

enum class ItemKind { None = 0, Bow, Whip };

struct PlayerControls {
    KeyboardKey left, right, jump, grip, interact;
    int gamepad;  // used if a gamepad with this index is connected
    KeyboardKey use;
    KeyboardKey back = KEY_NULL, front = KEY_NULL;  // walk into / out of the screen
};

struct Player {
    Body     body;
    Contacts contacts;           // from the last physics step
    bool     gripping = false;
    bool     justFarted = false;    // did a fart double jump this step (for the cloud)
    int      farts = 0;             // double jumps left (eat cabbage to get more)
    bool     airJumpUsed = false;   // one fart jump per time in the air
    Vector2  gripPos  = {};
    float    jumpBuffer = 0.0f;
    float    regripCooldown = 0.0f;
    float    stamina = 1.0f;        // 0..1, spent hanging/climbing off the ground
    bool     climbing = false;      // moving up a wall this step (for drawing)
    bool     hauling = false;       // reeling in the chain this step
    bool     needGripRelease = false; // after swinging over a wall top: let go of grip once before re-gripping
    // Push (tap) / grab (hold), see coop.cpp
    bool     interactPending = false;  // pressed since the last step
    bool     interactArmed = false;    // button went down and is being timed
    float    interactHeldTime = 0.0f;
    bool     grabbing = false;
    float    grabDist = 0.0f;          // hand distance kept while grabbing
    // Items (items.cpp)
    ItemKind item = ItemKind::None;
    int      itemUses = 0;
    bool     usePending = false;   // use pressed since the last step
    bool     aiming = false;       // holding use with the bow
    float    aimTime = 0.0f;
    bool     swinging = false;     // hanging from a rope arrow or the whip
    bool     swingFromWhip = false;
    Vector2  swingAnchor = {};
    float    swingLength = 0.0f;
    float    scale = 1.0f;         // 1 normal; 1/3 while squished by a yeti stomp
    float    squishTime = 0.0f;
    int      grabTarget = -1;      // which player (index) I'm holding on to while grabbing    // > 0: squished, counting down
    PlayerInput    input;        // latest input
    PlayerControls controls;
    Color    color;
    int      skin = 0;     // which character it looks like (Skin in sprites.h)
    int      facing = 1;   // -1 left, +1 right (last direction walked)
    Gear     gear;         // Idiot Expeditions upgrades (Josefine), default = none
};

PlayerInput ReadPlayerInput(const PlayerControls& controls);

void ResetPlayer(Player& p, Vector2 pos);

// Feed this frame's input in (jumps are buffered until a step can use them).
void SetPlayerInput(Player& p, const PlayerInput& in);

// Once per gameplay step, before the physics substeps: grip, jump, walk/steer.
// Up to 4 players, chained in one line: P1-P2-P3-P4.
constexpr int MAX_PLAYERS = 4;

// The players in the game right now (2..4), for code that treats them all alike.
struct PlayerList {
    Player* p[MAX_PLAYERS] = {};
    int count = 0;
    Player& operator[](int i) const { return *p[i]; }
};

// The player's box size right now (smaller while squished).
inline float PlayerSize(const Player& p) { return cfg::PLAYER_SIZE * p.scale; }

// chainTaut: the chain is pulled tight, so in the air we're swinging on it.
void PlayerPreStep(Player& p, const Level& level, bool chainTaut, float dt);

// Inside each substep, after the chain solve.
void CollidePlayer(Player& p, const Level& level);

void DrawPlayer(const Player& p);
