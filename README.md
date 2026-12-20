# MountainIdiots

A 2D couch co-op game about two to four players chained together, climbing a mountain.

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

## Playing over the network

Up to four can play: up to three join over the network, and gamepads 3 and 4
on any computer that runs the game add players 3 and 4 there. Everyone hangs
in one long chain, P1-P2-P3-P4. In
the main menu one picks **Host game (online)** and the other **Join game
(online)**: games on the local network show up there by themselves (the host
announces itself on UDP port 7778), so just pick one. You can also type an
address (`127.0.0.1` on the same computer, otherwise its IP, e.g.
`192.168.1.20`; the host shows its own at the bottom). Or from the command line:

```sh
make host        # or: ./mountainidiots --host [port]
make join        # or: ./mountainidiots --join 127.0.0.1
```

The host plays P1 and picks the level in the menus as usual; the first to
join plays P2, the next P3 and P4, each with WASD, the arrows or a gamepad
(on the character screen only the host has to get ready). A fifth is told the
game is full. If someone leaves, the ones after them move up a number and keep
their own player. Esc leaves. It doesn't matter who starts first. The host
runs the whole game and sends the joined players what to draw about 60 times
a second, so nobody gets out of sync. Everyone must run the same build (the
joined window says so if they don't). Default port: 7777.

Without the network, plug in a third and fourth gamepad: players 3 and 4
appear next to the last player in the chain (and leave when unplugged).

New to the game? Play **Test: tutorial** in Free play: one thing at a time,
with a note above each station. Every level starts with the expedition van
dropping you off.

## Controls

| Player | Move | In / out of the screen | Jump | Grip (hold) | Push / grab | Use item |
|--------|------|------------------------|------|-------------|-------------|----------|
| P1 (red)  | A / D | W / S | Space | Left Shift | Q | E |
| P2 (blue) | ← / → | ↑ / ↓ | Right Shift | - | . | Enter |

Gamepads work too: left stick / d-pad to move (up/down: in and out of the
screen), A to jump, RB / RT / X to grip, B / LB to push or grab, Y to use an item.

**Depth:** every ledge is a floor you can walk around on, into the screen and
back out (W/S, ↑/↓). We look at it from the side and a bit from above:
further back is drawn higher up, and the shadow under everyone shows how far
back they are. Players at different depths walk past each other, and you can
step aside to dodge a wolf, a Kaboomer or a fart bomb (they follow you in and
out, though). Rock fills the whole depth, so walls, ledges and chasms work as
before.

**Bow and whip** (`B` / `W` in the level): walk over one to pick it up. You
carry one at a time; it runs out (5 arrows / 8 lashes) and comes back at its
spot after 10 s.
- *Bow:* hold use to aim (the longer you hold, the higher), release to shoot.
  An arrow stuck in a wall sticks straight out: a little platform to land and
  jump on (jump up through it from below). Shoot a staircase up a wall. An
  arrow stuck in a ceiling has a rope hanging from it: grab it with grip and
  swing on it (both players can). Arrows blow up Kaboomers.
- *Whip:* press use and it hooks the nearest rock up ahead; swing on it while
  you hold use. It also knocks Kaboomers away and yanks an airborne partner in
  front of you to you.
- Jump to let go of a rope or the whip with a boost.

**Seagulls** fly past along `M` lanes now and then and drop fart bombs timed
to land on you. A hit shoves you and makes you let go of a grip, rope or whip.
Shoot them down with an arrow or the whip.

**Wolves** (`w` in a level; a few together make a pack) rest at their den
until one sees you. Then it howls and hunts you: almost as fast as you, it
hops up steps and over gaps and pounces when close. A bite shoves you and
makes you let go. Wolves can't climb, so high up on a wall you're safe. They
give up after a few seconds without seeing you; an arrow or the whip scares
them home.

Debug mode (F1) has test keys: **Y** spawns a yeti and **U** a hunting wolf
right next to you.

**The Yeti** shows up now and then (first after ~25 s, then every 25-45 s, one
at a time), just off screen on the ground near you, and plods slowly toward
the nearest player. If it catches you, it lifts you over its head and then
either yeets you sky high (your partner gets dragged up the chain too), or
slams you down and stomps on you, squishing you to a third of your size for
15 seconds. An arrow stuns it, the whip shoves it back. After a while it
wanders off.

Push / grab: hold it to hold your partner's hand (drag, carry, catch them as
they fall). Tap it to shove them up and away; tap it while they stand on your
head to boost them up. You can stand and jump on each other's heads.

`R` back to last checkpoint, `L` reload the level file, `F1` debug info.

Hold grip against any surface to lock in place, so your partner can hang and
swing below you. Jumping while gripping a wall kicks you off it.

**Hauling:** anchored (gripping or standing on the ground), hold push/grab while
your partner is out of reach to reel in the chain and pull them up to you. When
they reach you, you grab them automatically (let go to throw). Let go earlier
and the chain slowly pays back out.

Stand still on your partner's head and you ride along when they walk. Carrying
someone makes your jump half as high.

**Climbing:** while gripping a wall, hold the direction into the wall to climb
up it. Let go of the direction to hang still. At the top you swing up over the
edge. Hanging and climbing cost stamina (the bar above your head), twice as
fast with your partner hanging on the chain. When it runs out you let go.
Standing on the ground refills it. Gripping on the ground (as an anchor) is free.

## The mountain

The game opens on a main menu (Levels, Settings, Controls, Quit game). Every
`.txt` file in `levels/` shows up under Levels: `levelN.txt` as "Level N", any
other file as a test level. `Esc` or `P` pauses, `M` goes to the level select.

A level is a text file, e.g. `levels/level1.txt`. `#` rock, `.` air, `S` start,
`C` checkpoint, `G` goal, `K` Kaboomer, `P` cabbage plant, `J` jump pad,
`B` bow, `W` whip, `M` seagull lane,
`^` spikes, `v` icicles, `%` crumbling rock, `~` ice (slippery, can't be gripped),
`*` gem, decorations `T b o > m g`. A line `@theme day|dusk|night` sets the sky.
Edit it and press `L` in the game. Outside the level there is only air: fall out of the
bottom and you go back to the last checkpoint.

Eat a cabbage plant to get farts (green dots above your head). Each fart is a
mid-air double jump.

Jump pads (`J`, side-by-side J tiles make one wide pad) launch whoever lands
on them high into the air. Walking onto one does nothing. Land on it together,
or the chain yanks whoever stayed behind.

## Code layout

| File | What it does | Who |
|------|--------------|-----|
| `src/config.h` | All tuning numbers (speeds, chain elasticity, enemy settings) | Bastian |
| `src/player.*` | Player input, walking, jumping, gripping, climbing, stamina | Bastian |
| `src/chain.*`  | The physics chain (elastic links between the players) | Bastian |
| `src/enemy.*`  | Kaboomer: strolls until it sees you, then charges and explodes (jump over it!) | Bastian |
| `src/coop.*`   | Players vs each other: collision, push, grab | Bastian |
| `src/plant.*`  | Cabbage plants: eat one for fart double jumps | Bastian |
| `src/pad.*`    | Jump pads: land on one to get launched | Bastian |
| `src/items.*`  | Bow (rope arrows) and whip (swing hook) | Bastian |
| `src/gull.*`   | Seagulls that drop fart bombs | Bastian |
| `src/wolf.*`   | Wolves that hunt you | Bastian |
| `src/yeti.*`   | The Yeti: catches you and yeets you | Bastian |
| `src/net.*`    | Tiny TCP socket wrapper (no raylib) | Bastian |
| `src/snapshot.*` | The game packed into bytes for the network | Bastian |
| `src/netplay.*` | Network co-op: host and join | Bastian |
| `src/effects.*`| Visual effects: fart clouds | Bastian |
| `src/physics.*`| Shared physics helpers | Bastian |
| `src/level.*`  | Loads the mountain from text, tile collision | Josefine |
| `src/mountain.*` | Camera, checkpoints, big falls, goal, timer | Josefine |
| `src/game.*`   | Ties it all together: update loop and drawing | |

Progress logs: `docs/bastian.md`, `docs/josefine.md`.

## Tests

```bash
make test
```

Runs headless (no window): level parsing, collision, camera and checkpoints,
and the player/chain/Kaboomer physics.
