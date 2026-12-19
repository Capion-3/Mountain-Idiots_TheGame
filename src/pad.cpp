#include "pad.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

Pads MakePads(const std::vector<Vector2>& spawns) {
    Pads p;
    for (Vector2 s : spawns) {
        JumpPad pad;
        pad.pos = s;
        p.pads.push_back(pad);
    }
    return p;
}

// Which pad is this player standing on? -1 if none.
static int PadUnder(const Pads& pads, const Player& p) {
    for (size_t i = 0; i < pads.pads.size(); i++) {
        const JumpPad& pad = pads.pads[i];
        if (fabsf(p.body.pos.x - pad.pos.x) < TILE * 0.5f + 4.0f &&
            fabsf(p.body.pos.y - pad.pos.y) < 12.0f) return (int)i;
    }
    return -1;
}

static void Launch(Player& p, float speed, Effects& fx) {
    p.body.vel.y = fminf(p.body.vel.y, -speed);  // never slows down someone already going up faster
    SpawnSparkles(fx, { p.body.pos.x, p.body.pos.y + cfg::PLAYER_SIZE * 0.5f });
}

void UpdatePads(Pads& pads, Player& p1, Player& p2, Effects& fx, float dt) {
    pads.clock += dt;
    Player* players[2] = { &p1, &p2 };

    for (JumpPad& pad : pads.pads) {
        pad.occupied = false;
        pad.waiting = fmaxf(pad.waiting - dt, 0.0f);
        pad.launch = fmaxf(pad.launch - dt, 0.0f);
    }

    bool landedNow[2] = { false, false };
    for (int i = 0; i < 2; i++) {
        Player& p = *players[i];
        bool grounded = p.contacts.ground;
        int pad = PadUnder(pads, p);
        if (pad >= 0) pads.pads[pad].occupied = true;

        // Just came down onto a pad (from a real fall, not by walking onto it)?
        if (pad >= 0 && grounded && !pads.wasGrounded[i] && pads.fallSpeed[i] >= cfg::PAD_MIN_LAND_SPEED) {
            landedNow[i] = true;
            pads.lastLanding[i] = pads.clock;
            pads.pads[pad].waiting = cfg::PAD_SYNC_WINDOW;
            pads.pads[pad].launch = 0.15f;
        }
        pads.wasGrounded[i] = grounded;
        if (!grounded) pads.fallSpeed[i] = p.body.vel.y;
    }
    if (!landedNow[0] && !landedNow[1]) return;

    if (fabsf(pads.lastLanding[0] - pads.lastLanding[1]) <= cfg::PAD_SYNC_WINDOW) {
        // Together: both fly (the one who landed first gets topped up mid-bounce).
        for (Player* p : players) Launch(*p, cfg::PAD_LAUNCH_SPEED, fx);
        for (JumpPad& pad : pads.pads) {
            if (pad.waiting > 0.0f || pad.occupied) { pad.launch = 0.3f; pad.waiting = 0.0f; }
        }
        pads.lastLanding[0] = pads.lastLanding[1] = -100.0f;
        return;
    }
    // Alone (so far): a little bounce.
    for (int i = 0; i < 2; i++) {
        if (landedNow[i] && cfg::PAD_SOLO_BOUNCE > 0.0f) players[i]->body.vel.y = -cfg::PAD_SOLO_BOUNCE;
    }
}

void DrawPads(const Pads& pads) {
    for (const JumpPad& pad : pads.pads) {
        float bottom = pad.pos.y + TILE * 0.5f;
        float x = pad.pos.x;
        // Plate height: pressed down when stood on, springs up on launch.
        float plateY = bottom - 12.0f;
        if (pad.occupied) plateY += 4.0f;
        if (pad.launch > 0.0f) plateY -= 10.0f * (pad.launch / 0.3f);

        DrawRectangle((int)(x - 18), (int)(bottom - 5), 36, 5, DARKGRAY);  // base
        // Spring zig-zag between base and plate.
        Vector2 prev = { x - 8.0f, bottom - 5.0f };
        for (int i = 1; i <= 4; i++) {
            float t = (float)i / 4.0f;
            Vector2 next = { x + ((i % 2) ? 8.0f : -8.0f), (bottom - 5.0f) + (plateY - (bottom - 5.0f)) * t };
            DrawLineEx(prev, next, 2.0f, GRAY);
            prev = next;
        }

        // Plate: yellow, blinks white while waiting for the partner's jump.
        Color plate = { 240, 190, 40, 255 };
        if (pad.waiting > 0.0f && fmodf(pad.waiting * 40.0f, 1.0f) < 0.5f) plate = WHITE;
        if (pad.launch > 0.0f) plate = { 255, 240, 150, 255 };
        DrawRectangle((int)(x - 18), (int)(plateY - 4), 36, 5, plate);
        DrawRectangleLines((int)(x - 18), (int)(plateY - 4), 36, 5, { 150, 110, 20, 255 });
        // Two little up-arrows on the plate.
        for (float ax : { x - 8.0f, x + 8.0f }) {
            DrawTriangle({ ax, plateY - 10.0f }, { ax - 4.0f, plateY - 5.0f }, { ax + 4.0f, plateY - 5.0f },
                         pad.occupied ? Color{ 255, 220, 80, 255 } : Color{ 200, 160, 40, 200 });
        }
    }
}
