#include "sprites.h"

#include <algorithm>
#include <vector>

#include <cmath>
#include <map>
#include <string>

// Scrambled per-tile choice so it looks random but is the same every frame.
static TileArt RawInsideArt(int col, int row) {
    unsigned h = (unsigned)col * 374761393u + (unsigned)row * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    switch (h % 11) {
        case 0:  return TileArt::RockStone;
        case 5:  return TileArt::RockCrack;
        default: return TileArt::Rock;
    }
}

TileArt TileArtAt(const Level& level, int col, int row) {
    if (!IsSolidTile(level, col, row)) return TileArt::None;
    char kind = TileAt(level, col, row);
    if (kind == '%') return TileArt::Crumble;
    if (kind == '~') return IsSolidTile(level, col, row - 1) ? TileArt::Ice : TileArt::IceTop;
    bool top = !IsSolidTile(level, col, row - 1);
    bool left = !IsSolidTile(level, col - 1, row);
    bool right = !IsSolidTile(level, col + 1, row);
    if (level.theme == "cave") {  // bare stone with a little moss: no snow inside the mountain
        if (top && left && !right) return TileArt::CaveCornerLeft;
        if (top && right && !left) return TileArt::CaveCornerRight;
        if (top) return TileArt::CaveTop;
    }
    if (top && left && !right) return TileArt::SnowCornerLeft;
    if (top && right && !left) return TileArt::SnowCornerRight;
    if (top) return TileArt::SnowTop;
    if (left && !right) return TileArt::RockLeft;
    if (right && !left) return TileArt::RockRight;
    // Inside: mostly plain rock, now and then a stone or a crack (same every frame),
    // never two of them side by side or on top of each other.
    TileArt here = RawInsideArt(col, row);
    if (here != TileArt::Rock && (RawInsideArt(col - 1, row) != TileArt::Rock || RawInsideArt(col, row - 1) != TileArt::Rock))
        return TileArt::Rock;
    return here;
}

PlayerFrame PlayerFrameFor(bool grounded, float velX, float velY, double time, double blinkOffset) {
    if (!grounded) return velY < 0.0f ? PlayerFrame::Jump : PlayerFrame::Fall;
    if (fabsf(velX) < 20.0f) {
        double t = fmod(time + blinkOffset, 3.3);
        return t < 0.13 ? PlayerFrame::Blink : PlayerFrame::Idle;
    }
    static const PlayerFrame cycle[4] = { PlayerFrame::StepA, PlayerFrame::Idle, PlayerFrame::StepB, PlayerFrame::Idle };
    return cycle[(int)(time / 0.1) % 4];  // 10 frames a second
}

KaboomerFace KaboomerFaceFor(float anger, bool flash) {
    bool angry = anger >= 0.4f;
    if (flash) return angry ? KaboomerFace::AngryFlash : KaboomerFace::CalmFlash;
    return angry ? KaboomerFace::Angry : KaboomerFace::Calm;
}

Vector2 KaboomerPupilOffset(Vector2 eye, Vector2 target, float anger) {
    Vector2 d = { target.x - eye.x, target.y - eye.y };
    float len = sqrtf(d.x * d.x + d.y * d.y);
    if (len < 0.01f) return { 0, 0 };
    float reach = anger >= 0.4f ? 2.0f : 1.0f;  // art pixels the pupil can move
    float x = roundf(d.x / len * reach), y = roundf(d.y / len * reach);
    if (anger < 0.4f && y < 0) y = 0;           // under the sleepy lid
    return { x * ART_SCALE, y * ART_SCALE };
}

const char* SkinName(int skin) {
    static const char* names[SKIN_COUNT] = { "Rudy", "Bo", "Big Bjorn", "Zippy", "Ace", "Grumbo" };
    return (skin >= 0 && skin < SKIN_COUNT) ? names[skin] : "?";
}

static SpriteSet g_sprites;
static std::map<std::string, std::vector<Texture2D>> g_backgrounds;
static std::map<std::string, Color> g_backgroundSky;

const SpriteSet& Sprites() { return g_sprites; }

// assets/<topic>/<name>.png next to the working folder, or next to the game binary (Finder).
static Texture2D LoadArt(const char* name, bool& ok) {
    std::string path = std::string("assets/") + name + ".png";
    if (!FileExists(path.c_str())) path = std::string(GetApplicationDirectory()) + path;
    if (!FileExists(path.c_str())) {
        TraceLog(LOG_WARNING, "ART: missing %s - drawing shapes instead", path.c_str());
        ok = false;
        return {};
    }
    Texture2D t = LoadTexture(path.c_str());
    SetTextureFilter(t, TEXTURE_FILTER_POINT);  // crisp pixels
    SetTextureWrap(t, TEXTURE_WRAP_CLAMP);      // never pull in a pixel from the opposite edge
    if (t.id == 0) ok = false;
    return t;
}

void LoadSprites() {
    bool ok = true;
    SpriteSet& s = g_sprites;
    s.tiles[(int)TileArt::SnowTop]         = LoadArt("tiles/snow_top", ok);
    s.tiles[(int)TileArt::SnowCornerLeft]  = LoadArt("tiles/snow_corner_left", ok);
    s.tiles[(int)TileArt::SnowCornerRight] = LoadArt("tiles/snow_corner_right", ok);
    s.tiles[(int)TileArt::RockLeft]        = LoadArt("tiles/rock_left", ok);
    s.tiles[(int)TileArt::RockRight]       = LoadArt("tiles/rock_right", ok);
    s.tiles[(int)TileArt::Rock]            = LoadArt("tiles/rock", ok);
    s.tiles[(int)TileArt::RockStone]       = LoadArt("tiles/rock_stone", ok);
    s.tiles[(int)TileArt::RockCrack]       = LoadArt("tiles/rock_crack", ok);
    s.flagOff = LoadArt("items/flag_off", ok);
    s.flagOn = LoadArt("items/flag_on", ok);
    s.cabbage = LoadArt("items/cabbage", ok);
    s.kaboomer[(int)KaboomerFace::Calm]       = LoadArt("enemies/kaboomer/calm", ok);
    s.kaboomer[(int)KaboomerFace::Angry]      = LoadArt("enemies/kaboomer/angry", ok);
    s.kaboomer[(int)KaboomerFace::CalmFlash]  = LoadArt("enemies/kaboomer/calm_flash", ok);
    s.kaboomer[(int)KaboomerFace::AngryFlash] = LoadArt("enemies/kaboomer/angry_flash", ok);
    s.kaboomerLegs[0] = LoadArt("enemies/kaboomer/legs_a", ok);
    s.kaboomerLegs[1] = LoadArt("enemies/kaboomer/legs_b", ok);
    s.pine = LoadArt("decor/pine", ok);         s.bush = LoadArt("decor/bush", ok);
    s.boulder = LoadArt("decor/boulder", ok);   s.sign = LoadArt("decor/sign", ok);
    s.snowman = LoadArt("decor/snowman", ok);   s.goat = LoadArt("decor/goat", ok);
    s.summitFlag = LoadArt("items/summit_flag", ok);
    s.cloud = LoadArt("decor/cloud", ok);
    s.bird[0] = LoadArt("decor/bird_a", ok);    s.bird[1] = LoadArt("decor/bird_b", ok);
    s.gem = LoadArt("items/gem", ok);
    s.fart[0] = LoadArt("effects/fart_small", ok); s.fart[1] = LoadArt("effects/fart_medium", ok); s.fart[2] = LoadArt("effects/fart_large", ok);
    s.padPixel = LoadArt("items/pad_pixel", ok);
    s.spikes = LoadArt("tiles/spikes", ok);     s.icicles = LoadArt("tiles/icicles", ok);
    s.crumble[0] = LoadArt("tiles/crumble_1", ok); s.crumble[1] = LoadArt("tiles/crumble_2", ok); s.crumble[2] = LoadArt("tiles/crumble_3", ok);
    s.tiles[(int)TileArt::Ice] = LoadArt("tiles/ice", ok);
    s.tiles[(int)TileArt::IceTop] = LoadArt("tiles/ice_top", ok);
    s.tiles[(int)TileArt::Crumble] = s.crumble[0];
    s.star[0] = LoadArt("ui/star_off", ok);  s.star[1] = LoadArt("ui/star_on", ok);
    s.coin = LoadArt("ui/coin", ok);         s.cabin = LoadArt("ui/cabin", ok);
    const char* icons[5] = { "ui/icons/gloves", "ui/icons/boots", "ui/icons/spring", "ui/icons/backpack", "ui/icons/helmet" };
    for (int i = 0; i < 5; i++) s.gearIcon[i] = LoadArt(icons[i], ok);
    s.button = LoadArt("ui/btn_wood", ok); s.buttonHi = LoadArt("ui/btn_wood_hi", ok); s.panel = LoadArt("ui/panel_paper", ok);
    s.ice = LoadArt("tiles/ice", ok);           s.plank = LoadArt("tiles/plank", ok);
    static const char* names[SKIN_COUNT] = { "rudy", "bo", "bjorn", "zippy", "ace", "grumbo" };
    static const char* frames[(int)PlayerFrame::Count] = { "idle", "blink", "step_a", "step_b", "jump", "fall" };
    for (int i = 0; i < SKIN_COUNT; i++)
        for (int f = 0; f < (int)PlayerFrame::Count; f++)
            s.skins[i].frames[f] = LoadArt((std::string("characters/") + names[i] + "/" + frames[f]).c_str(), ok);
    const char* yeti[4] = { "walk_a", "walk_b", "arms_up", "stunned" };
    for (int i = 0; i < 4; i++) s.yeti[i] = LoadArt((std::string("enemies/yeti/") + yeti[i]).c_str(), ok);
    const char* wolf[5] = { "run_a", "run_b", "stand", "howl", "scared" };
    for (int i = 0; i < 5; i++) s.wolf[i] = LoadArt((std::string("enemies/wolf/") + wolf[i]).c_str(), ok);
    const char* gull[3] = { "wings_up", "wings_down", "knocked_out" };
    for (int i = 0; i < 3; i++) s.gull[i] = LoadArt((std::string("enemies/gull/") + gull[i]).c_str(), ok);
    s.fartBomb = LoadArt("effects/fart_bomb", ok);
    s.bow = LoadArt("items/bow", ok); s.whip = LoadArt("items/whip", ok); s.arrow = LoadArt("items/arrow", ok);
    s.helicopter = LoadArt("decor/helicopter", ok);
    s.corkBoard = LoadArt("ui/cork_board", ok); s.note = LoadArt("ui/note", ok); s.noteLocked = LoadArt("ui/note_locked", ok);
    s.wallWood = LoadArt("ui/wall_wood", ok);   s.shelf = LoadArt("ui/shelf", ok); s.tag = LoadArt("ui/tag", ok);
    const char* cargo[8] = { "pizza", "selfie", "flag", "cocoa", "lamp", "camera", "cake", "tooth" };
    for (int i = 0; i < 8; i++) s.cargo[i] = LoadArt((std::string("items/cargo/") + cargo[i]).c_str(), ok);
    const char* clients[8] = { "hiker", "influencer", "boss", "watcher", "director", "watcher", "bride", "curator" };
    for (int i = 0; i < 8; i++) s.clients[i] = LoadArt((std::string("characters/clients/") + clients[i]).c_str(), ok);
    s.yetiTrack = LoadArt("decor/yeti_track", ok);
    s.floorSnow = LoadArt("tiles/floor_snow", ok); s.floorIce = LoadArt("tiles/floor_ice", ok); s.floorCave = LoadArt("tiles/floor_cave", ok);
    s.crystal = LoadArt("decor/crystal", ok);   s.stalactite = LoadArt("decor/stalactite", ok);
    s.tiles[(int)TileArt::CaveTop]         = LoadArt("tiles/cave_top", ok);
    s.tiles[(int)TileArt::CaveCornerLeft]  = LoadArt("tiles/cave_corner_left", ok);
    s.tiles[(int)TileArt::CaveCornerRight] = LoadArt("tiles/cave_corner_right", ok);
    s.loaded = ok;
}

void DrawArtFeet(Texture2D tex, Vector2 feet, int facing, Color tint) {
    if (tex.id == 0) return;
    Vector2 topLeft = { roundf(feet.x - tex.width * ART_SCALE * 0.5f), roundf(feet.y - tex.height * ART_SCALE) };
    DrawArt(tex, topLeft, facing < 0, tint);
}

void UnloadSprites() {
    SpriteSet& s = g_sprites;
    auto unload = [](Texture2D& t) { if (t.id) UnloadTexture(t); t = {}; };
    for (Texture2D& t : s.tiles) unload(t);
    unload(s.flagOff); unload(s.flagOn); unload(s.cabbage);
    for (Texture2D& t : s.kaboomer) unload(t);
    for (Texture2D& t : s.kaboomerLegs) unload(t);
    for (SkinTextures& k : s.skins)
        for (Texture2D& t : k.frames) unload(t);
    for (Texture2D* t : { &s.pine, &s.bush, &s.boulder, &s.sign, &s.snowman, &s.goat, &s.summitFlag, &s.cloud,
                          &s.bird[0], &s.bird[1], &s.gem, &s.fart[0], &s.fart[1], &s.fart[2], &s.padPixel,
                          &s.ice, &s.plank, &s.spikes, &s.icicles, &s.crumble[1], &s.crumble[2],
                          &s.star[0], &s.star[1], &s.coin, &s.cabin, &s.gearIcon[0], &s.gearIcon[1],
                          &s.gearIcon[2], &s.gearIcon[3], &s.gearIcon[4], &s.button, &s.buttonHi, &s.panel })
        unload(*t);
    for (Texture2D& t : s.yeti) unload(t);
    for (Texture2D& t : s.wolf) unload(t);
    for (Texture2D& t : s.gull) unload(t);
    unload(s.fartBomb); unload(s.bow); unload(s.whip); unload(s.arrow); unload(s.helicopter);
    for (Texture2D& t : s.cargo) unload(t);
    for (Texture2D& t : s.clients) unload(t);
    unload(s.crystal); unload(s.stalactite); unload(s.yetiTrack);
    unload(s.floorSnow); unload(s.floorIce); unload(s.floorCave);
    for (Texture2D* t : { &s.corkBoard, &s.note, &s.noteLocked, &s.wallWood, &s.shelf, &s.tag }) unload(*t);
    s.crumble[0] = {};  // was unloaded as tiles[Crumble]
    for (auto& kv : g_backgrounds)
        for (Texture2D& t : kv.second) UnloadTexture(t);
    g_backgrounds.clear();
    s.loaded = false;
}

Color ThemeSkyTop(const std::string& theme) {
    if (theme == "dusk")  return { 118, 104, 170, 255 };
    if (theme == "night") return { 18, 22, 52, 255 };
    if (theme == "cave")  return { 30, 24, 28, 255 };
    if (theme == "storm") return { 72, 80, 98, 255 };
    return { 166, 206, 236, 255 };
}
Color ThemeSkyBottom(const std::string& theme) {
    if (theme == "dusk")  return { 246, 176, 138, 255 };
    if (theme == "night") return { 56, 60, 104, 255 };
    if (theme == "cave")  return { 58, 46, 44, 255 };
    if (theme == "storm") return { 150, 158, 172, 255 };
    return { 218, 234, 246, 255 };
}
Color ThemeRidge(const std::string& theme, int layer) {
    if (theme == "dusk")  return layer == 0 ? Color{ 182, 140, 168, 255 } : Color{ 140, 108, 148, 255 };
    if (theme == "night") return layer == 0 ? Color{ 48, 54, 96, 255 } : Color{ 34, 38, 72, 255 };
    if (theme == "cave")  return layer == 0 ? Color{ 120, 104, 100, 255 } : Color{ 150, 132, 124, 255 };
    if (theme == "storm") return layer == 0 ? Color{ 140, 148, 164, 255 } : Color{ 116, 124, 142, 255 };
    return layer == 0 ? Color{ 201, 220, 236, 255 } : Color{ 180, 203, 224, 255 };
}

const std::vector<Texture2D>& BackgroundLayers(const std::string& folder) {
    auto it = g_backgrounds.find(folder);
    if (it != g_backgrounds.end()) return it->second;
    std::vector<Texture2D> layers;
    if (g_sprites.loaded && !folder.empty()) {
        // Our own backgrounds live in assets/<folder>, downloaded packs in assets/packs/<folder>.
        std::string dir;
        for (const std::string& base : { std::string("assets/"), std::string("assets/packs/") }) {
            for (const std::string& root : { std::string(""), std::string(GetApplicationDirectory()) })
                if (dir.empty() && DirectoryExists((root + base + folder).c_str())) dir = root + base + folder + "/";
        }
        int top = 0;
        while (FileExists((dir + std::to_string(top + 1) + ".png").c_str())) top++;
        if (top > 0) {  // colour at the top of the back layer, read once from the file
            Image img = LoadImage((dir + std::to_string(top) + ".png").c_str());
            g_backgroundSky[folder] = GetImageColor(img, 0, 0);
            UnloadImage(img);
        }
        for (int n = top; n >= 1; n--) {
            Texture2D t = LoadTexture((dir + std::to_string(n) + ".png").c_str());
            SetTextureFilter(t, TEXTURE_FILTER_POINT);
            SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
            layers.push_back(t);
        }
        if (layers.empty()) TraceLog(LOG_WARNING, "ART: no background layers in %s", dir.c_str());
    }
    return g_backgrounds[folder] = layers;
}

Color BackgroundSkyColor(const std::string& folder) {
    auto it = g_backgroundSky.find(folder);
    return it == g_backgroundSky.end() ? Color{ 166, 206, 236, 255 } : it->second;
}

Texture2D DecorationArt(char kind) {
    const SpriteSet& s = g_sprites;
    switch (kind) {
        case 'T': return s.pine;
        case 'b': return s.bush;
        case 'o': return s.boulder;
        case '>': return s.sign;
        case 'm': return s.snowman;
        case 'g': return s.goat;
        case 'c': return s.crystal;
        case 'i': return s.stalactite;
        case 'f': return s.yetiTrack;
        default:  return {};
    }
}

void Draw9Slice(Texture2D tex, Rectangle dst, int border, float scale) {
    if (tex.id == 0) return;
    // Everything on one pixel grid: whole-number scale, size snapped to whole art pixels.
    const int k = (int)scale, b = border;
    const int x0 = (int)roundf(dst.x), y0 = (int)roundf(dst.y);
    const int cols = std::max(2 * b + 1, (int)roundf(dst.width / k));   // size in art pixels
    const int rows = std::max(2 * b + 1, (int)roundf(dst.height / k));
    const int midW = tex.width - 2 * b, midH = tex.height - 2 * b;
    // Source column/row for each art pixel of the destination: ends as drawn, middle REPEATED
    // (stretching smeared the wood grain and paper texture).
    auto spans = [&](int count, int texSize, int mid) {
        std::vector<std::pair<int, int>> out;  // (source start, length) runs
        int i = 0;
        out.push_back({ 0, b }); i = b;
        while (i < count - b) {
            int len = std::min(mid, count - b - i);
            out.push_back({ b, len });
            i += len;
        }
        out.push_back({ texSize - b, b });
        return out;
    };
    auto xs = spans(cols, tex.width, midW), ys = spans(rows, tex.height, midH);
    int py = y0;
    for (auto [sy, h] : ys) {
        int px = x0;
        for (auto [sx, w] : xs) {
            DrawTexturePro(tex, { (float)sx, (float)sy, (float)w, (float)h },
                           { (float)px, (float)py, (float)(w * k), (float)(h * k) }, { 0, 0 }, 0, WHITE);
            px += w * k;
        }
        py += h * k;
    }
}

void DrawWoodButton(Rectangle r, bool selected) {
    Draw9Slice(selected ? g_sprites.buttonHi : g_sprites.button, r, 5, 3.0f);
}

void DrawPaperPanel(Rectangle r) { Draw9Slice(g_sprites.panel, r, 7, 3.0f); }

void DrawArt(Texture2D tex, Vector2 topLeft, bool flipX, Color tint) {
    Rectangle src = { 0, 0, (float)tex.width * (flipX ? -1.0f : 1.0f), (float)tex.height };
    Rectangle dst = { roundf(topLeft.x), roundf(topLeft.y), tex.width * ART_SCALE, tex.height * ART_SCALE };
    DrawTexturePro(tex, src, dst, { 0, 0 }, 0.0f, tint);
}
