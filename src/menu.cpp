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

// Menu layout (shared by drawing and mouse hit-testing).
static constexpr int ROWS = 9, ROW_H = 44, ROW_TOP = 240, ROW_W = 420;

// First visible row: keeps the scroll position unless the selection is outside it.
static int FirstVisible(const Menu& m) {
    int count = (int)m.levels.size();
    int first = std::clamp(m.scroll, std::max(0, m.selected - ROWS + 1), std::max(0, m.selected));
    return std::clamp(first, 0, std::max(0, count - ROWS));
}

bool MenuRowRect(const Menu& m, int i, int screenW, Rectangle& out) {
    int first = FirstVisible(m);
    if (i < first || i >= std::min((int)m.levels.size(), first + ROWS)) return false;
    out = { (float)(screenW - ROW_W) / 2, (float)(ROW_TOP + (i - first) * ROW_H - 6), (float)ROW_W, (float)ROW_H };
    return true;
}

int StepMenu(Menu& m, bool up, bool down, bool confirm) {
    int count = (int)m.levels.size();
    if (count == 0) return -1;
    if (up)   m.selected = (m.selected + count - 1) % count;
    if (down) m.selected = (m.selected + 1) % count;
    m.scroll = FirstVisible(m);
    return confirm ? m.selected : -1;
}

int StepMenuMouse(Menu& m, Vector2 mouse, bool mouseMoved, bool clicked, float wheel, int screenW) {
    if (m.levels.empty()) return -1;
    if (wheel != 0.0f) StepMenu(m, wheel > 0.0f, wheel < 0.0f, false);
    int first = FirstVisible(m);
    for (int i = first; i < std::min((int)m.levels.size(), first + ROWS); i++) {
        Rectangle row;
        if (!MenuRowRect(m, i, screenW, row) || !CheckCollisionPointRec(mouse, row)) continue;
        if (mouseMoved || clicked) m.selected = i;
        if (clicked) return i;
    }
    return -1;
}

int UpdateMenu(Menu& m, int screenW) {
    bool up   = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    bool down = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    bool go   = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
    int pick = StepMenu(m, up, down, go);
    if (pick >= 0) return pick;
    Vector2 delta = GetMouseDelta();
    return StepMenuMouse(m, GetMousePosition(), delta.x != 0.0f || delta.y != 0.0f,
                         IsMouseButtonPressed(MOUSE_BUTTON_LEFT), GetMouseWheelMove(), screenW);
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

    for (int i = 0; i < (int)m.levels.size(); i++) {
        Rectangle row;
        if (!MenuRowRect(m, i, screenW, row)) continue;
        bool sel = i == m.selected;
        const char* label = m.levels[i].name.c_str();
        int w = MeasureText(label, 32);
        if (sel) DrawRectangleRounded(row, 0.3f, 6, Fade(WHITE, 0.6f));
        DrawText(label, (screenW - w) / 2, (int)row.y + 6, 32, sel ? (Color){ 220, 70, 60, 255 } : ink);
    }
    int first = FirstVisible(m);
    if (first > 0) DrawText("^", screenW / 2 - 6, ROW_TOP - 34, 24, DARKGRAY);
    if (first + ROWS < (int)m.levels.size()) DrawText("v", screenW / 2 - 6, ROW_TOP + ROWS * ROW_H, 24, DARKGRAY);

    const char* help = "Klik eller Enter: spil     Op/ned, W/S eller scroll: vaelg     M i spillet: tilbage hertil";
    DrawText(help, (screenW - MeasureText(help, 20)) / 2, screenH - 50, 20, DARKGRAY);
}
