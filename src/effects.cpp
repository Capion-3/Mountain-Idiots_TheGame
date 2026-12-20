#include "effects.h"
#include "sprites.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

static float RandRange(float lo, float hi) {
    return lo + (hi - lo) * (GetRandomValue(0, 10000) / 10000.0f);
}

void SpawnFart(Effects& fx, Vector2 origin, Vector2 dir) {
    static const Color shades[] = {
        { 170, 190,  90, 255 },  // sickly green
        { 150, 160,  80, 255 },
        { 190, 175, 110, 255 },  // beige-brown
        { 130, 150,  85, 255 },
    };
    const int count = GetRandomValue(9, 13);
    for (int i = 0; i < count; i++) {
        float spread = RandRange(-0.6f, 0.6f);  // radians either side of dir
        Vector2 d = Vector2Rotate(dir, spread);
        float speed = RandRange(60.0f, 230.0f);
        Puff p;
        p.pos = Vector2Add(origin, Vector2Scale(d, RandRange(0.0f, 8.0f)));
        p.vel = Vector2Scale(d, speed);
        p.radius = RandRange(5.0f, 10.0f);
        p.growth = RandRange(10.0f, 22.0f);
        p.maxLife = p.life = RandRange(0.5f, 0.95f);
        p.color = shades[GetRandomValue(0, 3)];
        fx.puffs.push_back(p);
    }
}

void SpawnFeathers(Effects& fx, Vector2 origin) {
    for (int i = 0; i < 10; i++) {
        Vector2 d = Vector2Rotate({ 0.0f, -1.0f }, RandRange(-2.5f, 2.5f));
        Puff p;
        p.pos = origin;
        p.vel = Vector2Scale(d, RandRange(60.0f, 200.0f));
        p.radius = RandRange(2.5f, 4.0f);
        p.growth = 0.0f;
        p.maxLife = p.life = RandRange(0.6f, 1.1f);
        p.color = (i % 3 == 0) ? Color{ 200, 200, 205, 255 } : RAYWHITE;
        fx.puffs.push_back(p);
    }
}

void SpawnSparkles(Effects& fx, Vector2 origin) {
    static const Color shades[] = { { 255, 220, 80, 255 }, { 255, 245, 180, 255 }, { 255, 180, 60, 255 } };
    for (int i = 0; i < 14; i++) {
        Vector2 d = Vector2Rotate({ 0.0f, -1.0f }, RandRange(-1.2f, 1.2f));
        Puff p;
        p.pos = origin;
        p.vel = Vector2Scale(d, RandRange(120.0f, 320.0f));
        p.radius = RandRange(2.5f, 5.0f);
        p.growth = -2.0f;
        p.maxLife = p.life = RandRange(0.3f, 0.6f);
        p.color = shades[GetRandomValue(0, 2)];
        fx.puffs.push_back(p);
    }
}

void UpdateEffects(Effects& fx, float dt) {
    const float drag = expf(-4.0f * dt);
    for (Puff& p : fx.puffs) {
        p.pos = Vector2Add(p.pos, Vector2Scale(p.vel, dt));
        p.vel = Vector2Scale(p.vel, drag);
        p.vel.y -= 25.0f * dt;  // gas drifts upward a little
        p.radius = fmaxf(p.radius + p.growth * dt, 0.5f);
        p.life -= dt;
    }
    fx.puffs.erase(std::remove_if(fx.puffs.begin(), fx.puffs.end(),
                                  [](const Puff& p) { return p.life <= 0.0f; }),
                   fx.puffs.end());
}

void DrawEffects(const Effects& fx) {
    for (const Puff& p : fx.puffs) {
        float a = p.life / p.maxLife;  // fades out
        if (Sprites().loaded) {
            // Pixel-art puff (Josefine): the picture grows in three steps with the radius.
            int size = p.radius < 7.0f ? 0 : (p.radius < 12.0f ? 1 : 2);
            Texture2D t = Sprites().fart[size];
            DrawArt(t, { p.pos.x - t.width * ART_SCALE * 0.5f, p.pos.y - t.height * ART_SCALE * 0.5f },
                    ((int)(p.maxLife * 100.0f)) % 2 == 0, Fade(WHITE, 0.85f * a));
            continue;
        }
        DrawCircleV(p.pos, p.radius, Fade(p.color, 0.55f * a));
        DrawCircleV(Vector2Add(p.pos, { -p.radius * 0.3f, -p.radius * 0.3f }), p.radius * 0.45f,
                    Fade(WHITE, 0.15f * a));
    }
}
