#include "coop.h"

#include <cmath>

#include "config.h"
#include "raymath.h"

// Shove `to` away from `from`, aimed upward. Standing on your partner's head
// and getting pushed from below is a boost straight up.
static void Push(const Player& from, Player& to) {
    float dx = to.body.pos.x - from.body.pos.x, dy = to.body.pos.y - from.body.pos.y, dz = to.body.z - from.body.z;
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len < 0.001f) { dx = 0.0f; dy = -1.0f; dz = 0.0f; len = 1.0f; }
    dx /= len; dy /= len; dz /= len;
    dy -= cfg::PUSH_LIFT;
    len = sqrtf(dx * dx + dy * dy + dz * dz);
    to.body.vel = Vector2Add(to.body.vel, Vector2Scale({ dx, dy }, cfg::PUSH_SPEED / len));
    to.body.vz += dz * cfg::PUSH_SPEED / len;
}

// While the button is held you hold on to your partner (grabbing starts the
// moment they're in reach, so you can catch someone falling past). Let go
// quickly and it's a push instead; let go after holding and it's a throw.
static void UpdateOne(const PlayerList& ps, int i, float dt) {
    Player& me = ps[i];
    // Who: the one I'm already holding, otherwise whoever is nearest.
    int target = me.grabbing ? me.grabTarget : -1;
    if (target < 0 || target >= ps.count || target == i) {
        target = -1;
        for (int j = 0; j < ps.count; j++) {
            if (j == i) continue;
            if (target < 0 || BodyDistance(me.body, ps[j].body) < BodyDistance(me.body, ps[target].body)) target = j;
        }
    }
    if (target < 0) { me.grabbing = false; return; }
    Player& other = ps[target];
    float dist = BodyDistance(me.body, other.body);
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
            me.grabTarget = target;
            me.grabDist = Clamp(dist, (PlayerSize(me) + PlayerSize(other)) * 0.5f, cfg::INTERACT_REACH);
        }
    } else {  // released
        if (me.interactHeldTime < cfg::GRAB_HOLD_TIME && inReach) Push(me, other);
        me.grabbing = false;  // letting go keeps the partner's momentum: a throw
        me.interactArmed = false;
    }
}

void UpdateCoop(const PlayerList& ps, float dt) {
    for (int i = 0; i < ps.count; i++) UpdateOne(ps, i, dt);
}

// Chain k links player k and player k+1. Hauling reels in the chains to your
// neighbours (the middle player of three reels in both).
static bool WantsToHaul(const PlayerList& ps, int i) {
    const Player& me = ps[i];
    bool anchored = me.gripping || me.contacts.ground;
    bool outOfReach = false;
    for (int j : { i - 1, i + 1 })
        if (j >= 0 && j < ps.count && BodyDistance(me.body, ps[j].body) > cfg::INTERACT_REACH) outOfReach = true;
    return anchored && me.input.interactHeld && me.interactArmed && !me.grabbing && outOfReach;
}

void UpdateHaul(Chain* const* chains, const PlayerList& ps, float dt) {
    for (int i = 0; i < ps.count; i++) ps[i].hauling = WantsToHaul(ps, i);
    for (int k = 0; k + 1 < ps.count; k++) {
        Chain& chain = *chains[k];
        Player& a = ps[k];
        Player& b = ps[k + 1];
        if (a.hauling || b.hauling) {
            // Reel in, but only as fast as the chain actually follows: if the
            // partner is snagged or the chain wraps a rock, stall instead of
            // winding the chain up like a slingshot.
            float path = ChainPathLength(chain, a.body, b.body);
            float floor = fmaxf(cfg::CHAIN_MIN_LENGTH, path / cfg::HAUL_MAX_STRETCH);
            chain.length = fmaxf(chain.length - cfg::HAUL_SPEED * dt, fminf(floor, chain.length));
        } else {
            chain.length = fminf(chain.length + cfg::CHAIN_PAYOUT_SPEED * dt, cfg::CHAIN_LENGTH);
        }
        // Hauled up against a rock wall (e.g. the chain runs over a ledge's edge
        // and pulls you sideways into it): you're dragged up the wall, so you can
        // be pulled over the edge instead of getting stuck under it.
        for (Player* hauler : { &a, &b }) {
            Player& other = (hauler == &a) ? b : a;
            bool atWall = other.contacts.wallLeft || other.contacts.wallRight;
            if (hauler->hauling && atWall && !other.gripping && other.body.pos.y > hauler->body.pos.y - 10.0f) {
                other.body.vel.y = fminf(other.body.vel.y, -cfg::HAUL_SPEED);
            }
        }
    }
    // Hauling while hanging on a wall is hard work.
    for (int i = 0; i < ps.count; i++) {
        Player* p = ps.p[i];
        if (p->hauling && p->gripping && !p->contacts.ground) {
            p->stamina = fmaxf(p->stamina - cfg::STAMINA_HAUL_DRAIN * p->gear.staminaDrain * dt, 0.0f);
        }
    }
}

static void SolveGrabPair(Player& a, Player& b, float rest) {
    float w = a.body.invMass + b.body.invMass;
    Vector2 d = Vector2Subtract(b.body.pos, a.body.pos);
    float dz = b.body.z - a.body.z;
    float len = BodyDistance(a.body, b.body);
    if (w <= 0.0f || len < 0.0001f) return;

    // A stiff hand-hold: both further apart and closer than `rest` get corrected.
    float k = (len - rest) / len / w;
    Vector2 corr = Vector2Scale(d, k);
    a.body.pos = Vector2Add(a.body.pos, Vector2Scale(corr, a.body.invMass));
    b.body.pos = Vector2Subtract(b.body.pos, Vector2Scale(corr, b.body.invMass));
    a.body.z += dz * k * a.body.invMass;
    b.body.z -= dz * k * b.body.invMass;
}

void SolveGrab(const PlayerList& ps) {
    for (int i = 0; i < ps.count; i++) {
        Player& a = ps[i];
        int j = a.grabTarget;
        if (!a.grabbing || j < 0 || j >= ps.count || j == i) continue;
        Player& b = ps[j];
        bool mutual = b.grabbing && b.grabTarget == i;
        if (mutual && j < i) continue;  // that pair was already done from the other side
        SolveGrabPair(a, b, mutual ? fminf(a.grabDist, b.grabDist) : a.grabDist);
    }
}

void CarryRider(Player& a, Player& b) {
    const float size = (PlayerSize(a) + PlayerSize(b)) * 0.5f;  // center distance when touching
    Player& top    = (a.body.pos.y < b.body.pos.y) ? a : b;
    Player& bottom = (a.body.pos.y < b.body.pos.y) ? b : a;
    float dx = fabsf(top.body.pos.x - bottom.body.pos.x);
    float dy = bottom.body.pos.y - top.body.pos.y;
    float dz = fabsf(top.body.z - bottom.body.z);
    bool stacked = dx < size - 1.0f && dz < size - 1.0f && dy > size - 2.0f && dy < size + 1.0f;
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
    if (top.input.depth == 0.0f) top.body.z += (bottom.body.z - bottom.body.prevZ) - (top.body.z - top.body.prevZ);
}

PlayerTouch CollidePlayers(Player& a, Player& b) {
    PlayerTouch touch;
    const float size = (PlayerSize(a) + PlayerSize(b)) * 0.5f;  // center distance when touching
    Vector2 d = Vector2Subtract(b.body.pos, a.body.pos);
    float dz = b.body.z - a.body.z;
    float overlapX = size - fabsf(d.x);
    float overlapY = size - fabsf(d.y);
    float overlapZ = size - fabsf(dz);
    if (overlapX <= 0.0f || overlapY <= 0.0f || overlapZ <= 0.0f) return touch;  // passing in front of / behind each other

    if (overlapZ < overlapX && overlapZ < overlapY) {
        // One just in front of the other: step apart in depth.
        float wa = a.body.invMass, wb = b.body.invMass;
        if (wa + wb <= 0.0f) return touch;
        float s = (dz < 0.0f) ? -1.0f : 1.0f;
        a.body.z -= s * overlapZ * wa / (wa + wb);
        b.body.z += s * overlapZ * wb / (wa + wb);
        return touch;  // (no x/y normal to limit)
    }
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
        top.contacts.platformVz = bottom.gripping ? 0.0f : bottom.body.vz;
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

void DrawCoop(const PlayerList& ps, Chain* const* chains) {
    // An arm from whoever is grabbing to the one they hold.
    for (int i = 0; i < ps.count; i++) {
        const Player& p = ps[i];
        if (p.grabbing && p.grabTarget >= 0 && p.grabTarget < ps.count)
            DrawLineEx(p.body.pos, ps[p.grabTarget].body.pos, 7.0f, ColorBrightness(p.color, -0.2f));
    }
    for (int k = 0; k + 1 < ps.count; k++) {
        const Chain& chain = *chains[k];
        if (chain.links.empty()) continue;
        if (ps[k].hauling) DrawHaulArms(ps[k], chain.links.front().pos);
        if (ps[k + 1].hauling) DrawHaulArms(ps[k + 1], chain.links.back().pos);
    }
}
