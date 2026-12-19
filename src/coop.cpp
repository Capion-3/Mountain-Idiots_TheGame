#include "coop.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

// Shove `to` away from `from`, aimed upward. Standing on your partner's head
// and getting pushed from below is a boost straight up.
static void Push(const Player& from, Player& to) {
    Vector2 dir = Vector2Subtract(to.body.pos, from.body.pos);
    if (Vector2Length(dir) < 0.001f) dir = { 0.0f, -1.0f };
    dir = Vector2Normalize(dir);
    dir.y -= cfg::PUSH_LIFT;
    dir = Vector2Normalize(dir);
    to.body.vel = Vector2Add(to.body.vel, Vector2Scale(dir, cfg::PUSH_SPEED));
}

// While the button is held you hold on to your partner (grabbing starts the
// moment they're in reach, so you can catch someone falling past). Let go
// quickly and it's a push instead; let go after holding and it's a throw.
static void UpdateOne(Player& me, Player& other, float dt) {
    float dist = Vector2Distance(me.body.pos, other.body.pos);
    bool inReach = dist <= cfg::INTERACT_REACH;

    if (me.interactPending) {  // button just went down: start timing
        me.interactPending = false;
        me.interactArmed = true;
        me.interactHeldTime = 0.0f;
    }
    if (!me.interactArmed) {
        me.grabbing = false;
        return;
    }

    if (me.input.interactHeld) {
        me.interactHeldTime += dt;
        if (!me.grabbing && inReach) {
            me.grabbing = true;
            me.grabDist = Clamp(dist, cfg::PLAYER_SIZE, cfg::INTERACT_REACH);
        }
    } else {  // released
        if (me.interactHeldTime < cfg::GRAB_HOLD_TIME && inReach) Push(me, other);
        me.grabbing = false;  // letting go keeps the partner's momentum: a throw
        me.interactArmed = false;
    }
}

void UpdateCoop(Player& p1, Player& p2, float dt) {
    UpdateOne(p1, p2, dt);
    UpdateOne(p2, p1, dt);
}

void SolveGrab(Player& a, Player& b) {
    if (!a.grabbing && !b.grabbing) return;
    float rest = (a.grabbing && b.grabbing) ? fminf(a.grabDist, b.grabDist)
                                            : (a.grabbing ? a.grabDist : b.grabDist);
    float w = a.body.invMass + b.body.invMass;
    Vector2 d = Vector2Subtract(b.body.pos, a.body.pos);
    float len = Vector2Length(d);
    if (w <= 0.0f || len < 0.0001f) return;

    // A stiff hand-hold: both further apart and closer than `rest` get corrected.
    Vector2 corr = Vector2Scale(d, (len - rest) / len / w);
    a.body.pos = Vector2Add(a.body.pos, Vector2Scale(corr, a.body.invMass));
    b.body.pos = Vector2Subtract(b.body.pos, Vector2Scale(corr, b.body.invMass));
}

PlayerTouch CollidePlayers(Player& a, Player& b) {
    PlayerTouch touch;
    const float size = cfg::PLAYER_SIZE;
    Vector2 d = Vector2Subtract(b.body.pos, a.body.pos);
    float overlapX = size - fabsf(d.x);
    float overlapY = size - fabsf(d.y);
    if (overlapX <= 0.0f || overlapY <= 0.0f) return touch;

    if (overlapX < overlapY) {
        // Side by side: push apart, the lighter-held one moves more.
        float wa = a.body.invMass, wb = b.body.invMass;
        if (wa + wb <= 0.0f) return touch;
        float s = (d.x < 0.0f) ? -1.0f : 1.0f;
        a.body.pos.x -= s * overlapX * wa / (wa + wb);
        b.body.pos.x += s * overlapX * wb / (wa + wb);
        touch = { true, { s, 0.0f } };
    } else {
        // One on top of the other. Someone standing on rock is a solid floor
        // for the one on their head.
        Player& top    = (d.y > 0.0f) ? a : b;
        Player& bottom = (d.y > 0.0f) ? b : a;
        float wt = top.body.invMass;
        float wb = bottom.contacts.ground ? 0.0f : bottom.body.invMass;
        if (wt + wb <= 0.0f) return touch;
        top.body.pos.y    -= overlapY * wt / (wt + wb);
        bottom.body.pos.y += overlapY * wb / (wt + wb);
        top.contacts.ground = true;   // you can walk and jump on your partner's head
        top.contacts.onPartner = true;
        top.contacts.platformVx = bottom.body.vel.x;
        bottom.contacts.ceiling = true;
        bottom.contacts.carrying = true;

        // Standing still on your partner's head, you ride along when they walk.
        if (top.input.move == 0.0f && !top.gripping) {
            float bottomMoved = bottom.body.pos.x - bottom.body.prev.x;
            float topMoved = top.body.pos.x - top.body.prev.x;
            top.body.pos.x += bottomMoved - topMoved;
        }
        touch = { true, { 0.0f, (d.y > 0.0f) ? 1.0f : -1.0f } };
    }
    return touch;
}

void LimitPlayerSeparation(Player& a, Player& b, const PlayerTouch& touch) {
    if (!touch.touching) return;
    float w = a.body.invMass + b.body.invMass;
    if (w <= 0.0f) return;
    float separating = Vector2DotProduct(Vector2Subtract(b.body.vel, a.body.vel), touch.normal);
    float excess = separating - cfg::MAX_SEPARATION_SPEED;
    if (excess <= 0.0f) return;
    a.body.vel = Vector2Add(a.body.vel, Vector2Scale(touch.normal, excess * a.body.invMass / w));
    b.body.vel = Vector2Subtract(b.body.vel, Vector2Scale(touch.normal, excess * b.body.invMass / w));
}

void DrawCoop(const Player& p1, const Player& p2) {
    // An arm from whoever is grabbing to their partner.
    if (p1.grabbing) DrawLineEx(p1.body.pos, p2.body.pos, 7.0f, ColorBrightness(p1.color, -0.2f));
    if (p2.grabbing) DrawLineEx(p2.body.pos, p1.body.pos, 7.0f, ColorBrightness(p2.color, -0.2f));
}
