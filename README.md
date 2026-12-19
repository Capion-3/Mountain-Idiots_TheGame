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

| Player | Move | Jump |
|--------|------|------|
| P1 (red)  | A / D | W |
| P2 (blue) | ← / → | ↑ |

`R` resets both players.
