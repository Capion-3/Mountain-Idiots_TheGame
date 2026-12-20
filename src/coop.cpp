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
            me.grabDist = Clamp(dist, (PlayerSize(me) + PlayerSize(other)) * 0.5f, cfg::INTERACT_REACH);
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

static bool WantsToHaul(const Player& me, const Player& other) {
    bool anchored = me.gripping || me.contacts.ground;
    bool outOfReach = Vector2Distance(me.body.pos, other.body.pos) > cfg::INTERACT_REACH;
    return anchored && me.input.interactHeld && me.interactArmed && !me.grabbing && outOfReach;
}

void UpdateHaul(Chain& chain, Player& p1, Player& p2, float dt) {
    p1.hauling = WantsToHaul(p1, p2);
    p2.hauling = WantsToHaul(p2, p1);
    if (p1.hauling || p2.hauling) {
        // Reel in, but only as fast as the chain actually follows: if the
        // partner is snagged or the chain wraps a rock, stall instead of
        // winding the chain up like a slingshot.
        float path = ChainPathLength(chain, p1.body, p2.body);
        float floor = fmaxf(cfg::CHAIN_MIN_LENGTH, path / cfg::HAUL_MAX_STRETCH);
        chain.length = fmaxf(chain.length - cfg::HAUL_SPEED * dt, fminf(floor, chain.length));
    } else {
        chain.length = fminf(chain.length + cfg::CHAIN_PAYOUT_SPEED * dt, cfg::CHAIN_LENGTH);
    }
    // Hauled up against a rock wall (e.g. the chain runs over a ledge's edge
    // and pulls you sideways into it): you're dragged up the wall, so you can
    // be pulled over the edge instead of getting stuck under it.
    for (Player* hauler : { &p1, &p2 }) {
        Player& other = (hauler == &p1) ? p2 : p1;
        bool atWall = other.contacts.wallLeft || other.contacts.wallRight;
        if (hauler->hauling && atWall && !other.gripping && other.body.pos.y > hauler->body.pos.y - 10.0f) {
            other.body.vel.y = fminf(other.body.vel.y, -cfg::HAUL_SPEED);
        }
    }
    // Hauling while hanging on a wall is hard work.
    for (Player* p : { &p1, &p2 }) {
        if (p->hauling && p->gripping && !p->contacts.ground) {
            p->stamina = fmaxf(p->stamina - cfg::STAMINA_HAUL_DRAIN * p->gear.staminaDrain * dt, 0.0f);
        }
    }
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

void CarryRider(Player& a, Player& b) {
    const float size = (PlayerSize(a) + PlayerSize(b)) * 0.5f;  // center distance when touching
    Player& top    = (a.body.pos.y < b.body.pos.y) ? a : b;
    Player& bottom = (a.body.pos.y < b.body.pos.y) ? b : a;
    float dx = fabsf(top.body.pos.x - bottom.body.pos.x);
    float dy = bottom.body.pos.y - top.body.pos.y;
    bool stacked = dx < size - 1.0f && dy > size - 2.0f && dy < size + 1.0f;
    if (!stacked || top.gripping || top.body.invMass <= 0.0f) return;
    // When your partner jumps (or gets lifted) you go up with them.
    float bottomUp = bottom.body.pos.y - bottom.body.prev.y;
    float topUp = top.body.pos.y - top.body.prev.y;
    if (bottomUp < 0.0f && bottomUp < topUp) top.body.pos.y += bottomUp - topUp;
    // Standing still on your partner's head, you ride along when they walk.
    if (top.input.move != 0.0f) return;
    float bottomMoved = bottom.body.pos.x - bottom.body.prev.x;
    float topMoved = top.body.pos.x - top.body.prev.x;
    top.body.pos.x += bottomMoved - topMoved;
}

PlayerTouch CollidePlayers(Player& a, Player& b) {
    PlayerTouch touch;
    const float size = (PlayerSize(a) + PlayerSize(b)) * 0.5f;  // center distance when touching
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
        top.contacts.platformVx = bottom.gripping ? 0.0f : bottom.body.vel.x;
        bottom.contacts.ceiling = true;
        bottom.contacts.carrying = true;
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

// Two arms pulling hand over hand on the chain.
static void DrawHaulArms(const Player& p, Vector2 linkPos) {
    Vector2 dir = Vector2Subtract(linkPos, p.body.pos);
    float len = Vector2Length(dir);
    if (len < 1.0f) return;
    dir = Vector2Scale(dir, 1.0f / len);
    float pump = sinf((float)GetTime() * 18.0f);  // the arms take turns
    Color arm = ColorBrightness(p.color, -0.2f);
    for (int i = 0; i < 2; i++) {
        float reach = 16.0f + 8.0f * (i == 0 ? pump : -pump);
        Vector2 side = { -dir.y * (i == 0 ? 5.0f : -5.0f), dir.x * (i == 0 ? 5.0f : -5.0f) };
        Vector2 from = Vector2Add(p.body.pos, side);
        DrawLineEx(from, Vector2Add(from, Vector2Scale(dir, reach)), 5.0f, arm);
    }
}

void DrawCoop(const Player& p1, const Player& p2, const Chain& chain) {
    // An arm from whoever is grabbing to their partner.
    if (p1.grabbing) DrawLineEx(p1.body.pos, p2.body.pos, 7.0f, ColorBrightness(p1.color, -0.2f));
    if (p2.grabbing) DrawLineEx(p2.body.pos, p1.body.pos, 7.0f, ColorBrightness(p2.color, -0.2f));
    if (chain.links.empty()) return;
    if (p1.hauling) DrawHaulArms(p1, chain.links.front().pos);
    if (p2.hauling) DrawHaulArms(p2, chain.links.back().pos);
}
