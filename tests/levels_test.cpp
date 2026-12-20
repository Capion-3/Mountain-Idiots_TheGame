// Checks every levels/levelN.txt: only known characters, and the goal and every
// checkpoint can be reached from the start with a rough movement model:
//   jump up to 3 tiles up and 4 across, drop down (not out of the level),
//   climb rock walls (not ice) up to 10 tiles, jump pads launch up to 8 tiles.
// Farts and being hauled up by your partner are NOT counted, so a level must be
// beatable without them. The model ignores head room, so it is a sanity check,
// not a proof: play the level too.
#include "check.h"
#include "../src/level.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <queue>
#include <set>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

static const std::string KNOWN = "#.SCGKPJTbo>mg^v%~*BWMwcif";  // + Bastian: bow, whip, seagull lane, wolf; + cave: crystal c, stalactite i; yeti tracks f

static std::vector<fs::path> LevelFiles() {
    std::vector<fs::path> out;
    for (const auto& e : fs::directory_iterator("levels"))
        if (e.path().extension() == ".txt" && e.path().filename().string().rfind("level", 0) == 0)
            out.push_back(e.path());
    return out;
}

static bool Standable(const Level& l, int c, int r) {
    if (c < 0 || c >= l.width || r < 0 || r >= l.height) return false;
    if (IsSolidTile(l, c, r) || IsHazardTile(l, c, r)) return false;
    return IsSolidTile(l, c, r + 1);
}

static bool HasPad(const Level& l, int c, int r) {
    for (Vector2 p : l.padSpawns)
        if ((int)(p.x / TILE) == c && (int)(p.y / TILE) == r) return true;
    return false;
}

using Cell = std::pair<int, int>;

static std::set<Cell> Reachable(const Level& l) {
    std::set<Cell> seen;
    std::queue<Cell> q;
    Cell s = { (int)(l.start.x / TILE), (int)(l.start.y / TILE) };
    q.push(s);
    seen.insert(s);
    auto visit = [&](int c, int r) {
        if (Standable(l, c, r) && seen.insert({ c, r }).second) q.push({ c, r });
    };
    while (!q.empty()) {
        auto [c, r] = q.front();
        q.pop();
        // Jumps and drops.
        for (int dc = -6; dc <= 6; dc++) {
            for (int dr = -3; dr <= l.height; dr++) {
                int up = -dr;
                int maxDx = up >= 3 ? 3 : (up > 0 ? 4 : 5 + std::max(0, dr) / 2);
                if (std::abs(dc) <= maxDx) visit(c + dc, r + dr);
            }
        }
        // Jump pads.
        if (HasPad(l, c, r))
            for (int dc = -4; dc <= 4; dc++)
                for (int dr = -8; dr <= 0; dr++) visit(c + dc, r + dr);
        // Climbing a rock wall next to you, up to 10 tiles, onto its top.
        for (int side : { -1, 1 }) {
            int wc = c + side;
            if (!IsSolidTile(l, wc, r) || IsIceTile(l, wc, r)) continue;
            for (int k = 1; k <= 11; k++) {
                if (IsSolidTile(l, c, r - k) || IsHazardTile(l, c, r - k)) break;  // blocked overhead
                if (!IsSolidTile(l, wc, r - k)) { if (k - 1 <= 10) visit(wc, r - k); break; }
                if (IsIceTile(l, wc, r - k)) break;  // ice above: can't climb on
            }
        }
    }
    return seen;
}

static bool NearReached(const std::set<Cell>& seen, Vector2 center, int reachX) {
    int c = (int)(center.x / TILE), r = (int)(center.y / TILE);
    for (int dc = -reachX; dc <= reachX; dc++)
        if (seen.count({ c + dc, r })) return true;
    return false;
}

TEST(levels_use_only_known_characters) {
    for (const fs::path& p : LevelFiles()) {
        std::ifstream in(p);
        std::string line;
        int n = 0;
        while (std::getline(in, line)) {
            n++;
            if (line.empty() || line[0] == ';' || line[0] == '@') continue;
            for (char ch : line) {
                if (KNOWN.find(ch) == std::string::npos) {
                    std::printf("  %s line %d: unknown '%c'\n", p.string().c_str(), n, ch);
                    CHECK(false);
                }
            }
        }
    }
}

TEST(levels_can_be_finished) {
    std::vector<fs::path> files = LevelFiles();
    CHECK(files.size() >= 4);
    for (const fs::path& p : files) {
        Level l;
        CHECK(LoadLevel(l, p.string().c_str()));
        CHECK(l.hasGoal);
        std::set<Cell> seen = Reachable(l);
        Vector2 goal = { l.goal.x + TILE * 0.5f, l.goal.y + TILE * 0.5f };
        if (!NearReached(seen, goal, 2)) {
            std::printf("  %s: goal not reachable\n", p.string().c_str());
            CHECK(false);
        }
        for (Vector2 cp : l.checkpoints) {
            if (!NearReached(seen, cp, 1)) {
                std::printf("  %s: checkpoint at tile %d,%d not reachable\n", p.string().c_str(),
                            (int)(cp.x / TILE), (int)(cp.y / TILE));
                CHECK(false);
            }
        }
    }
}

// The test level (Josefine): one station for every thing in the game, in Free play only.
// When you add a new level character, put it in levels/playground.txt too.
TEST(playground_has_every_thing_and_is_not_a_job) {
    Level l;
    CHECK(LoadLevel(l, "levels/playground.txt"));
    std::ifstream f("levels/playground.txt");
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    for (char c : std::string("SCGKPJ^v%~*BWMwcf")) {
        bool found = false;
        std::istringstream in(text);
        std::string line;
        while (std::getline(in, line))
            if (!line.empty() && line[0] != ';' && line[0] != '@' && line.find(c) != std::string::npos) found = true;
        if (!found) std::printf("  playground.txt is missing '%c'\n", c);
        CHECK(found);
    }
    CHECK(text.find("@job") == std::string::npos);  // a test level, not a job
    CHECK(!l.yetiOff);                             // yetis on: test them too
}
