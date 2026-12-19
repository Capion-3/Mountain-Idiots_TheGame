#pragma once
// Shared physics building blocks (position-based dynamics).

#include "raylib.h"

// A simulated point mass. invMass == 0 means immovable (e.g. a gripping player).
struct Body {
    Vector2 pos;
    Vector2 prev;  // position at the start of the substep
    Vector2 vel;
    float   invMass;
};

// Which sides of a box touched solid ground during a step.
struct Contacts {
    bool ground    = false;
    bool ceiling   = false;
    bool wallLeft  = false;  // solid on the left side
    bool wallRight = false;  // solid on the right side
};

void IntegrateBody(Body& b, float h);       // gravity + move; stores prev
void UpdateBodyVelocity(Body& b, float h);  // vel = (pos - prev) / h

// Push an axis-aligned box out of a solid rectangle. Returns true on contact.
bool ResolveBoxVsRect(Vector2& center, Vector2 half, const Rectangle& r, Contacts& contacts);

// Push a small circle out of a solid rectangle. Writes the push direction to
// *normal and how far it was pushed to *depth.
bool ResolvePointVsRect(Vector2& p, float radius, const Rectangle& r, Vector2* normal, float* depth);
