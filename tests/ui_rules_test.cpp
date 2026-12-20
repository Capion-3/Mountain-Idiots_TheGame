// UI rules (Josefine): checked automatically so they hold after every change, also
// when someone else's code is merged in.
#include "check.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

// All text uses the game's pixel font: DrawUI / MeasureUI from font.h. raylib's own
// DrawText / MeasureText are only allowed inside font.cpp (as the fallback).
TEST(all_text_uses_the_pixel_font) {
    int bad = 0;
    for (const auto& e : std::filesystem::directory_iterator("src")) {
        std::string name = e.path().filename().string();
        if (e.path().extension() != ".cpp" || name == "font.cpp") continue;
        std::ifstream f(e.path());
        std::string line;
        int n = 0;
        while (std::getline(f, line)) {
            n++;
            for (const char* call : { "DrawText(", "MeasureText(", "DrawTextEx(" }) {
                size_t at = line.find(call);
                if (at == std::string::npos) continue;
                char before = at > 0 ? line[at - 1] : ' ';
                if (std::isalnum((unsigned char)before) || before == '_') continue;  // e.g. MyDrawText(
                std::printf("  %s:%d uses %s - use DrawUI/MeasureUI (font.h)\n", name.c_str(), n, call);
                bad++;
            }
        }
    }
    CHECK(bad == 0);
}
