# Chapter 13: Genital view

## What view?

If the ground is at the bottom and the sky is at the top, it's a side view. If what you see is the character's helmet, as if the camera hung from the ceiling, it's a **genital** view. Serious books say *zenithal*, or *top-down*. We are not a serious book.

In genital view there's no gravity and no jumping: you walk in four directions and that's it. In return there are bullets, mazes, rocks to push and soldiers minding their own business. It's the view in **Sgt. Helmet's Training Day**, which is in `games/01_sgt_helmet`.

![Sgt. Helmet, at three times of the day](./img/13_helmet.png)

In this chapter we'll make a miniature, **Patrulla** (*Patrol*), with the Sergeant's drawings. And then we'll open up the real gaem to see what's inside.

![Patrulla: the four screens, top to bottom](./img/13_patrulla.png)

You start in room 3, at the very bottom. There are three detonators to collect, two locks, a key and a ghost.

## Setting up the patrol

Make a copy of the template in `games/patrulla`. You have all this in [`docs/es/ejemplos/cap13`](../es/ejemplos/cap13):

| File | Copy it to | What it is |
|---|---|---|
| `ts.png` | `gfx/ts.png` | The Sergeant's tileset: 48 tiles in three rows |
| `ss.png` | `gfx/ss.png` | The Sergeant, the enemies, the items, the bullet and the explosion |
| `hud_spr.png` | `gfx/hud_spr.png` | The HUD's icons and digits |
| `font.png` | `gfx/font.png` | The font |
| `gfx.spt` | `gfx/gfx.spt` | The `smsgfx` script, already done |
| `patrulla.apor` | `map/level0.apor` | The map, 1×4 screens |

In `dev/assets/levelset.h`, the starting position (remember that it shows up twice and the good one is the second) and the number of items:

```c
	const unsigned char l_scr_ini [] = 			{ 3 };
	const unsigned char l_ini_x [] = 			{ 7 };
	const unsigned char l_ini_y [] = 			{ 10 };
```

```c
const unsigned char l_player_max_objects [] =	{ 3 };
```

Don't build yet, as the Sergeant isn't Lala and he has to be introduced to the engine.

## Twelve cells

Lala only looks two ways. The Sergeant looks four ways, so he has four sets of drawings, three cells each:

![The twelve cells, in the order they go in spr_player](./img/13_celdas.png)

Go to `dev/assets/metasprites.h`. Delete what's there and put this:

```c
// The sergeant: right, left, up and down
const unsigned char * const spr_player [] = {
	sspl_00, sspl_01, sspl_02,
	sspl_03, sspl_04, sspl_05,
	sspl_06, sspl_07, sspl_08,
	sspl_09, sspl_10, sspl_11
};

// Enemies. The same drawings for both sides
const unsigned char * const spr_enems0 [] = {
	ssen_00, ssen_01, 0, 0, ssen_00, ssen_01, 0, 0,		// 1
	ssen_02, ssen_03, 0, 0, ssen_02, ssen_03, 0, 0,		// 2
	ssen_04, ssen_05, 0, 0, ssen_04, ssen_05, 0, 0,		// 3
	ssen_06, ssen_07, 0, 0, ssen_06, ssen_07, 0, 0,		// 4
	ssgh_00, ssgh_01, 0, 0, ssgh_00, ssgh_01, 0, 0,		// 32: ghost
	0, 0, 0, ssex_00									// 43: explosion
};

// Hotspots: nothing, detonator, card, burger
const unsigned char * const spr_hs [] = {
	0, ssit_01, ssit_02, ssit_00
};
```

Notice that there are no `_a` or `_b` cells any more. The drawings that look left come in the sheet, `smsgfx` doesn't make them by flipping the others. The Sergeant's rifle has to be drawn in the right hand.

Now you have to say in which cell each direction starts. In `config.h`, look for the cells section. The first block, the one inside `#ifdef PLAYER_TOP_DOWN`, is ours:

```c
	#define CELL_FACING_RIGHT 	0
	#define CELL_FACING_LEFT 	3
	#define CELL_FACING_UP 		6
	#define CELL_FACING_DOWN 	9
```

The engine puts one of those four numbers in `pfacing`, depending on where you are looking. What's left is choosing **which of the three cells**, and that's the job of `dev/my/player_frame_selector.h`, which you saw in chapter 9. Empty it and write:

```c
// Three drawings per side: 0, 1 and 2. Standing is 1, and walking 1, 0, 1, 2
psprid = pfacing + 1;
if (pvx || pvy) {
	rda = (frame_counter >> 2) & 3;
	if (rda == 1) -- psprid; else if (rda == 3) ++ psprid;
}
```

Three drawings make four steps, as the middle one is used twice. Leg, still, other leg, still. It's the oldest trick in the world and it always works.

## Curtain up

And at last, `config.h`. First you change the view and turn off everything that smells of platforms:

```c
#define PLAYER_TOP_DOWN
//#define PLAYER_HAS_JUMP
```

```c
//#define DIE_AND_RESPAWN
#define PLAYER_BOUNCES
```

`DIE_AND_RESPAWN` took you back to the place you jumped from. Nobody jumps here, so we swap it for a bounce when you get hit.

Then, the body:

```c
#define PLAYER_COLLISION_VSTRETCH_BG	-8
#define PLAYER_COLLISION_VSTRETCH_FG	-4
```

This is important. The Sergeant is 16 pixels tall, but in genital view **the top half is helmet**. With `-8`, only the bottom 8 pixels, the feet, count for the background. That way he can get close to a wall and cover a bit of it with his head, and he fits through gaps without getting caught. The second number is the same thing, but for creatures.

And how he walks:

```c
#define PLAYER_AX				24
#define PLAYER_RX				32
```

Lala speeds up little by little and slides a tiny bit when braking. The Sergeant doesn't slide: he plants himself. These values work for all four directions. So does top speed: it's `PLAYER_VX_MAX`.

## The armoury

You already know all the rest from chapter 10:

```c
#define PLAYER_CAN_FIRE
#define BULLET_PATTERN				TIROS_FIRST
#define PLAYER_PUSH_BOXES
#define ENABLE_BREAKABLE
#define BREAKABLE_BREAKING				31
#define BREAKABLE_ERASE					1
#define ENABLE_TILE_GET
#define ENABLE_FANTY
//#define ENEMS_FLICKER
```

In genital view, some things change for the better:

* You shoot **where you are looking**, up and down too. Nothing to set up.
* Rocks are pushed **in all four directions**. With four directions, pushing boxes goes from nuisance to puzzle.
* Locks can be above or below too.

Now yes: `build.bat` and off you go.

![Three things to do on patrol](./img/13_accion.png)

## The neighbour's maze

Maps in genital view have their own quirks. These are ours:

* **Corridors two tiles wide.** The Sergeant fits through one, but you have to aim. One is a door, and two is a corridor.
* **Exits that face each other.** If you leave through column 7 at the top, column 7 has to be free at the bottom of the screen above. It's the seam from chapter 3, but now on all four sides.
* **No rocks without a way out.** If someone pushes the rock to the wrong place, they should be able to leave the screen and come back. On coming back, the rock is again where you drew it on the map, unless you turn on the persistent things.
* **Plain ground, but not bald.** Grass nearly everywhere, and a pebble now and then. In the example map, tile 0 is grass and 1 is grass with pebbles.
* **Readable at a glance.** What you step on is green, and what you can't step on is another colour. Don't make people think with a soldier behind them.

## Real missions

Collecting three things is fine, but there are two **hostages** in the patrol's room 0 which do nothing yet. They are tile 33, with behaviour 34: a tile that can be picked up. Let's make it necessary to rescue them.

In `config.h`:

```c
#define PERSISTENT_TILE_GET
#define WIN_LEVEL_CUSTOM
```

The first one makes a rescued hostage stay rescued when you come back. The second tells the engine that winning is our business. Now, in `dev/my/`:

`extra_vars.h`:

```c
unsigned char hostages;
```

`extra_inits.h`:

```c
hostages = 0;
```

`on_tile_got.h`, which runs when you pick up a tile:

```c
++ hostages;
sfx_play (SFX_OBJECT, 0);
```

`extra_checks.h`, right before checking whether you've won:

```c
if (hostages == 2 && pobjs == PLAYER_MAX_OBJECTS) win_level = 1;
```

Four lines, and it's another mission. This is what the real Sergeant does, but on a grand scale.

## With the camera behind

The patrol is a column of four screens, so it's crying out for scrolling. Change `sections.txt` to

```
map level0.map
A
A
A
A
```

and build with `build.bat scroll`. That's it. Everything in chapter 12 is good here too.

The Sergeant uses the other mode, `MAP_SCROLL_VERTICAL`, which is for when **the whole gaem** is a single column of screens and no sections are needed. If you want it in your gaem, in `build.bat` change `-DMAP_SCROLL_SECTIONS` to `-DMAP_SCROLL_VERTICAL` and delete the line which calls `sections`. In `build.sh`, the same.

## Gutting the Sergeant

Open `games/01_sgt_helmet`. Everything in there is something you already know, only bigger.

### Eight levels with three maps

Drawing eight maps is exhausting. The Sergeant has **three maps** of 1×24 screens and **five sets of enemies**, and mixes them in `dev/assets/levelset.h`:

| Level | Map | Enemies | Starts in | Light |
|---|---|---|---|---|
| 1. FIRST BOOT! | C | 4 | 23 | day |
| 2. GET'EM SAFE | C | 4 | 17 | dusk |
| 3. EVIL COMPUTER | A | 0 | 23 | day |
| 4. NIGHT MISSION | B | 1 | 23 | night |
| 5. PEACE MAKER | C | 4 | 11 | night 2 |
| 6. GHOST ARMY! | A | 2 | 23 | dusk |
| 7. GHOST NIGHT | B | 3 | 23 | night 2 |
| 8. BIKE RENEWAL! | C | 4 | 5 | dusk |

Levels 1, 2, 5 and 8 are different stretches of the same map. 6 is 3 at another time of the day and with ghosts. Nobody complains, because **the mission changes**.

### Light, for free

The palettes aren't written by hand like the night in chapter 11. `smsgfx` makes them from a drawing with two rows: on top, the colours by day, and below, what each one turns into.

```
PALVARIANT night, pal_night.png
PALVARIANT dusk, pal_dusk.png
```

That makes `sms_pal_bg_night` and `sms_pal_spr_night`, which go straight into `l_pal_bg` and `l_pal_fg`. Each light costs 32 bytes.

### The rules

They are all in `dev/my/`, and nearly all of them fit on one screen:

| Hook | What it does there |
|---|---|
| `extra_routines.h` | The missions. A `switch (level)` checks whether you've got to the goal, whether there are hostages left, or whether you've taken the bomb to the motorbike. It also plants the bombs in the computer |
| `on_tile_got.h` | One hostage less, and shows it in the HUD |
| `on_enems_killed.h` | Ghosts give a key and stay dead |
| `on_tile_pushed.h` | Writes down where the rock went |
| `enems_custom.h` | And if the rock fell on an enemy, it crushes it or pushes it |
| `map_renderer_customization.h` | Sprinkles details on the grass and draws the computer, the bombs, the motorbike and the hostages |
| `on_entering_screen.h` | Each mission's messages |

Crushing soldiers with rocks is worth a stop. It's two hooks which talk to each other through variables. The first finds out that there's been a push:

```c
boulder_x = x1 << 4;
boulder_y = (y1 << 4) + 16;
boulder_on = 1;
```

The second runs for each enemy, and if `boulder_on` is 1 and the squares match, so long. At the end of the frame, `extra_routines.h` sets `boulder_on = 0`. The engine knows nothing about crushing soldiers, and it doesn't need to.

The `+ 16` is because **Y for creatures and for the player is 16 pixels below the map's**. That's also why `l_ini_y` starts counting at 1. If you do sums with positions and something ends up one tile too high, that's why.

### The rest

* Music and sound effects come from the Amstrad CPC, made with WYZTracker. `wyz2vgm` converts them.
* Bullets are limited (`MAX_AMMO`) and there are refills, which are type 4 hotspots.
* The soldiers who come out of the doors are pursuers, type 7 enemies.
* Life depends on the level: 5 in the short ones and 10 in the long ones.

## Down to business

### 1. Night

Give the patrol night light. Copy `pal_night.png` from `games/01_sgt_helmet/gfx` to your `gfx`, add the line `PALVARIANT night, pal_night.png` before `OUTPUT`, and change both palettes in `levelset.h`.

### 2. Soldier crusher

Copy the rock invention. You need `on_tile_pushed.h`, `enems_custom.h` and the variables `boulder_x`, `boulder_y`, `boulder_dx`, `boulder_dy` and `boulder_on` in `extra_vars.h`. Don't forget to turn `boulder_on` off at the end of the frame.

### 3. The key-keeping ghost

Remove the card from room 1 and have the ghost give it when it dies. Hint: `on_enems_killed.h`, `_en_t == 6` and `++ pkeys`. But watch out, the ghost is **behind** the locks. You'll have to move it.

### 4. Your neighbourhood

Change the tileset to the streets of your home town, and the Sergeant to your aunt with her shopping trolley. Four directions, three drawings each. You know how it goes.

## Summing up

* `PLAYER_TOP_DOWN`, and jumping goes out.
* Four sets of cells: right, left, up and down. The `CELL_FACING_*` say where each one starts.
* Feet bump and heads don't: `PLAYER_COLLISION_VSTRETCH_BG` at `-8`.
* Maps, enemies and lights are mixed. Three maps are enough for eight levels.
* Missions are `WIN_LEVEL_CUSTOM` and four lines in `my/`.

The Sergeant fits in 128 KB with room to spare. But some don't: in the next chapter, the cartridge fills up and we have to learn to share it out.

[← Chapter 12: Scrolling](./tutorial-ch12.md) · [Index](./README.md) · [Chapter 14: Banks and memory →](./tutorial-ch14.md)
