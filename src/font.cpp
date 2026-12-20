#include "font.h"

#include <cctype>
#include <cstdio>
#include <string>

namespace {
struct Glyph { int x = 0, y = 0, w = 0, h = 0; bool ok = false; };
Glyph g_glyphs[128];
bool g_metrics = false;
Texture2D g_tex = {}, g_outline = {};
constexpr int GLYPH_H = 9;  // 7-pixel letters + outline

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
    g_outline = LoadTexture((base + "font_outline.png").c_str());
    for (Texture2D* t : { &g_tex, &g_outline }) {
        SetTextureFilter(*t, TEXTURE_FILTER_POINT);
        SetTextureWrap(*t, TEXTURE_WRAP_CLAMP);
    }
    return g_tex.id != 0 && g_outline.id != 0;
}

void UnloadUIFont() {
    if (g_tex.id) UnloadTexture(g_tex);
    if (g_outline.id) UnloadTexture(g_outline);
    g_tex = g_outline = {};
}

int UIScale(int size) {
    // Only three text sizes, all on the same pixel grid as the art:
    // body text 2x, headings and buttons 3x, big titles 6x.
    if (size <= 30) return 2;
    if (size <= 48) return 3;
    return 6;
}

int UILineHeight(int size) { return (GLYPH_H + 2) * UIScale(size); }

int MeasureUI(const char* text, int size) {
    if (!g_metrics) return MeasureText(text, size);
    int k = UIScale(size), w = 0, n = 0;
    for (const char* p = text; *p; p++, n++) w += GlyphFor(*p).w - 1;  // outlines overlap by 1
    return n ? (w + 1) * k : 0;
}

void DrawUI(const char* text, int x, int y, int size, Color color) {
    if (!g_metrics || g_tex.id == 0) { DrawText(text, x, y, size, color); return; }
    int k = UIScale(size);
    y += (size - GLYPH_H * k) / 2;  // centre the glyphs where raylib's text used to sit
    // Light text gets a dark outline and a drop shadow (like painted signs); dark text on
    // paper stays clean.
    bool light = color.r * 0.3f + color.g * 0.59f + color.b * 0.11f > 140.0f;
    Color edge = { 46, 26, 18, color.a };
    auto pass = [&](Texture2D tex, int ox, int oy, Color c) {
        int px = x;
        for (const char* p = text; *p; p++) {
            const Glyph& g = GlyphFor(*p);
            DrawTexturePro(tex, { (float)g.x, (float)g.y, (float)g.w, (float)g.h },
                           { (float)(px + ox), (float)(y + oy), (float)(g.w * k), (float)(g.h * k) }, { 0, 0 }, 0, c);
            px += (g.w - 1) * k;
        }
    };
    if (light) {
        pass(g_outline, 0, k, edge);   // drop shadow one art pixel down
        pass(g_outline, 0, 0, edge);
    }
    pass(g_tex, 0, 0, color);
}
