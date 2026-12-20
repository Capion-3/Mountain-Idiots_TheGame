# assets/ — all game graphics, one folder per topic

| Folder | What | Made by |
|---|---|---|
| `characters/clients/` | Clients waiting at the summit: hiker, influencer, boss, watcher | `art/creatures.py` |
| `characters/<name>/` | Rudy, Bo, Big Bjorn (`bjorn`), Zippy, Ace, Grumbo: `idle`, `blink`, `step_a`, `step_b`, `jump`, `fall` (20×24) | `art/pixelart.py` |
| `enemies/kaboomer/` | Kaboomer faces `calm`, `angry`, `calm_flash`, `angry_flash` + `legs_a/b` | `art/pixelart.py` |
| `enemies/yeti/`, `enemies/wolf/`, `enemies/gull/` | Bastian's creatures: yeti (walk, arms up, stunned), wolf (run, stand, howl, scared), seagull (wings up/down, knocked out) | `art/creatures.py` |
| `tiles/` | Rock (plain, stone, crack, left/right edge), snow tops and corners, ice, crumbling rock (3 stages), spikes, icicles, plank (20×20) | `art/pixelart.py` |
| `items/` | Cabbage plant, gem, jump pad, checkpoint flags, summit flag; bow, whip, arrow (`art/creatures.py`) | `art/pixelart.py` |
| `decor/` | Pine, bush, boulder, sign, snowman, goat, cloud, bird (2 frames) | `art/pixelart.py` |
| `effects/` | Fart puffs (small, medium, large) | `art/pixelart.py` |
| `ui/` | Wooden buttons, parchment panel, stars, coin, base camp cabin; `ui/icons/` gear icons | `art/pixelart.py` |
| `backgrounds/mountains/` | Parallax layers 3 (far) … 1 (front), tinted per level theme | `art/backgrounds.py` |
| `packs/` | Downloaded CC0 packs, one folder each (not used directly in the game) | see `packs/README.md` |

Regenerate: `python3 art/pixelart.py art/preview assets`, `python3 art/creatures.py`, `python3 art/places.py`, `python3 art/cave.py` (cave tiles, crystal, stalactite, `backgrounds/cave/`) and `python3 art/backgrounds.py`. Cargo icons: `items/cargo/`. Job board and shop: `ui/cork_board`, `ui/note*`, `ui/wall_wood`, `ui/shelf`, `ui/tag`.
Which drawing goes in which folder is decided in `art/asset_paths.py`.
Editable LibreSprite files (`.ase`) are in `art/source/`.
