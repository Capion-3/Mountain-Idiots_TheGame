# MountainIdiots

A 2D couch co-op game about two players chained together, climbing a mountain.

Built with C++ and [raylib](https://www.raylib.com/).

## Getting the code

raylib is included as a git submodule, so clone with:

```bash
git clone --recursive <repo-url>
# or, if you already cloned without --recursive:
git submodule update --init
```

## Build & run

Needs a C/C++ compiler and `make` (on macOS: `xcode-select --install`).

```bash
make run
```

The first build also compiles raylib, which takes a minute. Later builds are fast.

## Controls

| Player | Move | Jump | Grip (hold) |
|--------|------|------|-------------|
| P1 (red)  | A / D | W | Left Shift |
| P2 (blue) | ← / → | ↑ | Right Shift |

Gamepads work too: left stick / d-pad to move, A to jump, RB / RT / X to grip.

`R` resets, `F1` toggles debug info.

Hold grip against any surface to lock in place, so your partner can hang and
swing below you. Jumping while gripping a wall kicks you off it.

## Code layout

| File | What it does |
|------|--------------|
| `src/config.h` | All tuning numbers (speeds, chain elasticity, enemy settings) |
| `src/player.*` | Player input, walking, jumping, gripping |
| `src/chain.*`  | The physics chain (elastic links between the players) |
| `src/enemy.*`  | Kaboomer: walks up to you and explodes |
| `src/level.*`  | Placeholder test room (to be replaced by the mountain) |
| `src/physics.*`| Shared collision helpers |
| `src/game.*`   | Ties it all together: update loop and drawing |

## Tests

```bash
make test
```

Runs the physics headless (no window) and checks hanging, elasticity, dragging,
swinging, wall jumps and the Kaboomer.
