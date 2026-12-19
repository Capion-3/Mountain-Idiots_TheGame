#include "level.h"

#include <algorithm>
#include <cmath>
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
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && line[0] == ';') continue;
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
                case '#': out.tiles[(size_t)row * out.width + col] = '#'; break;
                case 'S': out.start = center; starts++; break;
                case 'C': out.checkpoints.push_back(center); break;
                case 'G': out.goal = { col * TILE, row * TILE, TILE, TILE }; out.hasGoal = true; break;
                default: break;  // '.' and unknown characters are air
            }
        }
    }
    if (starts != 1) return false;
    level = out;
    return true;
}

bool LoadLevel(Level& level, const char* path) {
    std::ifstream file(path);
    if (!file) {
        TraceLog(LOG_WARNING, "LEVEL: kunne ikke åbne '%s' - bruger nødbanen", path);
        ParseLevel(level, FALLBACK_LEVEL);
        return false;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    if (!ParseLevel(level, buffer.str())) {
        TraceLog(LOG_WARNING, "LEVEL: '%s' skal have præcis ét S - bruger nødbanen", path);
        ParseLevel(level, FALLBACK_LEVEL);
        return false;
    }
    return true;
}

bool IsSolidTile(const Level& level, int col, int row) {
    if (row < 0) return false;                       // open sky above the top
    if (col < 0 || col >= level.width) return true;  // walls at the sides
    if (row >= level.height) return true;            // rock below the bottom
    return level.tiles[(size_t)row * level.width + col] == '#';
}

bool IsSolidAt(const Level& level, Vector2 point) {
    return IsSolidTile(level, (int)std::floor(point.x / TILE), (int)std::floor(point.y / TILE));
}
