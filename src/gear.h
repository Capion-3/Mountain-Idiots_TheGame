// What the company's bought gear does to the players (Josefine). Both players
// share it. Bastian's player code reads these; career.cpp fills them in.
#pragma once

// What the bought gear does to the players (shared by both: it's the company's gear).
struct Gear {
    float staminaDrain = 1.0f;  // gloves: x0.8 / 0.65 / 0.5
    float iceGrip = 0.0f;       // boots: 0.4 / 0.7 / 1.0 - pulls ice back towards normal ground
    float jump = 1.0f;          // spring boots: x1.05 / 1.10 / 1.15
    int startFarts = 0;         // cabbage backpack: 1 / 2 / 3
    float payBonus = 0.0f;      // lucky helmet: +0.1 / 0.2 / 0.3
};
