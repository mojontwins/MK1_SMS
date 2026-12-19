# `config.h` manual

Every directive, one by one. If this is the first time you open `config.h`, start with [chapter 6](./tutorial-ch06.md).

**How to read it.** 🔘 is a switch: with `//` in front it's off. The rest have a value. What the template comes with is in brackets. "Needs" means that otherwise it doesn't compile or does nothing.

Speeds are in **64ths of a pixel per frame**: 64 is 50 pixels per second. Times are in **frames**: 50 is one second.

Contents: [General](#general) · [Collisions](#collisions) · [Boxes, keys and death](#boxes-keys-and-death) · [Special tiles](#special-tiles) · [Extras](#extras) · [Enemies](#enemies) · [Items](#carrying-items) · [Fists and bullets](#fists-and-bullets) · [Scripting](#scripting-and-interactives) · [View and movement](#view-and-movement) · [HUD](#hud-and-texts) · [Movement values](#movement-values) · [Cells](#cells) · [Music and sound effects](#music-and-sound-effects) · [Speed](#going-faster) · [From the NES](#nes-souvenirs)

## General

| Directive | What it does |
|---|---|
| `MAP_W`, `MAP_H` | Map size in screens. In the template they come from the `.apor`. With several levels, use the ones of the map with the most screens |
| `MAP_SIZE` | `MAP_W*MAP_H`. Leave it alone |
| `PLAYER_LIFE` (5) | Initial life. You die when hit **with life at 0** |
| `PLAYER_REFILL` (1) | Life given by a refill |
| `LIMIT_LIFE` 🔘 | Not in the template: add it. Refills don't go over `PLAYER_LIFE` |
| `MULTI_LEVEL` 🔘 (on) | Data comes from `assets/levelset.h`, per level. Leave it on even if there's only one |
| `MAX_LEVELS` (1) | How many levels there are |
| `MAX_FLAGS` (2) | How many `flags` there are. One byte of RAM each |
| `SCR_INI`, `PLAYER_INI_X`, `PLAYER_INI_Y` | Starting screen and square. Y starts at 1. With `MULTI_LEVEL` they come from `l_scr_ini`, `l_ini_x` and `l_ini_y` |
| `ENABLE_CHEAT` 🔘 (on) | Up + button 1 + button 2 skips the level. Turn it off when publishing, if you like |
| `DEBUG_LEVEL`… | They are in `game.c` and aren't used. For testing, `-DTEST_SCR_INI` |

### Winning

The first one which is on is used, in this order:

| Directive | You win when… |
|---|---|
| `WIN_LEVEL_CUSTOM` 🔘 | Your code sets `win_level` to 1 |
| (`ACTIVATE_SCRIPTING`) | The script does `WIN` |
| `PLAYER_MAX_OBJECTS` | You carry **exactly** that many items |
| `SCR_END`, `PLAYER_END_X`, `PLAYER_END_Y` | You get to that screen and square. Y starts at 1 |

### Hotspot types

| Directive | What it is |
|---|---|
| `HOTSPOT_TYPE_OBJECT` (1) | Item |
| `HOTSPOT_TYPE_KEYS` (2) | Key |
| `HOTSPOT_TYPE_REFILL` (3) | Life refill |
| `HOTSPOT_TYPE_AMMO` | Bullets. Needs `MAX_AMMO` |
| `HOTSPOT_TYPE_TIME` | Time. Needs `ENABLE_TIMER` |
| `HOTSPOT_TYPE_RESONATOR`, `HOTSPOT_TYPE_RESONATOR_ON` | Resonator, and the drawing it has while it's running. They need `ENABLE_RESONATORS` |
| `HOTSPOT_TYPE_STAR` | Not in the template. A second collectable, counted in `pstars` |

### Map format

Only **one** on. There's plenty of room on the Master System, so the one that comes on is the good one.

| Directive | What it is |
|---|---|
| `MAP_FORMAT_RAW_CHRROM` 🔘 (on) | Uncompressed: 192 bytes per screen, up to 85 different screens per bank. It's what `rawmapchrrom` makes |
| `MAP_FORMAT_PACKED`, `MAP_FORMAT_RLE16`, `MAP_FORMAT_RLE44`, `MAP_FORMAT_RLE53` 🔘 | Compressed ones from the NES, with 16 or 32 tiles, in the fixed 32 KB. They need their converters, and the one above off |
| `MAP_FORMAT_RLE44_CHRROM`, `MAP_FORMAT_RLE53_CHRROM` 🔘 | Compressed, in the data banks |
| `MAP_WITH_DECORATIONS` 🔘 | Loose tiles on top, for the 16 tile formats. Needs `l_decos` in `levelset.h` |
| `MAP_RENDERER_COMPLEX` 🔘 (on) | Puts the screen together in memory before drawing it. Needed for `map_renderer_customization.h` and for the `CHRROM` formats |

### Scrolling

`MAP_SCROLL_SECTIONS` is set by `build.bat scroll`, not by `config.h`: [chapter 12](./tutorial-ch12.md). `MAP_SCROLL_VERTICAL` is the whole map in a single vertical section, and the map has to be one screen wide.

| Directive | What it does |
|---|---|
| `SCROLL_ZONE_LEFT`, `SCROLL_ZONE_RIGHT` (96, 144) | Not in the template. Between those X, the horizontal camera doesn't move |
| `SCROLL_ZONE_TOP`, `SCROLL_ZONE_BOTTOM` (64, 104) | Not in the template. The same with Y, vertically |
| `SCROLL_MAX_SPEED` (3) | Not in the template. How many pixels per frame the camera moves at most |

### Graphics and banks, for big gaems

| Directive | What it does |
|---|---|
| `LEVEL_GFX_SETS` 🔘 | Each level loads its tileset and its sprites. Needs `LEVEL_BG_VRAM` and `LEVEL_SPR_VRAM` (where they go), and `l_bg_tiles` and `l_spr_set` in `levelset.h`. Chapter 14 |
| `LEVEL_TMAPS_RAM` | Metatiles are in a bank and are copied to RAM. The value is the size: 8 bytes per tile |
| `SPR_STREAM_RES` | The main character is copied to VRAM as it's drawn. Needs `SPR_STREAM_BUF` (size of one drawing) and `SPR_STREAM_VRAM`. Chapter 15 |
| `CODE_BANK` (2) 🔘 | Part of the engine goes to a bank and makes room in the 32 KB. Needs `@codebank 2 N` in `res.lst`, which sets N bytes aside. Chapter 14 |
| `TEXTS_BANK` 🔘 | The texts for the boxes are in a bank |

## Collisions

The main character is **8×16** to the engine, centred at the bottom, no matter how it's drawn.

| Directive | What it does |
|---|---|
| `PLAYER_COLLISION_VSTRETCH_BG` (−4) | How much it grows at the head against the **scenery**. Negative, it shrinks |
| `PLAYER_COLLISION_VSTRETCH_FG` (4) | The same against **enemies** |
| `ENEMS_COLLISION_VSTRETCH_FG` (0) | How much enemies grow. Use 8 if they are 32 tall |
| `SMALL_COLLISION`, `TALL_COLLISION` 🔘 | Not in the template. How high you end up when stepping on an enemy: 14 or 24 pixels above, instead of 12 |

## Boxes, keys and death

| Directive | What it does |
|---|---|
| `PLAYER_PUSH_BOXES` 🔘 | Tile 14, with behaviour 11, can be pushed |
| `FIRE_TO_PUSH` 🔘 | Only if you press button 1 |
| `FIRE_TO_PUSH_HELD` 🔘 | Not in the template. With `FIRE_TO_PUSH`, holding it is enough |
| `ENABLE_PUSHED_SCRIPT` 🔘 | Pushing runs the script. What happened is left in the `flags` `PUSHED_TILE_FLAG`, `PUSHED_TO_X_FLAG` and `PUSHED_TO_Y_FLAG` |
| `DEACTIVATE_KEYS` 🔘 | No keys or locks |
| `DEACTIVATE_OBJECTS` 🔘 | No items |
| `DIE_AND_RESPAWN` 🔘 (on) | When hit, you go back to the last safe place you jumped from |
| `DIE_AND_REENTER` 🔘 | And the screen is loaded again too |
| `DIE_AND_REINIT` 🔘 | Or the level starts again, keeping whatever life is left. Needs `DIE_AND_RESPAWN` |
| `PLAYER_FLICKERS` (100) | Frames of invulnerability |
| `PLAYER_BOUNCES` (16) 🔘 | Bounces off, and can't be hit during those frames. To be used **without** `DIE_AND_RESPAWN` |
| `KILL_PLAYER_CUSTOM` 🔘 | You write what happens when hit, in `my/player_kill_custom.h`. If it's empty, nothing good happens |
| `WALLS_STOP_ENEMIES` 🔘 | Enemies bump into the scenery |
| `NO_V_BOOST_WHEN_FLICK` 🔘 | No courtesy nudge when going to the screen above |

## Special tiles

Each one works with a **behaviour**, which you set in Aportador.

| Directive | Beh. | What it does |
|---|---|---|
| (always) | 1, 4, 8, 10 | Kills, platform, solid, lock |
| `ENABLE_QUICKSANDS` 🔘 | 2 | Quicksand. You sink at `PLAYER_VY_SINKING` |
| `ENABLE_BREAKABLE` 🔘 | 24 | Breaks with bullets, punches or stomps |
| `ENABLE_LADDERS` 🔘 | 32 | Ladders. You climb at `PLAYER_VY_LADDERS` |
| `ENABLE_TILE_GET` 🔘 | 34 | Picked up as you go past, like coins. Lets you know in `my/on_tile_got.h` |
| `ENABLE_CONVEYORS` 🔘 | 40, 41 | Conveyor belt to the left, to the right. They move at `PLAYER_VX_CONVEYORS` |
| `ENABLE_SLIPPERY` 🔘 | 68, 72 | Ice, as a platform or as ground. Uses `PLAYER_AX_ICE` and `PLAYER_RX_ICE` |
| `ENABLE_TRAMPOLINES` 🔘 | 74 | Trampoline |
| `NO_HORIZONTAL_EVIL_TILE` 🔘 | 1 | They hurt, but you don't get stuck when touching them sideways |
| `CUSTOM_CENTER_DETECTIONS` 🔘 | — | To make up your own in `my/custom_center_detections.h` |

About breakable blocks:

| Directive | What it does |
|---|---|
| `BREAKABLE_LIFE` (2) | Hits they take |
| `BREAKABLE_ANIM` 🔘 (on) | You see them break |
| `BREAKABLE_BREAKING` (8), `BREAKABLE_ERASE` (0) | Tile while it breaks, and the one that's left |
| `BREAKABLE_MAX` (4), `BREAKABLE_MAX_FRAMES` (8) | How many at once and how long they take |
| `BREAKABLE_WALKABLE` 🔘 | They break when you step on them |
| `PERSISTENT_BREAKABLE` 🔘 | Not in the template. They stay broken. Needs `PERSISTENT_TILE_GET` |

`PERSISTENT_TILE_GET` 🔘 remembers the tiles picked up in each screen. Without scrolling it takes **24 bytes of VRAM per screen** from `MAP_CLEAR_LIST_ADDRESS`, which has to point to a **free** place, and it's good for maps of up to 32 screens. The template's (`0x3400`) is after the sprites: while you use it, you have 160 sprite patterns left instead of 192. With scrolling it goes in RAM and there's nothing to do.

## Extras

### Propellers

`ENABLE_PROPELLERS` 🔘: a tile which blows upwards. Needs four 8×8 patterns in a row, two 16×8 drawings, declared in `gfx.spt` as `CHARSET propellers`.

| Directive | What it does |
|---|---|
| `PROPELLER_TILE` (24) | The propeller's tile |
| `PROPELLERS_MAX` (6) | Maximum per screen. Respect it, as it isn't checked |
| `PROPELLERS_MAX_LENGTH` (5) | How many tiles up it blows. If off, up to the ceiling |
| `PROPELLERS_BASE_PATTERN` | First pattern |
| `PROPELLERS_ON_BY_DEFAULT` 🔘 | They start running. If not, turn them on with `propellers_on = 1` |

### Shines, springs and resonators

| Directive | What it does |
|---|---|
| `ENABLE_SHINES` 🔘 | `SHINING_TILE` (23) tiles sparkle. Uses two sprites from `SHINES_BASE_PATTERN` |
| `SHINES_MAX` (8) | Maximum. It has to be a power of 2 |
| `ENABLE_SPRINGS` 🔘 | Stepping on `SPRING_TILE` (10) makes a `SPRING_SPIKE_TILE` (11) come out on top |
| `SPRINGS_NEED_POSSEE` 🔘 | Only if you really step on it, not when passing over |
| `SPRINGS_ON_BY_DEFAULT` 🔘 | They start active. If not, `springs_on = 1` |
| `ENABLE_RESONATORS` 🔘 | Hotspots which, when jumped on, stop the enemies for ten seconds. Needs both hotspot types |
| `RESONATOR_BASE_PATTERN` | First sprite of the digits for the countdown |
| `RESONATOR_COUNTER_OFFS_X`, `RESONATOR_COUNTER_OFFS_Y` (4, 7) | Where the countdown shows |
| `RESONATOR_CHANGE_BG_PAL`, `RESONATOR_CHANGE_SPR_PAL` 🔘 | Palettes while it lasts |

### Warps, warnings and the use animation

| Directive | What it does |
|---|---|
| `ENABLE_SIMPLE_WARPERS` 🔘 | Enemies of type `FF` which take you to another screen. The attribute is the screen, and the end of the stroll, the position |
| `SIMPLE_WARPERS_BASE_SPRID` (0) | Their drawing in `spr_enems` |
| `SIMPLE_WARPERS_FIRE_BUTTON` 🔘 (on) | You have to press button 1 |
| `ENABLE_NO` 🔘 | A "no!" shows over the main character when something can't be done |
| `NO_METASPRITE`, `NO_OFFS_X`, `NO_OFFS_Y` | Its drawing and where it shows. **Change the drawing**: `ssit_06` doesn't exist in the template |
| `ENABLE_USE_ANIM` 🔘 | Items are taken with button 1, with an animation |
| `USE_ANIM_MAX_FRAMES` (13), `USE_ANIM_INTERACT_ON` (7), `USE_ANIM_FRAMES_PER_STEP` (4) | How many steps it has, in which one the item is taken, and how long each one lasts |

### Clock

| Directive | What it does |
|---|---|
| `ENABLE_TIMER` 🔘 | Countdown in `timer`, second by second. It doesn't show by itself: [chapter 9](./tutorial-ch09.md#1-against-the-clock) |
| `TIMER_INITIAL` (5) | Where it starts from |
| `TIMER_START_ON` 🔘 | It starts running. If not, `timer_on = 1` |
| `TIMER_RESET_ON_ENTER` 🔘 (on) | Starts again in each screen |
| `TIMER_REFILL` (0) | What a refill gives. 0 is "fill it up" |
| `TIMER_SOUND` (10) | Beeps below that number |
| `TIMER_TIME_FLAG`, `TIMER_ZERO_FLAG` | `flags` where the time is written, and whether it got to zero |

## Enemies

### General

| Directive | What it does |
|---|---|
| `ENEMS_IN_CHRROM` 🔘 (on) | Enemies are in the data banks. Don't turn it off |
| `ENEMS_LIFE_GAUGE` (1) | Hits they take |
| `NEEDS_LIFE_GAUGE_LOGIC` 🔘 | Keeps track of each creature's life. It turns itself on when some creature takes more than one hit. Turn it on by hand if it's you who sets the life in a hook, as with bosses |
| `ENEMS_FLICKER` 🔘 (on) | They flicker when hit. If you turn it off there's an explosion, and the `ENEMS_EXPLODING_CELL` cell has to be drawn |
| `ENEMS_FLICKER_ONLY_ON_DYING` 🔘 | They only flicker on the last hit |
| `ENEMS_EXPLODING_CELL` (43) | The explosion's cell in `spr_enems`. The template **doesn't have it** |
| `ENEMS_EXPLODING_CELLS_HIDES` 🔘 | The explosion replaces the enemy, instead of going on top |
| `ENEMS_OCCLUDING_CELL` (42) | Cell which covers the hole that saws and jumpers come out of |
| `ENEMS_ENABLE_DYING_FRAME` 🔘 | Uses the enemy's fourth cell when dying |
| `ENEMS_TOUCHED_FRAMES` (8) | How long a hit lasts |
| `ENEMS_TREMBLE` 🔘 | They tremble when hit |
| `ENEMS_INVINCIBILITY` (25) 🔘 | They can't be hit again during those frames |
| `ENEMS_RECOIL_ON_HIT` (2) 🔘 | They are pushed back at that many pixels per frame |
| `ENEMS_RECOIL_OVER_BOUNDARIES` 🔘 | Even if they leave their stroll |
| `ENEMS_CAN_RESPAWN` 🔘 | They come back after a while if the attribute has something in its high digit |
| `PERSISTENT_ENEMIES` 🔘 | They remember where they were when you come back. 4 bytes of RAM per enemy |
| `PERSISTENT_DEATHS` 🔘 | The dead stay dead. 1 byte per enemy |
| `PERSISTENT_DEATHS_CUSTOM` 🔘 | Not in the template. You decide which ones, in `my/on_enems_killed.h` |
| `COUNT_KILLED_IN_FLAG` | Not in the template. Counts them in that `flag` too |
| `ENEMIES_SUFFER_ON_PLAYER_COLLISION` 🔘 | If they touch you, it hurts both |

### The types

The **type** and the **attribute** are set in Aportador. The **base** is the first cell in `spr_enems` (each row in the table is 8).

| Type | Directive | What it is | Attribute | Base |
|---|---|---|---|---|
| 1, 2, 3 | — | On patrol | Speed: 1, 2 or 4 | 0, 8, 16 |
| 4 | — | Platform | Speed | 24 |
| 41 to 43 (hex) | `ENABLE_PUNCHIES` 🔘 | On patrol, and punch | Speed | `PUNCHIES_BASE_SPRID` |
| 81 to 83 (hex) | `ENABLE_SHOOTIES` 🔘 | On patrol, and shoot | Speed | `SHOOTIES_BASE_SPRID` |
| 5 | `ENABLE_STEADY_SHOOTERS` 🔘 | Turret. Shoots towards the end of its stroll | Seconds between shots, minus one | `STEADY_SHOOTERS_BASE_SPRID` |
| 6 | `ENABLE_FANTY` 🔘 | Flies after you, with inertia | — | `FANTY_BASE_SPRID` |
| 6 | `ENABLE_HOMING_FANTY` 🔘 | Comes after you only if you get close | — | `FANTY_BASE_SPRID` |
| 6 | `ENABLE_TIMED_FANTY` 🔘 | Waits for a while, then comes after you | — | `FANTY_BASE_SPRID` |
| 7 | `ENABLE_PURSUERS` 🔘 | They appear and come after you. For genital view | Other than 0: they shoot | `TYPE_7_FIXED_SPRITE` (the type whose drawing they copy) |
| 8 | `ENABLE_SAW` 🔘 | Saw: comes out, travels, hides and goes back | 0: peeks up or left. 2: the other way | `SAW_BASE_SPRID` |
| 9 | `ENABLE_PEZONS` 🔘 | They jump out of a hole | Extra wait, in steps of 8 frames | `PEZONS_BASE_SPRID` |
| A | `ENABLE_CHAC_CHAC` 🔘 | Blades made of tiles | Wait, in steps of 16 frames | (tiles) |
| B | `ENABLE_MONOCOCOS` 🔘 | They peek out, shoot at you and hide | — | `MONOCOCO_BASE_SPRID` |
| C | `ENABLE_CATACROCKS` 🔘 | Rocks which fall and break | Wait, in steps of 32 frames | `CATACROCK_BASE_SPRID` |
| D | `ENABLE_BOIOIONG` 🔘 | They bounce all over the screen | Speed | `BOIOIONG_BASE_SPRID` |
| 14 (hex) | `ENABLE_COMPILED_ENEMS` 🔘 | They follow a script, like Espitene's bosses | Which script | `COMPILED_ENEMS_BASE_SPRID` |

Only **one** of the three fantys can be on. Gaems with more types need more rows in `spr_enems`: if the base points outside the table, you'll see garbage on screen.

### Their values

**Fantys.** `FANTY_A` (4) is their acceleration and `FANTY_MAXV` (48) their top speed.

| Directive | What it does |
|---|---|
| `FANTY_WITH_FACING` 🔘 (on) | They have a drawing for each side |
| `FANTY_COLLIDES` 🔘 (on) | They bump into the scenery |
| `FANTY_PRECALC` 🔘 (on) | Fast version. `FANTY_MAXV` + `FANTY_A` can't go over 127 |
| `FANTY_KILLED_BY_TILE` 🔘 | Spikes kill them |
| `FANTY_LIFE_GAUGE` (5) 🔘 | Hits they take, if different from the rest |
| `FANTY_FAST_ANIM` 🔘 | They change drawing every frame, to look see-through |
| `FANTY_DISTANCE` (80), `FANTY_V_RETREAT` (16) | Those who only chase up close: from how far, and how fast they go back |
| `FANTY_BASE_TIMER` (120) | Those who wait: for how long |

**Pursuers, saws, jumpers and rocks.**

| Directive | What it does |
|---|---|
| `DEATH_COUNT_EXPRESSION` | How long pursuers take to come back |
| `PURSUERS_MAY_FIRE` 🔘 | They can shoot |
| `SAW_V_DISPL` (4), `SAW_EMERGING_STEPS` (10) | Saw: speed, and how many pixels it peeks out |
| `PEZON_WAIT` (50), `PEZON_THRUST` (384) | Jumpers: wait and strength |
| `PEZON_G` (16), `PEZON_VY_FALLING_MAX` (256) | Gravity and falling speed |
| `CATACROCK_G` (16), `CATACROCK_MAX_V` (256), `CATACROCK_CROCK_FRAMES` (50) | Rocks: gravity, top speed and how long you see them broken |
| `BOIOIONG_G` (16), `BOIOIONG_VY_MAX` (256) | Bouncers: gravity and top speed |
| `BOIOIONG_ACTIVE_BY_DEFAULT` 🔘 | They start bouncing. Needs `BOIOIONG_INITIAL_TIMER` (200), which is how long it lasts. If not, they sleep until your code gives them frames in `EN_CT (n)` |
| `BOIOIONG_AUTO_RESPAWN` 🔘 | When they run down, they start again |

**Blades.**

| Directive | What it does |
|---|---|
| `CHAC_CHAC_BASE_TILE` (16) | First of their 7 tiles |
| `CHAC_CHAC_IDLE_2`, `_3`, `_4` (16, 1, 50) | How long each step lasts |
| `CHAC_CHAC_FROM_MAP` 🔘 | They are placed on the map, with tiles `CHAC_CHAC_DETECT_TILE` (39) and the next two, which are three different waits. They don't use up enemies. Not with scrolling |
| `MAX_CHAC_CHACS` (4), `MAX_CHAC_CHACKS_QUEUED` (16) | Maximum per screen, and the power of 2 which covers four times that |
| `CHAC_CHACS_CLEAR` 🔘 (on) | Clears the gap they come down through |
| `USE_CUSTOM_CHAC_CHAC` 🔘 | You provide the animation, in `my/chac_chacs_config.h` |

**Those who shoot or punch.**

| Directive | What it does |
|---|---|
| `MONOCOCO_TYPE_A` 🔘 | They appear flickering, with no extra drawings |
| `MONOCOCO_BASE_TIME_HIDDEN`, `_APPEARING`, `_ONBOARD` (150, 50, 50) | How long they are hidden, appearing and out |
| `MONOCOCO_FIRE_COCO_AT` | When they shoot |
| `SHOOT_FREQ`, `PUNCH_FREQ` | The condition, in C, to shoot or to punch |
| `SHOOTIES_SHOOT_OFFS_X`, `_Y`; `PUNCHIES_PUNCH_OFFS_X`, `_Y` | Where the bullet or the fist comes from |
| `STEADY_SHOOTER_KILLABLE` 🔘 | Turrets can be broken |
| `STEADY_SHOOTER_COUNT` 🔘 | And they count as enemies too |
| `STEADY_SHOOTERS_HARMLESS` 🔘 (on) | Touching them doesn't hurt |
| `COMPILED_ENEMS_SHOOT` 🔘 | The scripted ones can shoot. The script is in `assets/compiled_enems.h` |

**Enemy bullets**, which are called cocos. `ENABLE_COCOS` 🔘 turns itself on when there's a creature which uses them. If only you use them, turn it on by hand, with `COCOS_ENABLE_AIMED` (aimed) or `COCOS_ENABLE_LINEAR` (in a straight line), which aren't in the template.

| Directive | What it does |
|---|---|
| `COCOS_MAX` (4) | How many at once |
| `COCO_V` (128) | Speed |
| `COCO_COLLIDES` 🔘 (on) | Walls stop them |
| `COCO_PATTERN` (12) | Their sprite |
| `COCO_FAIR_D` (32) | They don't shoot at you if you are closer than that |
| `COCOS_ROUGH_AIM` 🔘 | Rough aim, faster. Not with scrolling |

## Carrying items

| Directive | What it does |
|---|---|
| `ENABLE_ONLY_ONE_OBJECT` 🔘 | You can only carry one item at a time, in `pinv` |
| `ONLY_ONE_OBJECT_FLAG` | Or in that `flag` |
| `ENABLE_EASY_OBJECTS` 🔘 | Different items, which you take, drop and **use in their place**, with button 1 |
| `HS_OBJ_EMPTY` (1) | Empty hotspot, where you can drop things |
| `HS_OBJ_MIN`, `HS_OBJ_MAX` (6, 13) | The hotspot types which are items |
| `HS_USE_OFFS` (8) | Item N is used in hotspot N + 8 |
| `HS_TYPE_A` 🔘 | Places of use look like the empty hotspot, instead of having their own drawing |
| `HS_FIX_ON_USE` 🔘 (on) | When used, the hotspot becomes N + 16, and it's done |

They all need their drawing in `spr_hs`.

## Fists and bullets

| Directive | What it does |
|---|---|
| `PLAYER_PUNCHES` 🔘 | Punch with button 1, on the ground |
| `PLAYER_KICKS` 🔘 | Kick with button 1, in the air |
| `PLAYER_PUNCH_OFFS_X`, `_Y`; `PLAYER_KICK_OFFS_X`, `_Y` | Where they hit |
| `PLAYER_FROZEN_FRAMES` (16) | Freezes when it hits. Very satisfying |
| `PLAYER_CAN_FIRE` 🔘 | Shoots with button 1 |
| `PLAYER_CAN_FIRE_8_WAY` 🔘 | Diagonally too |
| `MAX_BULLETS` (4) | Bullets at once |
| `PLAYER_BULLET_SPEED` (4) | Pixels per frame |
| `PLAYER_BULLET_X_OFFSET`, `PLAYER_BULLET_Y_OFFSET` (−4, 6) | Where they come from |
| `PLAYER_BULLETS_MIN_KILLABLE` (3) 🔘 | They only kill enemies of that type or higher |
| `BULLETS_DONT_KILL` 🔘 | They don't kill, but they annoy |
| `PLAYER_FIRE_RELOAD` (16) 🔘 | Wait between shots |
| `PLAYER_CHARGE_AND_FIRE` 🔘 | Hold and release. Needs `PLAYER_CAN_FIRE` |
| `PLAYER_CHARGE_MIN`, `PLAYER_CHARGE_MAX` (8, 48) | Minimum and maximum charge. Kept in `pfiregauge` |
| `PLAYER_BULLET_LIFE` 🔘 | Frames a bullet lives. It can be `pfiregauge` |
| `PLAYER_BULLET_FLICKERS` (8) 🔘 | Flickers before disappearing |
| `MAX_AMMO` (99) 🔘 | Limited bullets. Needs `PLAYER_CAN_FIRE` and `HOTSPOT_TYPE_AMMO` |
| `AMMO_REFILL` (50), `INITIAL_AMMO` (0) 🔘 | What a refill gives, and how many you start with (if off, the maximum) |
| `BULLET_PATTERN` (0) | The bullet's sprite |

## Scripting and interactives

**MK1** scripting works, but the template doesn't come with a script compiler set up. Unless you are porting a gaem which already uses it, [hooks](./hooks.md) are a better way.

| Directive | What it does |
|---|---|
| `ACTIVATE_SCRIPTING` 🔘 | Needs `assets/mscnes.h`, which the compiler makes |
| `CLEAR_FLAGS` 🔘 | Sets the `flags` to zero in each level |
| `ENABLE_EXTERN_CODE` 🔘 | `EXTERN n` calls `my/extern.h` |
| `ENABLE_FIRE_ZONE` 🔘 | Zones which trigger the script when you step on them |
| `ENABLE_INTERACTIVES` 🔘 | Characters and containers you talk to or swap things with, with button 1. Needs `assets/interactives.h`. Cheril is a good example |
| `INTERACTIVES_MAX` (4) | Maximum per screen |
| `INTERACTIVES_ONLY_SPRITES` 🔘 (on) | Only characters, no containers |
| `FLAG_INVENTORY` (0) | The `flag` which holds what you carry |

## View and movement

| Directive | What it does |
|---|---|
| `PLAYER_TOP_DOWN` 🔘 | Genital view. It changes the whole main character: needs its cells and its `player_frame_selector.h`. Chapter 13 |
| `TOP_OVER_SIDE` 🔘 | In that view, when moving diagonally it looks up or down |
| `PLAYER_HAS_JUMP` 🔘 (on) | Jumps |
| `PLAYER_HAS_JETPAC` 🔘 | Flies with a jetpac |
| `PLAYER_AUTO_JUMP` 🔘 | Jumps by itself |
| `PLAYER_SWIMS` 🔘 | Swims |
| `PLAYER_JUMP_TYPE_MK2` 🔘 | **MK2** jump. Goes with `PLAYER_HAS_JUMP` |
| `PLAYER_STEPS_ON_ENEMS` 🔘 | Stepping on enemies kills them |
| `PLAYER_STEPS_STRICT` 🔘 | Only if you fall with gusto, faster than `PLAYER_VY_FALLING_MIN` |
| `PLAYER_STEPS_MIN_KILLABLE` 🔘 | Only those of that type or higher. `0xff`, none |
| `PLAYER_SAFE_LANDING` 🔘 | When you step on one that's going up, it turns around and doesn't hit you as you fall |
| `PLAYER_SPINS` 🔘 | Curls into a ball when jumping, or with down while running, and kills on touch. Needs the `CELL_SPIN_CYCLE` cells |

If you turn on several movements, it starts with the first in this list: jump, jetpac, auto jump, swim. Switch with `vertical_engine_type`.

## HUD and texts

| Directive | What it does |
|---|---|
| `LIFE_X`, `OBJECTS_X`, `KEYS_X` | If on, that value is shown. The number doesn't matter, and the `_Y` ones aren't used |
| `KILLED_X`, `KILLED_Y` 🔘 | Enemies taken out. They have to be able to die |
| `AMMO_X`, `AMMO_Y` 🔘 | Bullets. Needs `MAX_AMMO`, and you have to define `HUD_TILE_AMMO` |
| `OBJECTS_REMAINING` 🔘 | Items left to collect, instead of the ones you have |
| `HS_INV_X`, `HS_INV_Y` 🔘 | Where the carried item is shown. Needs both, and `ENABLE_EASY_OBJECTS` or `ENABLE_ONLY_ONE_OBJECT` |
| `HUD_X`, `HUD_Y` (8, 8) | The HUD's position, in pixels |
| `HUD_SHOW_FRAMES` (250) | How long it stays. 255 at most |
| `HUD_TILE_LIFE`, `HUD_TILE_KEYS`, `HUD_TILE_KILLED`, `HUD_TILE_OBJECTS`, `HUD_TILE_EQUAL`, `HUD_TILE_DIGITS` | Which sprite is what. They come from `hud_spr.png` |
| `LINE_OF_TEXT`, `LINE_OF_TEXT_X` 🔘 | Row and column for scripting texts. Not with scrolling |
| `ENABLE_TEXT_BOX` 🔘 | Text boxes. [Chapter 7](./tutorial-ch07.md#let-them-talk) |
| `TEXTBOX_Y` (6) | Which character row the box starts in |
| `TEXT_BOX_FRAME_TILE_OFFSET` (0x20) | First of the 9 frame tiles |
| `TEXT_BOX_WITH_PORTRAITS` 🔘 (on) | With a portrait: `rdd` is a cell in `spr_hs` |
| `TEXT_BOX_DIALOGUES` 🔘 (on) | Adds `textbox_dialogue_do (from, to)`. The texts, in `assets/dialogues.h` |

## Movement values

### Vertically

| Directive | What it is |
|---|---|
| `PLAYER_G` (16) | Gravity |
| `PLAYER_VY_FALLING_MAX` (256) | Top falling speed |
| `PLAYER_VY_FALLING_MIN` (64) | Used by `PLAYER_STEPS_STRICT` |
| `PLAYER_VY_JUMP_INITIAL` (64) | Speed when the jump starts |
| `PLAYER_AY_JUMP` (16) | Thrust while you press, which wears off in 16 frames |
| `PLAYER_VY_JUMP_MAX` (256) | Top speed when going up |
| `PLAYER_VY_JUMP_INITIAL_TRAMPOLINE` (128) | The same on a trampoline |
| `PLAYER_AY_UNTHRUST` (8) | Auto jump: how much pressing down slows you |
| `PLAYER_AY_JETPAC` (32), `PLAYER_VY_JETPAC_MAX` (256) | Jetpac: thrust and top speed. Thrust has to beat gravity |
| `PLAYER_AY_SWIM` (8), `PLAYER_VY_SWIM_MAX` (64) | Swimming |
| `PLAYER_AY_FLOAT` (16), `PLAYER_VY_FLOAT_MAX` (256) | In a propeller's stream |
| `PLAYER_VY_LADDERS` (96) | On ladders |
| `PLAYER_VY_SINKING` (2) | In quicksand |

With `PLAYER_JUMP_TYPE_MK2`:

| Directive | What it is |
|---|---|
| `PLAYER_VY_MK2_JUMP_INITIAL` (208) | Speed at the start |
| `PLAYER_G_MK2_JUMPING` (4) | Gravity while you press |
| `PLAYER_VY_MK2_JUMP_A_STEPS` (16) | For how many frames |
| `PLAYER_VY_MK2_JUMP_RELEASE` (96) | What it slows down to if you let go |
| `PLAYER_VY_MK2_JUMP_INITIAL_TRAMPOLINE` (296), `PLAYER_VY_MK2_TRAMPOLINE_A_STEPS` (32) | On trampolines |

### Horizontally

In genital view they are good for all four directions.

| Directive | What it is |
|---|---|
| `PLAYER_VX_MAX` (128) | Top speed |
| `PLAYER_AX` (8), `PLAYER_RX` (8) | Acceleration and braking. Best if they divide the top speed |
| `PLAYER_AX_ICE` (4), `PLAYER_RX_ICE` (2) | The same on ice |
| `PLAYER_VX_CONVEYORS` (64) | Conveyor belts' speed |
| `PLAYER_VX_MIN` | From here on the walking animation is shown |
| `PLAYER_V_REBOUND` (224) | The speed spikes and hits throw you away at |

## Cells

`CELL_FACING_RIGHT` and `CELL_FACING_LEFT` (0 and 6) say where each side starts in `spr_player`. The engine uses them. In genital view there are also `CELL_FACING_UP` and `CELL_FACING_DOWN`.

The rest are handy names for your `player_frame_selector.h`, and the engine **doesn't look at them**. The template uses `CELL_IDLE`, `CELL_WALK_CYCLE` and `CELL_AIRBORNE`. The others are there for when you add drawings: `CELL_WALK_INIT`, `CELL_PUSHING`, `CELL_USE`, `CELL_SPIN_CYCLE`, `CELL_ASCENDING`, `CELL_DESCENDING`, `CELL_SWIM_CYCLE`, `CELL_PUNCHING`, `CELL_KICKING`, `CELL_HIT`, `CELL_CLIMB_CYCLE` and `CELL_CLIMB_HALF`.

## Music and sound effects

`MUSIC_INGAME` and `MUSIC_TITLE` are the names in `res.lst`. [Chapter 8](./tutorial-ch08.md).

Each effect's number is its position in `res.lst`.

| Directive | Plays… |
|---|---|
| `SFX_START` (0), `SFX_FANFARE` (19) | Never. Yours to use |
| `SFX_TILE` (1) | When opening a lock, pushing a box or dropping an item |
| `SFX_OBJECT` (2) | When taking something |
| `SFX_USE` (3) | With a refill, or when using an item |
| `SFX_TRAMPOLINE` (3) | On a trampoline |
| `SFX_PHIT` (4) | When you get hit |
| `SFX_DUMMY1` (5) | When a bullet disappears |
| `SFX_ENHIT` (6) | When you hit an enemy |
| `SFX_DUMMY2` (7) | When curling into a ball while running |
| `SFX_JUMP` (8) | When jumping |
| `SFX_BULLET` (9), `SFX_COCO` (10) | When you shoot, or they do |
| `SFX_SPRING` (11) | When spikes come out, or a resonator ends |
| `SFX_COUNT` (12) | With countdowns |
| `SFX_BREAKH` (13), `SFX_BREAKB` (17) | When a block breaks |
| `SFX_HITTER` (14) | When punching or kicking |
| `SFX_STEPON` (15) | When stepping on an enemy, and when a blade falls |
| `SFX_FLOAT` (16) | When entering an air stream, and with jumpers |
| `SFX_RING` (18) | When picking up a tile |

## Going faster

Parts of the engine rewritten in assembly. They do the same as the C ones, but they don't know all the tricks. If your configuration uses one they don't know, **it doesn't compile and tells you so**. Then turn it off.

| Directive | What it speeds up |
|---|---|
| `ENEMS_MOVE_ASM` 🔘 | Enemies. They have to be able to die |
| `COCOS_DO_ASM` 🔘 (on) | Enemy bullets |
| `PLAYER_MOVE_ASM` 🔘 | Not in the template. The main character. Only with the MK2 jump, and without ladders, ice, quicksand or propellers |
| `BULLETS_MOVE_ASM` 🔘 | Not in the template. Your bullets. Without `PLAYER_BULLET_LIFE` or `PLAYER_BULLET_FLICKERS` |

The template runs at 50 frames per second without ruffling its hair. This is for when you fill it up.

## NES souvenirs

They are in the file, but on the Master System they **do nothing**: `GAME_AREA_TOP`, `GAME_AREA_MIDDLE`, `GAME_AREA_BOTTOM`, `GAME_AREA_CUSTOM`, `DOUBLE_BOUNCE`, `TIMER_X`, `TIMER_Y`, and the loose palettes `SHINES_PALETTE`, `RESONATOR_PALETTE`, `COCO_PALETTE` and `BULLET_PALETTE`, because here all sprites share one.

[Index](./README.md) · [The hooks](./hooks.md)
