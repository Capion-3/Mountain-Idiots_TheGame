#pragma once
// A snapshot is everything the screen shows about a running game, packed into
// bytes: players, chain, enemies, items, camera, crumbled rock... The host
// sends one to the joined player about 60 times a second, and the joined
// player just draws it (it doesn't simulate anything itself).
//
// The structs are copied as raw bytes, so both sides must run the same build
// on the same kind of computer: SnapshotLayoutId() lets them check that.

#include <cstdint>
#include <vector>

#include "game.h"

std::vector<uint8_t> SaveSnapshot(const Game& g);
// False if the data is cut short or doesn't fit (then g may be half-updated).
bool LoadSnapshot(Game& g, const std::vector<uint8_t>& data);

// Changes whenever the size of what's in a snapshot changes (a new field).
uint32_t SnapshotLayoutId();
