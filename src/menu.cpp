#include "menu.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

#include "raylib.h"

namespace fs = std::filesystem;

// Number in "level<N>.txt", or -1 for any other name.
static int LevelNumber(const std::string& fileName) {
    const std::string prefix = "level", suffix = ".txt";
    if (fileName.size() <= prefix.size() + suffix.size()) return -1;
    if (fileName.compare(0, prefix.size(), prefix) != 0) return -1;
    if (fileName.compare(fileName.size() - suffix.size(), suffix.size(), suffix) != 0) return -1;
    std::string digits = fileName.substr(prefix.size(), fileName.size() - prefix.size() - suffix.size());
    if (digits.empty() || digits.size() > 6) return -1;
    for (char c : digits) if (!std::isdigit((unsigned char)c)) return -1;
    return std::stoi(digits);
}

std::string LevelDisplayName(const std::string& fileName) {
    int n = LevelNumber(fileName);
    if (n >= 0) return "Level " + std::to_string(n);
    std::string name = fileName;
    if (name.size() > 4 && name.compare(name.size() - 4, 4, ".txt") == 0) name.resize(name.size() - 4);
    return "Testbane: " + name;
}

std::vector<LevelEntry> FindLevels(const char* dir) {
    fs::path folder = dir;
    std::error_code ec;
    if (!fs::is_directory(folder, ec) && folder.is_relative())
        folder = fs::path(GetApplicationDirectory()) / dir;  // double-clicked in Finder
    if (!fs::is_directory(folder, ec)) return {};

    struct Found { int number; std::string file; fs::path path; };
    std::vector<Found> found;
    for (const fs::directory_entry& e : fs::directory_iterator(folder, ec)) {
        if (!e.is_regular_file(ec) || e.path().extension() != ".txt") continue;
        std::string file = e.path().filename().string();
        found.push_back({ LevelNumber(file), file, e.path() });
    }
    std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) {
        bool an = a.number >= 0, bn = b.number >= 0;
        if (an != bn) return an;                       // numbered levels first
        if (an && a.number != b.number) return a.number < b.number;
        return a.file < b.file;
    });

    std::vector<LevelEntry> levels;
    for (const Found& f : found) levels.push_back({ f.path.string(), LevelDisplayName(f.file) });
    return levels;
}

void InitMenu(Menu& m, const char* dir) {
    std::string previous = m.levels.empty() ? "" : m.levels[m.selected].path;
    m.levels = FindLevels(dir);
    m.selected = 0;
    for (int i = 0; i < (int)m.levels.size(); i++)
        if (m.levels[i].path == previous) m.selected = i;
}

int StepMenu(Menu& m, bool up, bool down, bool confirm) {
    int count = (int)m.levels.size();
    if (count == 0) return -1;
    if (up)   m.selected = (m.selected + count - 1) % count;
    if (down) m.selected = (m.selected + 1) % count;
    return confirm ? m.selected : -1;
}

int UpdateMenu(Menu& m) {
    bool up   = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    bool down = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    bool go   = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
    return StepMenu(m, up, down, go);
}

void DrawMenu(const Menu& m, int screenW, int screenH) {
    ClearBackground({ 180, 215, 240, 255 });
    const Color ink = { 50, 50, 60, 255 };

    const char* title = "MOUNTAIN IDIOTS";
    DrawText(title, (screenW - MeasureText(title, 64)) / 2, 90, 64, ink);
    const char* sub = "Vaelg bane";
    DrawText(sub, (screenW - MeasureText(sub, 28)) / 2, 170, 28, DARKGRAY);

    if (m.levels.empty()) {
        const char* none = "Ingen baner fundet i levels/";
        DrawText(none, (screenW - MeasureText(none, 28)) / 2, screenH / 2, 28, MAROON);
        return;
    }

    // Show up to 9 rows around the selected level.
    const int rows = 9, rowH = 44, top = 240;
    int first = std::clamp(m.selected - rows / 2, 0, std::max(0, (int)m.levels.size() - rows));
    int last = std::min((int)m.levels.size(), first + rows);
    for (int i = first; i < last; i++) {
        int y = top + (i - first) * rowH;
        bool sel = i == m.selected;
        const char* label = m.levels[i].name.c_str();
        int w = MeasureText(label, 32);
        if (sel) DrawRectangle((screenW - w) / 2 - 24, y - 6, w + 48, 44, Fade(WHITE, 0.6f));
        DrawText(label, (screenW - w) / 2, y, 32, sel ? (Color){ 220, 70, 60, 255 } : ink);
    }

    const char* help = "Op/ned eller W/S: vaelg     Enter: spil     M i spillet: tilbage hertil";
    DrawText(help, (screenW - MeasureText(help, 20)) / 2, screenH - 50, 20, DARKGRAY);
}
