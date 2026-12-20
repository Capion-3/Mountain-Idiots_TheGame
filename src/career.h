// Idiot Expeditions (Josefine): the company's money, gear, crew and stars,
// what a finished job pays, and the save file. Pure logic, no window needed.
#pragma once

#include <map>
#include <string>

#include "level.h"
#include "sprites.h"

enum GearItem { GEAR_GLOVES, GEAR_BOOTS, GEAR_SPRING, GEAR_BACKPACK, GEAR_HELMET, GEAR_COUNT };
constexpr int GEAR_MAX_LEVEL = 3;

struct GearInfo {
    const char* key;    // used in the save file and for the icon file name
    const char* name;
    const char* perLevel;  // what each level does, shown in the shop
    int basePrice;         // level 1 price; each level costs basePrice * level
};
const GearInfo& GearInfoFor(int item);

// What the bought gear does to the players (shared by both: it's the company's gear).
struct Gear {
    float staminaDrain = 1.0f;  // gloves: x0.8 / 0.65 / 0.5
    float iceGrip = 0.0f;       // boots: 0.4 / 0.7 / 1.0 - pulls ice back towards normal ground
    float jump = 1.0f;          // spring boots: x1.05 / 1.10 / 1.15
    int startFarts = 0;         // cabbage backpack: 1 / 2 / 3
    float payBonus = 0.0f;      // lucky helmet: +0.1 / 0.2 / 0.3
};

struct Career {
    int money = 0;
    int gear[GEAR_COUNT] = {};
    bool hired[SKIN_COUNT] = { true, true, false, false, false, false };  // Rudy and Bo from the start
    std::map<std::string, int> stars;  // best stars per level file name (e.g. "level2.txt")
};

Gear GearFor(const Career& c);
int GearPrice(const Career& c, int item);  // price of the next level, 0 if maxed
bool BuyGear(Career& c, int item);

int HireCost(int skin);
bool Hire(Career& c, int skin);

void RecordStars(Career& c, const std::string& levelFile, int stars);
int TotalStars(const Career& c);
// Level N is unlocked when the company has enough stars (from the level's @stars).
bool JobUnlocked(const Career& c, int starsNeeded);

// One finished job, and what it pays.
struct JobResult {
    float time = 0.0f;
    int gems = 0, gemsTotal = 0, respawns = 0;
    int pay = 100;
    float parTime = 120.0f;
};
struct Payout {
    int summit = 0, gems = 0, time = 0, safety = 0, helmet = 0, total = 0;
    int stars = 0;   // summit, all gems, gold time
    int medal = 0;   // 2 gold, 1 silver, 0 none
};
constexpr int PAY_PER_GEM = 25, PAY_GOLD = 100, PAY_SILVER = 50, PAY_SAFETY = 60, PAY_SAFETY_PER_FALL = 15;
Payout ComputePayout(const JobResult& r, int helmetLevel);

// Save file: plain "key=value" lines. Missing file = a fresh company.
bool SaveCareer(const Career& c, const char* path);
bool LoadCareer(Career& c, const char* path);
