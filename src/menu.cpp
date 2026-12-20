#include "menu.h"
#include "font.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

#include "raylib.h"
#include "sprites.h"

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
    return "Test level: " + name;
}

std::vector<MenuItem> FindLevels(const char* dir) {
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

    std::vector<MenuItem> levels;
    for (const Found& f : found) levels.push_back({ f.path.string(), LevelDisplayName(f.file) });
    return levels;
}

void InitMenu(Menu& m, const char* dir) {
    std::string previous = m.items.empty() ? "" : m.items[m.selected].value;
    m.items = FindLevels(dir);
    m.selected = 0;
    for (int i = 0; i < (int)m.items.size(); i++)
        if (m.items[i].value == previous) m.selected = i;
}

// Menu layout (shared by drawing and mouse hit-testing).
static constexpr int ROWS = 9, ROW_H = 52, ROW_W = 520;

// First visible row: keeps the scroll position unless the selection is outside it.
static int FirstVisible(const Menu& m) {
    int count = (int)m.items.size();
    int first = std::clamp(m.scroll, std::max(0, m.selected - ROWS + 1), std::max(0, m.selected));
    return std::clamp(first, 0, std::max(0, count - ROWS));
}

bool MenuRowRect(const Menu& m, int i, int screenW, Rectangle& out) {
    int first = FirstVisible(m);
    if (i < first || i >= std::min((int)m.items.size(), first + ROWS)) return false;
    if (m.layoutW > 0) screenW = m.layoutW;
    out = { (float)(screenW - ROW_W) / 2, (float)(m.top + (i - first) * ROW_H - 6), (float)ROW_W, (float)ROW_H };
    return true;
}

int StepMenu(Menu& m, bool up, bool down, bool confirm) {
    int count = (int)m.items.size();
    if (count == 0) return -1;
    if (up)   m.selected = (m.selected + count - 1) % count;
    if (down) m.selected = (m.selected + 1) % count;
    m.scroll = FirstVisible(m);
    return confirm ? m.selected : -1;
}

int StepMenuMouse(Menu& m, Vector2 mouse, bool mouseMoved, bool clicked, float wheel, int screenW) {
    if (m.items.empty()) return -1;
    if (wheel != 0.0f) StepMenu(m, wheel > 0.0f, wheel < 0.0f, false);
    int first = FirstVisible(m);
    for (int i = first; i < std::min((int)m.items.size(), first + ROWS); i++) {
        Rectangle row;
        if (!MenuRowRect(m, i, screenW, row) || !CheckCollisionPointRec(mouse, row)) continue;
        if (mouseMoved || clicked) m.selected = i;
        if (clicked) return i;
    }
    return -1;
}

void DrawMenuItems(const Menu& m, int screenW) {
    const Color ink = m.onDark ? Color{ 230, 230, 240, 255 } : Color{ 50, 50, 60, 255 };
    for (int i = 0; i < (int)m.items.size(); i++) {
        Rectangle row;
        if (!MenuRowRect(m, i, screenW, row)) continue;
        bool sel = i == m.selected;
        const char* label = m.items[i].label.c_str();
        // One text size for the whole menu: 3x (the planks' pixel size) if every label fits,
        // otherwise 2x for all of them, so the buttons never mix sizes.
        int size = 27;
        for (const MenuItem& it : m.items)
            if (MeasureUI(it.label.c_str(), 27) > row.width - 60) size = 18;
        int w = MeasureUI(label, size);
        int tx = (int)(row.x + row.width / 2) - w / 2, ty = (int)row.y + 6 + (27 - size) / 2;
        if (Sprites().loaded) {
            // Wooden plank buttons; the chosen one is lighter with a golden edge and lifts a little.
            // Planks as wide as the longest label in this menu (+ room for the ends), all equal.
            int widest = 0;
            for (const MenuItem& it : m.items) widest = std::max(widest, MeasureUI(it.label.c_str(), size));
            float pw = std::min(row.width, (float)(((widest + 60) / 3) * 3));
            Rectangle plank = { row.x + (row.width - pw) / 2, row.y - (sel ? 3.0f : 0.0f), pw, 48 };
            DrawWoodButton(plank, sel);
            ty = (int)plank.y + 6 + (27 - size) / 2;
            DrawUI(label, tx, ty, size, sel ? Color{ 255, 248, 214, 255 } : UI_CREAM);
            continue;
        }
        if (sel) DrawRectangleRounded(row, 0.3f, 6, Fade(WHITE, 0.75f));
        DrawUI(label, tx, ty, size, sel ? (Color){ 220, 70, 60, 255 } : ink);
    }
    int first = FirstVisible(m);
    const int cx = (m.layoutW > 0 ? m.layoutW : screenW) / 2;
    if (first > 0) DrawUI("^", cx - 6, m.top - 34, 24, DARKGRAY);
    if (first + ROWS < (int)m.items.size()) DrawUI("v", cx - 6, m.top + ROWS * ROW_H, 24, DARKGRAY);
}
