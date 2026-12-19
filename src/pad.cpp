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

void UpdatePads(Pads& pads, Player& p1, Player& p2, Effects& fx, float dt) {
    pads.clock += dt;
    Player* players[2] = { &p1, &p2 };
    int padOf[2] = { -1, -1 };

    for (JumpPad& pad : pads.pads) {
        pad.occupied = false;
        pad.waiting = fmaxf(pad.waiting - dt, 0.0f);
        pad.launch = fmaxf(pad.launch - dt, 0.0f);
    }

    for (int i = 0; i < 2; i++) {
        padOf[i] = PadUnder(pads, *players[i]);
        if (padOf[i] < 0) continue;
        pads.pads[padOf[i]].occupied = true;
        if (players[i]->justJumped) {
            pads.lastPadJump[i] = pads.clock;
            pads.pads[padOf[i]].waiting = cfg::PAD_SYNC_WINDOW;
        }
    }

    // Both jumped off pads close enough together, and one of them just now?
    bool someoneJustNow = pads.lastPadJump[0] == pads.clock || pads.lastPadJump[1] == pads.clock;
    if (!someoneJustNow || fabsf(pads.lastPadJump[0] - pads.lastPadJump[1]) > cfg::PAD_SYNC_WINDOW) return;

    for (Player* p : players) {
        p->body.vel.y = fminf(p->body.vel.y, -cfg::PAD_LAUNCH_SPEED);  // the first jumper gets topped up too
        SpawnSparkles(fx, { p->body.pos.x, p->body.pos.y + cfg::PLAYER_SIZE * 0.5f });
    }
    for (JumpPad& pad : pads.pads) {
        if (pad.waiting > 0.0f || pad.occupied) { pad.launch = 0.3f; pad.waiting = 0.0f; }
    }
    pads.lastPadJump[0] = pads.lastPadJump[1] = -100.0f;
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
