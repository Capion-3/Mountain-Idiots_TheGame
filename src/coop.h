#pragma once
// What the two players do to each other: they're solid (you can stand on
// your partner's head), a tap of the push/grab button shoves your partner
// up and away, and holding it grabs them by the hand.

#include "chain.h"
#include "player.h"

// Once per gameplay step, before the physics substeps: decides push / grab.
// Each player acts on the nearest other one.
void UpdateCoop(const PlayerList& players, float dt);

// Once per step, after UpdateCoop: an anchored player holding push/grab with
// the partner out of reach reels the chain in; otherwise it pays back out.
// chains[k] links players k and k+1 (count - 1 chains).
void UpdateHaul(Chain* const* chains, const PlayerList& players, float dt);

// Inside each substep:
void SolveGrab(const PlayerList& players);     // keeps a grabbed partner at hand distance

// Standing still on your partner's head moves you along with them. Before the
// collisions in each substep.
void CarryRider(Player& p1, Player& p2);

// The players can't overlap. Returns whether they touched, and the direction
// from p1 to p2, for LimitPlayerSeparation.
struct PlayerTouch { bool touching = false; Vector2 normal = { 0.0f, 0.0f }; };
PlayerTouch CollidePlayers(Player& p1, Player& p2);

// After velocities are rebuilt: a deep overlap is pushed out in position,
// which would turn into a huge launch speed. Cap how fast they fly apart.
void LimitPlayerSeparation(Player& p1, Player& p2, const PlayerTouch& touch);

void DrawCoop(const PlayerList& players, Chain* const* chains);  // arms while grabbing / hauling
