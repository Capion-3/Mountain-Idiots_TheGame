#pragma once
// Shared physics building blocks (position-based dynamics).

#include "config.h"
#include "level.h"
#include "raylib.h"

// A simulated point mass. invMass == 0 means immovable (e.g. a gripping player).
struct Body {
    Vector2 pos;
    Vector2 prev;  // position at the start of the substep
    Vector2 vel;
    float   invMass;
    float   z = cfg::DEPTH_MID;     // depth: 0 = front edge of the floor, cfg::DEPTH = back
    float   prevZ = cfg::DEPTH_MID;
    float   vz = 0.0f;
};

// Distance between two bodies, depth included.
float BodyDistance(const Body& a, const Body& b);
// Keep a depth on the floor (pad = how far the middle stays from the edges).
float ClampDepth(float z, float pad);
// Move a depth towards another one, at most `speed` px/s (monsters following you in and out).
float ChaseDepth(float z, float targetZ, float speed, float dt);
// Close enough in depth to hit / touch each other?
inline bool NearInDepth(float a, float b) { return a - b < cfg::DEPTH_HIT && b - a < cfg::DEPTH_HIT; }
// Where something at depth z is drawn: further back is higher up.
inline Vector2 Projected(Vector2 p, float z) { return { p.x, p.y - z * cfg::DEPTH_VIEW }; }

// Which sides of a box touched rock during a gameplay step (OR-ed over substeps).
struct Contacts {
    bool ground    = false;
    bool ceiling   = false;
    bool wallLeft  = false;  // rock on the left side
    bool wallRight = false;  // rock on the right side
    bool onPartner = false;  // standing on the other player's head
    bool carrying  = false;  // the other player is standing on my head
    float platformVx = 0.0f; // when onPartner: how fast the partner below moves sideways
    float platformVz = 0.0f; // ... and in depth
};

void IntegrateBody(Body& b, float h);       // gravity + move; stores prev
void UpdateBodyVelocity(Body& b, float h);  // vel = (pos - prev) / h

// After UpdateBodyVelocity: `before` is where the body was before being
// pushed out of rock / other players this substep, `stepVel` its velocity at
// the start of the whole step. Being pushed out may stop you, but must never
// make you faster than `maxSpeed` beyond that along the push. (A sub-pixel
// squeeze in a 1/1920 s substep would otherwise be 1000s of px/s, and a limit
// per substep would add up over 16 substeps.)
void LimitPushOutSpeed(Body& b, Vector2 before, Vector2 stepVel, float maxSpeed);

// Does this rectangle overlap any rock tile of the mountain?
bool RectHitsRock(const Level& level, Rectangle r);
// Like RectHitsRock, but ice doesn't count: you can't grip or climb on ice (Josefine).
bool RectHitsGrippable(const Level& level, Rectangle r);
// Any ice tile in the rectangle?
bool RectHitsIce(const Level& level, Rectangle r);

// Push a small circle out of rock (only toward open neighbouring tiles, so it
// never gets shoved into the next rock tile). Writes the push direction to
// *normal and how far it was pushed to *depth. Returns true on contact.
bool ResolvePointVsRock(const Level& level, Vector2& p, float radius, Vector2* normal, float* depth);

// --- Walking monsters at a ledge (wolves, the yeti) ---
// Is there ground just in front of a box (half width halfW, feet at `feet`) going dir (+1/-1)?
bool GroundAheadOf(const Level& level, Vector2 feet, float halfW, int dir);
// Ground to land on within maxTiles ahead, from 1 row up to 6 rows down (not a
// bottomless chasm)? landX gets the middle of that tile, landY its top.
bool FindLanding(const Level& level, Vector2 feet, int dir, int maxTiles, float* landX, float* landY);
// What to do at a ledge: leap across if there's a landing in reach (sets vel), else
// stop (returns false: don't walk on).
bool LeapOrStop(const Level& level, Vector2 pos, float halfH, float halfW, int dir, float jumpSpeed, int maxTiles, Vector2& vel);
