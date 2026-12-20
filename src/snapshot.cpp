#include "snapshot.h"

#include <cstring>
#include <type_traits>

namespace {

struct Writer {
    std::vector<uint8_t> out;

    void Bytes(const void* p, size_t n) {
        const uint8_t* b = (const uint8_t*)p;
        out.insert(out.end(), b, b + n);
    }
    template <typename T> void Pod(const T& v) {
        static_assert(std::is_trivially_copyable<T>::value, "only plain structs can be copied as bytes");
        Bytes(&v, sizeof(T));
    }
    template <typename T> void Vec(const std::vector<T>& v) {
        Pod((uint32_t)v.size());
        for (const T& e : v) Pod(e);
    }
    void Bools(const std::vector<bool>& v) {  // vector<bool> is special (packed bits)
        Pod((uint32_t)v.size());
        for (bool b : v) Pod((uint8_t)b);
    }
};

struct Reader {
    const std::vector<uint8_t>& in;
    size_t at = 0;
    bool ok = true;

    void Bytes(void* p, size_t n) {
        if (!ok || at + n > in.size()) { ok = false; return; }
        memcpy(p, in.data() + at, n);
        at += n;
    }
    template <typename T> void Pod(T& v) {
        static_assert(std::is_trivially_copyable<T>::value, "only plain structs can be copied as bytes");
        Bytes(&v, sizeof(T));
    }
    template <typename T> void Vec(std::vector<T>& v) {
        uint32_t n = 0;
        Pod(n);
        if (!ok || (size_t)n * sizeof(T) > in.size() - at) { ok = false; return; }
        v.resize(n);
        for (T& e : v) Pod(e);
    }
    void Bools(std::vector<bool>& v) {
        uint32_t n = 0;
        Pod(n);
        if (!ok || n > in.size() - at) { ok = false; return; }
        v.resize(n);
        for (uint32_t i = 0; i < n; i++) { uint8_t b = 0; Pod(b); v[i] = b != 0; }
    }
};

// One list of fields for both directions, so saving and loading can't drift apart.
template <typename IO, typename G> void Fields(IO& io, G& g) {
    // The mountain: camera, checkpoint, timer, gems, crumbled rock (the level itself both sides load).
    io.Pod(g.mountain.cam);
    io.Pod(g.mountain.activeCheckpoint);
    io.Pod(g.mountain.time);
    io.Pod(g.mountain.won);
    io.Vec(g.mountain.crumbles);
    io.Bools(g.mountain.gemTaken);
    io.Pod(g.mountain.gemsCollected);
    io.Pod(g.mountain.gemsTotal);
    io.Vec(g.mountain.level.tiles);  // crumbling '%' rock changes tiles
    // Players and the chain.
    io.Pod(g.playerCount);
    io.Pod(g.p1);
    io.Pod(g.p2);
    io.Pod(g.p3);
    io.Pod(g.p4);
    io.Vec(g.chain.links);
    io.Pod(g.chain.length);
    io.Vec(g.chain23.links);
    io.Pod(g.chain23.length);
    io.Vec(g.chain34.links);
    io.Pod(g.chain34.length);
    // Everything else on the mountain.
    io.Vec(g.kaboomers);
    io.Vec(g.plants);
    io.Vec(g.pads.pads);
    io.Pod(g.pads.wasGrounded);
    io.Pod(g.pads.fallSpeed);
    io.Vec(g.items.spawns);
    io.Vec(g.items.arrows);
    io.Pod(g.items.lash);
    io.Vec(g.gulls.lanes);
    io.Vec(g.gulls.gulls);
    io.Vec(g.gulls.bombs);
    io.Pod(g.gulls.spawned);
    io.Pod(g.gulls.hits);
    io.Vec(g.wolves.wolves);
    io.Pod(g.wolves.bites);
    io.Vec(g.yetis.yetis);
    io.Pod(g.yetis.timer);
    io.Pod(g.yetis.yeets);
    io.Pod(g.yetis.stomps);
    io.Pod(g.rock);
    io.Pod(g.van);  // so the joined players see the rock fall too
    io.Vec(g.effects.puffs);
}

}  // namespace

std::vector<uint8_t> SaveSnapshot(const Game& g) {
    Writer w;
    w.out.reserve(16384);
    Fields(w, g);
    return w.out;
}

bool LoadSnapshot(Game& g, const std::vector<uint8_t>& data) {
    Reader r{ data };
    Fields(r, g);
    return r.ok && r.at == data.size();
}

uint32_t SnapshotLayoutId() {
    // The sizes of everything copied as raw bytes, mixed into one number.
    const uint32_t sizes[] = {
        sizeof(Camera2D), sizeof(Crumble), sizeof(Player), sizeof(Body), sizeof(Kaboomer), sizeof(Plant),
        sizeof(JumpPad), sizeof(ItemSpawn), sizeof(Arrow), sizeof(WhipLash), sizeof(GullLane), sizeof(Gull),
        sizeof(FartBomb), sizeof(Wolf), sizeof(Yeti), sizeof(Rock), sizeof(Van), sizeof(Puff), sizeof(void*),
    };
    uint32_t h = 2166136261u;  // FNV-1a
    for (uint32_t s : sizes) { h ^= s; h *= 16777619u; }
    return h;
}
