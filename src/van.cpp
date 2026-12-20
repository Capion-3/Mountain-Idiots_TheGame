#include "van.h"

#include <cmath>

#include "config.h"
#include "font.h"
#include "level.h"

void StartVan(Van& v, Vector2 start) {
    v = Van{};
    v.state = VanState::Arriving;
    v.stopX = start.x;
    v.groundY = start.y + TILE * 0.5f;
    v.x = v.stopX - VAN_DRIVE;
}

bool VanHoldsPlayers(const Van& v) { return v.state == VanState::Arriving || v.state == VanState::Dropping; }
bool VanHidesPlayers(const Van& v) { return v.state == VanState::Arriving; }

void UpdateVan(Van& v, float dt) {
    if (v.state == VanState::Gone) return;
    v.timer += dt;
    switch (v.state) {
        case VanState::Arriving: {
            float t = fminf(v.timer / VAN_ARRIVE_TIME, 1.0f);
            float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);  // brakes at the end
            v.x = v.stopX - VAN_DRIVE * (1.0f - ease);
            if (t >= 1.0f) { v.state = VanState::Dropping; v.timer = 0.0f; }
            break;
        }
        case VanState::Dropping:
            if (v.timer >= VAN_DROP_TIME) { v.state = VanState::Leaving; v.timer = 0.0f; v.facing = -1; }
            break;
        case VanState::Leaving: {
            float t = fminf(v.timer / VAN_LEAVE_TIME, 1.0f);
            v.x = v.stopX - VAN_DRIVE * t * t;  // speeds up, back the way it came
            if (t >= 1.0f) v.state = VanState::Gone;
            break;
        }
        case VanState::Gone: break;
    }
}

// Simple shapes for now (Josefine: swap for pixel art whenever you like).
void DrawVan(const Van& v) {
    if (v.state == VanState::Gone) return;
    const Color paint = { 235, 140, 40, 255 }, dark = { 120, 60, 20, 255 }, glass = { 170, 215, 240, 255 };
    bool driving = v.state != VanState::Dropping;
    float bob = driving ? sinf(v.timer * 40.0f) * 1.5f : 0.0f;
    float f = (float)v.facing;
    const float W = 240.0f, H = 84.0f;
    float x0 = v.x - W * 0.5f, top = v.groundY - 16.0f - H + bob;
    DrawRectangleRounded({ x0, top, W, H }, 0.25f, 6, paint);                         // body
    DrawRectangleRoundedLinesEx({ x0, top, W, H }, 0.25f, 6, 3.0f, dark);
    DrawRectangleRec({ v.x + f * 84.0f - 20.0f, top + 10.0f, 40.0f, 28.0f }, glass);  // the cab's window
    DrawRectangleRec({ x0 + 8.0f, top + H - 22.0f, W - 16.0f, 6.0f }, dark);          // stripe
    // The company name on two lines (the pixel font can't get smaller than this).
    float nameX = v.x - f * 28.0f;
    if (v.state == VanState::Dropping) {  // the side door is open
        DrawRectangleRec({ v.x - f * 40.0f - 20.0f, top + 8.0f, 40.0f, H - 12.0f }, { 40, 30, 30, 255 });
    } else {
        const char* l1 = "IDIOT";
        const char* l2 = "EXPEDITIONS";
        DrawUI(l1, (int)(nameX - MeasureUI(l1, 16) * 0.5f), (int)(top + 8.0f), 16, dark);
        DrawUI(l2, (int)(nameX - MeasureUI(l2, 16) * 0.5f), (int)(top + 32.0f), 16, dark);
    }
    for (float wx : { -78.0f, 78.0f }) {                                             // wheels
        DrawCircleV({ v.x + wx, v.groundY - 14.0f }, 14.0f, { 35, 35, 40, 255 });
        DrawCircleV({ v.x + wx, v.groundY - 14.0f }, 6.0f, GRAY);
    }
    if (driving) {  // a puff of exhaust behind
        float back = v.x - f * (W * 0.5f + 6.0f);
        DrawCircleV({ back - f * fmodf(v.timer * 60.0f, 20.0f), v.groundY - 22.0f }, 6.0f, Fade(LIGHTGRAY, 0.6f));
    }
}
