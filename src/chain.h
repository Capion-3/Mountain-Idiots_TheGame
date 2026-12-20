#pragma once
// The chain is a string of small point masses joined by slightly elastic links
// (XPBD distance constraints). The two players are the heavy end links, so the
// chain pulls on them and they pull on it: hanging, swinging and dragging all
// come out of the same simulation.

#include <vector>

#include "config.h"
#include "level.h"
#include "physics.h"

struct Chain {
    std::vector<Body> links;          // the interior links (players are the two ends)
    float length = cfg::CHAIN_LENGTH; // current rest length: shorter while someone hauls it in
};

void ResetChain(Chain& c, Vector2 a, Vector2 b, float za = cfg::DEPTH_MID, float zb = cfg::DEPTH_MID);

// All of these run once per substep.
void IntegrateChain(Chain& c, float h);
void SolveChain(Chain& c, Body& a, Body& b, float h);
void CollideChain(Chain& c, const Level& level);
void UpdateChainVelocities(Chain& c, Body& a, Body& b, float h);

// Length along the links, and that relative to the rest length (1.0 = unstretched).
float ChainPathLength(const Chain& c, const Body& a, const Body& b);
float ChainStretch(const Chain& c, const Body& a, const Body& b);

void DrawChain(const Chain& c, const Body& a, const Body& b);
