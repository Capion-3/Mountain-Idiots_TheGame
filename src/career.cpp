#include "career.h"

#include <algorithm>
#include <fstream>
#include <sstream>

static const GearInfo GEAR[GEAR_COUNT] = {
    { "gloves",   "Climbing gloves",  "Stamina lasts 20% / 35% / 50% longer",        150 },
    { "boots",    "Spiked boots",     "40% / 70% / 100% less slippery on ice",       120 },
    { "spring",   "Spring boots",     "Jump 5% / 10% / 15% higher",                  200 },
    { "backpack", "Cabbage backpack", "Start with 1 / 2 / 3 farts",                  100 },
    { "helmet",   "Lucky helmet",     "+10% / 20% / 30% pay on every job",           250 },
};

const GearInfo& GearInfoFor(int item) { return GEAR[std::clamp(item, 0, GEAR_COUNT - 1)]; }

Gear GearFor(const Career& c) {
    static const float drain[4] = { 1.0f, 0.8f, 0.65f, 0.5f };
    static const float grip[4]  = { 0.0f, 0.4f, 0.7f, 1.0f };
    Gear g;
    g.staminaDrain = drain[std::clamp(c.gear[GEAR_GLOVES], 0, 3)];
    g.iceGrip = grip[std::clamp(c.gear[GEAR_BOOTS], 0, 3)];
    g.jump = 1.0f + 0.05f * std::clamp(c.gear[GEAR_SPRING], 0, 3);
    g.startFarts = std::clamp(c.gear[GEAR_BACKPACK], 0, 3);
    g.payBonus = 0.1f * std::clamp(c.gear[GEAR_HELMET], 0, 3);
    return g;
}

int GearPrice(const Career& c, int item) {
    int lvl = c.gear[item];
    return lvl >= GEAR_MAX_LEVEL ? 0 : GEAR[item].basePrice * (lvl + 1);
}

bool BuyGear(Career& c, int item) {
    int price = GearPrice(c, item);
    if (price == 0 || c.money < price) return false;
    c.money -= price;
    c.gear[item]++;
    return true;
}

int HireCost(int skin) {
    static const int cost[SKIN_COUNT] = { 0, 0, 300, 400, 500, 600 };
    return (skin >= 0 && skin < SKIN_COUNT) ? cost[skin] : 0;
}

bool Hire(Career& c, int skin) {
    if (skin < 0 || skin >= SKIN_COUNT || c.hired[skin] || c.money < HireCost(skin)) return false;
    c.money -= HireCost(skin);
    c.hired[skin] = true;
    return true;
}

void RecordStars(Career& c, const std::string& levelFile, int stars) {
    int& best = c.stars[levelFile];
    best = std::max(best, stars);
}

int TotalStars(const Career& c) {
    int total = 0;
    for (const auto& kv : c.stars) total += kv.second;
    return total;
}

bool JobUnlocked(const Career& c, int starsNeeded) { return TotalStars(c) >= starsNeeded; }

Payout ComputePayout(const JobResult& r, int helmetLevel) {
    Payout p;
    p.summit = r.pay;
    p.gems = r.gems * PAY_PER_GEM;
    if (r.time <= r.parTime) { p.time = PAY_GOLD; p.medal = 2; }
    else if (r.time <= r.parTime * 1.5f) { p.time = PAY_SILVER; p.medal = 1; }
    p.safety = std::max(0, PAY_SAFETY - PAY_SAFETY_PER_FALL * r.respawns);
    int sum = p.summit + p.gems + p.time + p.safety;
    p.helmet = sum * std::clamp(helmetLevel, 0, 3) / 10;
    p.total = sum + p.helmet;
    p.stars = 1 + (r.gems >= r.gemsTotal ? 1 : 0) + (p.medal == 2 ? 1 : 0);
    if (r.previousStars > 0 && p.stars <= r.previousStars) {
        p.replay = true;
        p.total /= 4;
    }
    return p;
}

bool SaveCareer(const Career& c, const char* path) {
    std::ofstream out(path);
    if (!out) return false;
    out << "money=" << c.money << "\n";
    for (int i = 0; i < GEAR_COUNT; i++) out << "gear." << GEAR[i].key << "=" << c.gear[i] << "\n";
    for (int i = 0; i < SKIN_COUNT; i++) out << "hired." << i << "=" << (c.hired[i] ? 1 : 0) << "\n";
    for (const auto& kv : c.stars) out << "stars." << kv.first << "=" << kv.second << "\n";
    out << "postcards=" << c.postcardsSeen << "\n";
    out << "intro=" << (c.introSeen ? 1 : 0) << "\n";
    return (bool)out;
}

bool LoadCareer(Career& c, const char* path) {
    c = Career{};
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        int value = std::atoi(line.c_str() + eq + 1);
        if (key == "money") c.money = value;
        else if (key == "postcards") c.postcardsSeen = std::max(0, value);
        else if (key == "intro") c.introSeen = value != 0;
        else if (key.rfind("gear.", 0) == 0) {
            for (int i = 0; i < GEAR_COUNT; i++)
                if (key == std::string("gear.") + GEAR[i].key) c.gear[i] = std::clamp(value, 0, GEAR_MAX_LEVEL);
        } else if (key.rfind("hired.", 0) == 0) {
            int skin = std::atoi(key.c_str() + 6);
            if (skin >= 0 && skin < SKIN_COUNT) c.hired[skin] = value != 0;
        } else if (key.rfind("stars.", 0) == 0) {
            c.stars[key.substr(6)] = std::clamp(value, 0, 3);
        }
    }
    return true;
}
