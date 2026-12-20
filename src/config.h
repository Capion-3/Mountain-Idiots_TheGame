#pragma once
// All gameplay tuning in one place. Units: pixels, seconds, "player masses".

namespace cfg {

// Window / simulation
constexpr int   SCREEN_W   = 1280;
constexpr int   SCREEN_H   = 720;
constexpr float FIXED_DT   = 1.0f / 120.0f;  // gameplay step
constexpr int   SUBSTEPS   = 16;             // physics substeps per gameplay step
constexpr float GRAVITY    = 1800.0f;

// Player
constexpr float PLAYER_SIZE     = 40.0f;
constexpr float PLAYER_MASS     = 1.0f;
constexpr float GROUND_SPEED    = 320.0f;   // top walking speed
constexpr float GROUND_ACCEL    = 3000.0f;  // speeding up / turning on the ground
constexpr float GROUND_FRICTION = 1200.0f;  // slowing down with no input (< GRAVITY, so a
                                            // hanging partner drags you unless you grip)
constexpr float AIR_ACCEL       = 1100.0f;  // steering / swing pumping in the air
constexpr float AIR_MAX_SPEED   = 320.0f;   // input can't push faster than this (the chain can)
constexpr float SWING_ACCEL     = 1400.0f;  // pumping while hanging on a taut chain
constexpr float SWING_MAX_SPEED = 950.0f;
constexpr float JUMP_SPEED      = 680.0f;
constexpr float JUMP_BUFFER     = 0.10f;    // jump pressed slightly early still counts
constexpr float WALL_JUMP_PUSH  = 280.0f;   // sideways kick when jumping off a wall grip
constexpr float GRIP_REACH      = 3.0f;     // how close to a surface you must be to grip
constexpr float REGRIP_COOLDOWN = 0.25f;    // after jumping off a grip

// Chain
constexpr float CHAIN_LENGTH      = 240.0f;   // rest length between player centers
constexpr int   CHAIN_SEGMENTS    = 16;
constexpr float CHAIN_MASS        = 0.4f;     // total mass of the links (a player is 1.0)
constexpr float CHAIN_COMPLIANCE  = 0.0025f;  // per-link softness: higher = more elastic
constexpr int   CHAIN_ITERATIONS  = 2;        // solver passes per substep
constexpr float CHAIN_MAX_STRETCH = 0.35f;    // hard cap: never longer than +35%
constexpr float CHAIN_DAMPING     = 6.0f;     // kills bungee bouncing between the players
constexpr float CHAIN_LINK_DRAG   = 2.0f;     // air drag on the links themselves
constexpr float CHAIN_FRICTION    = 0.03f;     // links sliding over terrain (Coulomb mu)
constexpr float CHAIN_LINK_RADIUS = 4.0f;

// Climbing rock walls (player.cpp): hold grip against a wall + push into it
constexpr float ICE_ACCEL_FACTOR    = 0.15f;  // on ice: walking speeds up this much slower (Josefine)
constexpr float ICE_FRICTION_FACTOR = 0.04f;  // and you slide: friction is almost gone
constexpr float CLIMB_SPEED         = 110.0f;
constexpr float STAMINA_HANG_DRAIN  = 0.12f;  // per second hanging off the ground (~8 s)
constexpr float STAMINA_CLIMB_DRAIN = 0.25f;  // per second climbing (~4 s)
constexpr float STAMINA_LOAD_FACTOR = 2.0f;   // drains this much faster with your partner on the chain
constexpr float STAMINA_REGEN       = 0.8f;   // per second standing on the ground
constexpr float STAMINA_TO_REGRIP   = 0.2f;   // after running out, need this much back to grip in the air
constexpr float MANTLE_HOP_UP       = 480.0f; // reaching the top of a wall: swing up over the edge
constexpr float MANTLE_HOP_SIDE     = 160.0f;

// Bow and whip (items.cpp): pick up by walking over, one item at a time.
constexpr int   BOW_ARROWS        = 5;
constexpr int   WHIP_USES         = 8;
constexpr float ITEM_RESPAWN_TIME = 10.0f;  // the pickup comes back this long after being taken
constexpr float ARROW_SPEED       = 1000.0f;
constexpr float ARROW_GRAVITY     = 700.0f;
constexpr float BOW_MIN_ANGLE     = 5.0f;   // degrees above horizontal for a quick tap...
constexpr float BOW_MAX_ANGLE     = 80.0f;  // ...rising to this while you hold the button
constexpr float BOW_AIM_TIME      = 0.7f;   // seconds from min to max angle
constexpr float ROPE_LENGTH       = 160.0f; // rope hanging from a stuck arrow
constexpr float ROPE_GRAB_REACH   = 26.0f;  // how close to the rope you must be to grab it
constexpr int   MAX_ARROWS        = 6;      // stuck arrows in the world (the oldest disappears)
constexpr float WHIP_RANGE        = 260.0f;
constexpr float WHIP_PULL         = 550.0f; // pulls an airborne partner toward you
constexpr float WHIP_KNOCKBACK    = 450.0f; // knocks a Kaboomer away
constexpr float SWING_JUMP_BOOST  = 400.0f; // jumping off a rope/whip

// Seagulls (gull.cpp): fly past along 'M' lanes and drop fart bombs
constexpr float GULL_SPEED          = 220.0f;
constexpr float GULL_MIN_INTERVAL   = 6.0f;    // seconds between gulls on a lane...
constexpr float GULL_MAX_INTERVAL   = 11.0f;   // ...picked at random in this range
constexpr float GULL_DROP_COOLDOWN  = 1.2f;
constexpr float GULL_AIM_SLACK      = 8.0f;    // drops when the bomb would land this close to a player's middle
constexpr float GULL_HIT_RADIUS     = 22.0f;   // arrows / whip hit it this close
constexpr float BOMB_GRAVITY        = 900.0f;
constexpr float BOMB_KNOCKBACK      = 320.0f;  // getting hit: shoved sideways and down, and you let go

// Yeti (yeti.cpp): shows up now and then, plods after you, yeets you
constexpr float YETI_FIRST_SPAWN  = 15.0f;   // seconds into a level before the first one
constexpr float YETI_MIN_INTERVAL = 25.0f;   // then a new one every...
constexpr float YETI_MAX_INTERVAL = 45.0f;   // ...this many seconds (random), one at a time
constexpr float YETI_W            = 52.0f;
constexpr float YETI_H            = 64.0f;
constexpr float YETI_SPEED        = 70.0f;   // slow: you can outrun it
constexpr float YETI_ACCEL        = 400.0f;
constexpr float YETI_JUMP         = 560.0f;  // hops up a step when a wall is in the way
constexpr float YETI_HOLD_TIME    = 0.6f;    // holds you over its head this long, then either...
constexpr float YETI_YEET_SPEED   = 2600.0f; // ...THROWS you sky high (about straight up, a bit to a random side)...
constexpr float YETI_YEET_SPREAD  = 25.0f;   //    degrees off straight up, at most
constexpr float SQUISH_TIME       = 15.0f;   // ...or slams you down and STOMPS you: a third of your size this long
constexpr float SQUISH_SCALE      = 1.0f / 3.0f;
constexpr float YETI_ROAR_TIME    = 2.0f;    // pause after a throw
constexpr float YETI_STUN_TIME    = 2.5f;    // hit by an arrow
constexpr float YETI_LIFETIME     = 45.0f;   // then it wanders off (disappears when off screen)

// Wolves (wolf.cpp): 'w' in the level, they hunt you when they see you
constexpr float WOLF_W           = 44.0f;
constexpr float WOLF_H           = 28.0f;
constexpr float WOLF_SIGHT       = 420.0f;
constexpr float WOLF_HOWL_TIME   = 0.5f;    // howls before the chase
constexpr float WOLF_SPEED       = 290.0f;  // just under your 320: you can barely outrun them
constexpr float WOLF_ACCEL       = 900.0f;
constexpr float WOLF_JUMP        = 520.0f;  // hops up steps (~2 tiles) and over gaps
constexpr float WOLF_POUNCE_RANGE = 130.0f;
constexpr float WOLF_POUNCE_SPEED = 380.0f;
constexpr float WOLF_BITE_KNOCK  = 420.0f;  // a bite shoves you (and you let go)
constexpr float WOLF_BACK_OFF    = 1.0f;    // backs off this long after a bite
constexpr float WOLF_GIVE_UP     = 3.0f;    // stops hunting after not seeing anyone this long
constexpr float WOLF_SCARED_TIME = 5.0f;    // runs home after an arrow / the whip

// Cabbage plants and fart double jumps (plant.cpp, player.cpp)
constexpr int   CABBAGE_FARTS      = 3;      // farts you get from eating one plant
constexpr int   MAX_FARTS          = 6;
constexpr float FART_JUMP_SPEED    = 620.0f; // the mid-air second jump
constexpr float PLANT_REGROW_TIME  = 8.0f;   // an eaten plant grows back after this

// Jump pads (pad.cpp): land on one and it launches you
constexpr float PAD_LAUNCH_SPEED   = 1300.0f;  // ~8 tiles high (the chain has to be lifted too)
constexpr float PAD_MIN_LAND_SPEED = 150.0f;   // falling at least this fast counts as landing on it

// Push / grab between the players (coop.cpp)
constexpr float INTERACT_REACH = 60.0f;   // centers this close can push/grab (touching = 40)
constexpr float GRAB_HOLD_TIME = 0.18f;   // let go sooner than this = push, later = throw
constexpr float PUSH_SPEED     = 900.0f;
constexpr float PUSH_LIFT      = 0.8f;    // how much a push aims upward
// Hauling: anchored (gripping or on the ground) + hold push/grab with your
// partner out of reach = reel in the chain, pulling them up to you.
constexpr float HAUL_SPEED          = 160.0f;  // chain shortens this fast (px/s)
constexpr float CHAIN_PAYOUT_SPEED  = 300.0f;  // lets back out to full length after
constexpr float CHAIN_MIN_LENGTH    = 40.0f;    // reeled in all the way: partner within grab reach
constexpr float HAUL_MAX_STRETCH    = 1.5f;    // never reel in past what the chain follows (stuck partner = stall, not a slingshot)
constexpr float STAMINA_HAUL_DRAIN  = 0.15f;   // extra per second while hauling on a wall
constexpr float CARRY_JUMP_FACTOR = 0.707f;  // jump speed with your partner on your head (half the height)
constexpr float MAX_SEPARATION_SPEED = 150.0f;  // overlapping players drift apart, not explode

// Kaboomer (exploding enemy)
constexpr float KABOOMER_SIZE         = 36.0f;
constexpr float KABOOMER_PATROL_SPEED = 40.0f;   // calm: strolls back and forth
constexpr float KABOOMER_SIGHT_RANGE  = 450.0f;  // sees you this far away (not through rock)
constexpr float KABOOMER_ALERT_TIME   = 0.35f;   // freezes and glares before rushing
constexpr float KABOOMER_RUSH_SPEED   = 380.0f;  // top speed when angry
constexpr float KABOOMER_RUSH_ACCEL   = 900.0f;  // speeding up AND braking: low = skids past you if you jump
constexpr float KABOOMER_OVERSHOOT_TIME = 0.4f;  // keeps charging this long after running past you
constexpr float KABOOMER_FORGET_TIME  = 2.0f;    // calms down after not seeing you this long
constexpr float KABOOMER_FUSE_TIME    = 0.6f;    // seconds of blinking after it touches you
constexpr float KABOOMER_BLAST_RADIUS = 170.0f;  // players inside this get launched
constexpr float KABOOMER_BLAST_POWER  = 1800.0f; // launch speed right at the center
constexpr float KABOOMER_RESPAWN_TIME = 3.0f;

// --- Depth (Bastian): every ledge is a floor you can walk around on, into the
// screen. z = 0 is the front edge, z = DEPTH the back. Rock fills all of it.
constexpr float DEPTH        = 100.0f;  // how deep the floors are
constexpr float DEPTH_MID    = 50.0f;   // where everyone starts
constexpr float DEPTH_PAD    = 14.0f;   // a player's middle stays this far from the edges
constexpr float DEPTH_VIEW   = 0.4f;    // drawn this many px higher per px further back
constexpr float DEPTH_SPEED  = 220.0f;  // top walking speed in and out of the screen
constexpr float DEPTH_ACCEL  = 1800.0f;
constexpr float DEPTH_AIR_ACCEL = 600.0f;
constexpr float DEPTH_HIT    = 30.0f;   // things this close in depth can hit each other

}  // namespace cfg
