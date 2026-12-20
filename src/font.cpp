#include "font.h"

#include <cctype>
#include <cstdio>
#include <string>

namespace {
struct Glyph { int x = 0, y = 0, w = 0, h = 0; bool ok = false; };
Glyph g_glyphs[128];
bool g_metrics = false;
Texture2D g_tex = {};
constexpr int GLYPH_H = 7;

const Glyph& GlyphFor(char c) {
    unsigned char u = (unsigned char)std::toupper((unsigned char)c);
    if (u < 128 && g_glyphs[u].ok) return g_glyphs[u];
    return g_glyphs[(unsigned char)'?'];
}
}  // namespace

bool LoadUIFontMetrics(const char* txtPath) {
    FILE* f = std::fopen(txtPath, "r");
    if (!f) return false;
    int code, x, y, w, h, n = 0;
    while (std::fscanf(f, "%d %d %d %d %d", &code, &x, &y, &w, &h) == 5) {
        if (code >= 0 && code < 128) { g_glyphs[code] = { x, y, w, h, true }; n++; }
    }
    std::fclose(f);
    g_metrics = n > 0;
    return g_metrics;
}

bool LoadUIFont() {
    std::string base = "assets/ui/";
    if (!FileExists((base + "font.txt").c_str())) base = std::string(GetApplicationDirectory()) + base;
    if (!LoadUIFontMetrics((base + "font.txt").c_str())) return false;
    g_tex = LoadTexture((base + "font.png").c_str());
    SetTextureFilter(g_tex, TEXTURE_FILTER_POINT);
    SetTextureWrap(g_tex, TEXTURE_WRAP_CLAMP);
    return g_tex.id != 0;
}

void UnloadUIFont() {
    if (g_tex.id) UnloadTexture(g_tex);
    g_tex = {};
}

int UIScale(int size) {
    int k = (size + 4) / 9;
    return k < 2 ? 2 : k;
}

int MeasureUI(const char* text, int size) {
    if (!g_metrics) return MeasureText(text, size);
    int k = UIScale(size), w = 0, n = 0;
    for (const char* p = text; *p; p++, n++) w += GlyphFor(*p).w + 1;
    return n ? (w - 1) * k : 0;
}

void DrawUI(const char* text, int x, int y, int size, Color color) {
    if (!g_metrics || g_tex.id == 0) { DrawText(text, x, y, size, color); return; }
    int k = UIScale(size);
    int dy = (size - GLYPH_H * k) / 2;  // centre the glyphs where raylib's text used to sit
    for (const char* p = text; *p; p++) {
        const Glyph& g = GlyphFor(*p);
        DrawTexturePro(g_tex, { (float)g.x, (float)g.y, (float)g.w, (float)g.h },
                       { (float)x, (float)(y + dy), (float)(g.w * k), (float)(g.h * k) }, { 0, 0 }, 0, color);
        x += (g.w + 1) * k;
    }
}
