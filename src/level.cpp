#include "level.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

static const char* FALLBACK_LEVEL =
    "..........G.....\n"
    "......#######...\n"
    "................\n"
    "..####......###.\n"
    "................\n"
    ".......S........\n"
    "################\n";

bool ParseLevel(Level& level, const std::string& text) {
    std::vector<std::string> lines, directives;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        if (!line.empty() && line[0] == ';') continue;
        if (!line.empty() && line[0] == '@') { directives.push_back(line); continue; }
        lines.push_back(line);
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();

    Level out;
    out.height = (int)lines.size();
    for (const std::string& l : lines) out.width = std::max(out.width, (int)l.size());
    out.tiles.assign((size_t)out.width * out.height, '.');

    int starts = 0;
    for (int row = 0; row < out.height; row++) {
        for (int col = 0; col < (int)lines[row].size(); col++) {
            char c = lines[row][col];
            Vector2 center = { col * TILE + TILE * 0.5f, row * TILE + TILE * 0.5f };
            switch (c) {
                case '#': case '~': case '%': case '^': case 'v':
                    out.tiles[(size_t)row * out.width + col] = c; break;
                case '*': out.gems.push_back(center); break;
                case 'S': out.start = center; starts++; break;
                case 'C': out.checkpoints.push_back(center); break;
                case 'G': out.goal = { col * TILE, row * TILE, TILE, TILE }; out.hasGoal = true; break;
                case 'K': out.kaboomerSpawns.push_back(center); break;
                case 'P': out.plantSpawns.push_back(center); break;
                case 'J': out.padSpawns.push_back(center); break;
                case 'B': out.bowSpawns.push_back(center); break;
                case 'W': out.whipSpawns.push_back(center); break;
                case 'M': out.gullLanes.push_back(center); break;
                case 'w': out.wolfSpawns.push_back(center); break;
                case 'T': case 'b': case 'o': case '>': case 'm': case 'g': case 'c': case 'i': case 'f':
                    out.decorations.push_back({ c, center }); break;
                default: break;  // '.' and unknown characters are air
            }
        }
    }
    if (starts != 1) return false;
    for (const std::string& d : directives) {
        std::istringstream ds(d.substr(1));
        std::string key, value;
        ds >> key;
        std::getline(ds >> std::ws, value);  // the rest of the line
        if (value.empty()) continue;
        if (key == "theme") out.theme = value;
        else if (key == "background") {
            std::istringstream vs(value);
            vs >> out.background;
            int n;
            while (vs >> n) out.backgroundLayers.push_back(n);
        }
        else if (key == "pay") out.pay = std::atoi(value.c_str());
        else if (key == "par") out.parTime = (float)std::atof(value.c_str());
        else if (key == "stars") out.starsNeeded = std::atoi(value.c_str());
        else if (key == "job") out.job = value;
        else if (key == "client") out.client = value;
        else if (key == "quote") out.quote = value;
        else if (key == "review1") out.review[0] = value;
        else if (key == "review2") out.review[1] = value;
        else if (key == "review3") out.review[2] = value;
        else if (key == "yeti") out.yetiOff = value == "off";
        else if (key == "cargo") out.cargo = value;
        else if (key == "hint") {
            std::istringstream vs(value);
            int c, r;
            std::string t;
            if (vs >> c >> r && std::getline(vs >> std::ws, t))
                out.hints.push_back({ { c * TILE + TILE * 0.5f, r * TILE + TILE * 0.5f }, t });
        }
    }
    level = out;
    return true;
}

bool LoadLevel(Level& level, const char* path) {
    std::ifstream file(path);
    if (!file && path[0] != '/') {
        // Started from somewhere else (e.g. double-clicked in Finder):
        // look next to the game binary instead of in the current folder.
        file.open(std::string(GetApplicationDirectory()) + path);
    }
    if (!file) {
        TraceLog(LOG_WARNING, "LEVEL: could not open '%s' - using the fallback level", path);
        ParseLevel(level, FALLBACK_LEVEL);
        return false;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    if (!ParseLevel(level, buffer.str())) {
        TraceLog(LOG_WARNING, "LEVEL: '%s' must have exactly one S - using the fallback level", path);
        ParseLevel(level, FALLBACK_LEVEL);
        return false;
    }
    return true;
}

bool IsSolidTile(const Level& level, int col, int row) {
    char t = TileAt(level, col, row);
    return t == '#' || t == '~' || t == '%';
}

char TileAt(const Level& level, int col, int row) {
    // Outside the level there is only air: no invisible walls, an abyss below.
    if (row < 0 || row >= level.height || col < 0 || col >= level.width) return '.';
    return level.tiles[(size_t)row * level.width + col];
}

bool IsHazardTile(const Level& level, int col, int row) {
    char t = TileAt(level, col, row);
    return t == '^' || t == 'v';
}

bool IsIceTile(const Level& level, int col, int row) { return TileAt(level, col, row) == '~'; }

bool IsSolidAt(const Level& level, Vector2 point) {
    return IsSolidTile(level, (int)std::floor(point.x / TILE), (int)std::floor(point.y / TILE));
}

// Finds one rock tile overlapping the box and returns the shortest push out
// of it that does not go into a neighbouring rock tile. False if none overlap.
static bool FindPush(const Level& level, Rectangle box, float& dx, float& dy) {
    const float eps = 0.001f;
    int c0 = (int)std::floor(box.x / TILE), c1 = (int)std::floor((box.x + box.width - eps) / TILE);
    int r0 = (int)std::floor(box.y / TILE), r1 = (int)std::floor((box.y + box.height - eps) / TILE);
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (!IsSolidTile(level, c, r)) continue;
            float tl = c * TILE, tr = tl + TILE, tt = r * TILE, tb = tt + TILE;
            float best = INFINITY;
            dx = dy = 0;
            // A push is only allowed if the neighbouring tile in that direction is open.
            auto consider = [&](bool open, float px, float py) {
                float d = fabsf(px) + fabsf(py);
                if (open && d < best) { best = d; dx = px; dy = py; }
            };
            consider(!IsSolidTile(level, c - 1, r), tl - (box.x + box.width), 0);  // push left
            consider(!IsSolidTile(level, c + 1, r), tr - box.x, 0);                // push right
            consider(!IsSolidTile(level, c, r - 1), 0, tt - (box.y + box.height)); // push up
            consider(!IsSolidTile(level, c, r + 1), 0, tb - box.y);                // push down
            if (best == INFINITY) { dx = 0; dy = tt - (box.y + box.height); }  // buried: push up
            return true;
        }
    }
    return false;
}

Contact CollideBox(const Level& level, Vector2& pos, Vector2& vel, Vector2 size) {
    for (int iter = 0; iter < 8; iter++) {
        Rectangle box = { pos.x - size.x * 0.5f, pos.y - size.y * 0.5f, size.x, size.y };
        float dx, dy;
        if (!FindPush(level, box, dx, dy)) break;
        pos.x += dx;
        pos.y += dy;
        if ((dx > 0 && vel.x < 0) || (dx < 0 && vel.x > 0)) vel.x = 0;
        if ((dy > 0 && vel.y < 0) || (dy < 0 && vel.y > 0)) vel.y = 0;
    }

    const float hx = size.x * 0.5f, hy = size.y * 0.5f, inset = 2.0f;
    auto any = [&](Vector2 a, Vector2 b, Vector2 c) {
        return IsSolidAt(level, a) || IsSolidAt(level, b) || IsSolidAt(level, c);
    };
    Contact ct;
    ct.grounded  = any({ pos.x - hx + inset, pos.y + hy + 1 }, { pos.x, pos.y + hy + 1 }, { pos.x + hx - inset, pos.y + hy + 1 });
    ct.ceiling   = any({ pos.x - hx + inset, pos.y - hy - 1 }, { pos.x, pos.y - hy - 1 }, { pos.x + hx - inset, pos.y - hy - 1 });
    ct.wallLeft  = any({ pos.x - hx - 1, pos.y - hy + inset }, { pos.x - hx - 1, pos.y }, { pos.x - hx - 1, pos.y + hy - inset });
    ct.wallRight = any({ pos.x + hx + 1, pos.y - hy + inset }, { pos.x + hx + 1, pos.y }, { pos.x + hx + 1, pos.y + hy - inset });
    return ct;
}
