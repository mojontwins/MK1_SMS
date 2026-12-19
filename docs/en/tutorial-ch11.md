# Chapter 11: Several levels

## And then what?

So far you get the 24 lollipops and `LO LOGRASTE!!!`. A real gaem pats you on the back and sends you somewhere worse.

In this chapter we'll put the **castle** and the **park** together: two levels, two maps, two songs and two different colours, in the same cartridge.

![The two levels](./img/11_niveles.png)

## What a level is

To the engine, a level is **a column** in `dev/assets/levelset.h`. You've been opening it since chapter 5 and you may have noticed that everything is between braces:

```c
const unsigned char l_scr_ini [] = 			{ 24 };
const unsigned char l_player_max_objects [] =	{ 24 };
const unsigned char l_music [] = 				{ MUSIC_INGAME };
```

They are lists, and they have a single element because there's a single level. With two levels, two elements. The first is level 0, which for people is level 1.

And that's it. That's a level: a map, some creatures, a palette, a song and a couple of numbers. The engine is the same, and so is `config.h`. Whatever you turn on there is on **in all of them**.

## Two in one

We start from the **park**, which is the one with everything on. In `games/parque`:

1. Rename `map/level0.apor`, which is the park, to `map/level1.apor`.
2. Copy the castle from `src/map/level0.apor` to `map/level0.apor`.

The three-row tileset works for both, because the first two rows are the usual ones. When building, `apor2sms` will warn you that `ts.png` has changed: the castle carries the two-row one inside. It builds anyway, but if you open it in Aportador, use `Archivo > Reimportar el tileset actual`.

Each new thing has to go through the same customs as the music in chapter 8: convert it, put it in the cartridge, and write it down. It's four files. Go slowly and don't skip any.

### 1. `build.bat`: convert it

There's a line which converts the `.apor`. Copy this one below it, which does the same with the second map:

```
%T%\apor2sms\apor2sms.exe ..\map\level1.apor --map data\level1.map --mapadd data\maps.txt 15 MAP_01 --ene data\level1.ene --behs assets\behs1.h behs1 --header assets\level1.h LEVEL1 || exit /b 1
```

Where the first one says `--maplist`, this one says **`--mapadd`**: the first starts the list of maps and the others queue up behind.

A bit further down the enemies are prepared. Copy that pair of lines too, changing the zeros to ones:

```
%T%\eneexp3.exe data\level1.ene assets\enems1.h 1 1 gencounter bin > nul || exit /b 1
move /y assets\enems1.h.bin data\enems1.bin > nul
```

And while you are there, have song 1 converted for the park: `(00 01 04)`.

On Linux it's the same in `build.sh`:

```
"$T/apor2sms/apor2sms" ../map/level1.apor --map data/level1.map --mapadd data/maps.txt 15 MAP_01 --ene data/level1.ene --behs assets/behs1.h behs1 --header assets/level1.h LEVEL1
```

```
"$T/eneexp3" data/level1.ene assets/enems1.h 1 1 gencounter bin > /dev/null
mv -f assets/enems1.h.bin data/enems1.bin
```

### 2. `res.lst`: put it in the cartridge

The maps go all together in `maps.bin` and they are done. That leaves the enemies and the music:

```
enems_1     data/enems1.bin     group=levels
mus_parque  data/mus_01.psg
```

### 3. `game.c` and `config.h`: introduce it

In `game.c`, where the `assets` files are included, add the ones for the second level, each below its sibling:

```c
#include "assets/behs1.h"
#include "assets/enems1.h"
```

In `config.h`, the sizes, at the very top, **before** the `level0.h` line:

```c
#include "assets/level1.h"
```

`MAP_W` and `MAP_H` stay with level 0's. They have to be the ones for the map **with the most screens**, because that's how much memory is set aside, and 30 is more than 4. If your second level is the big one, write `LEVEL1_MAP_W` and `LEVEL1_MAP_H`.

Also:

```c
#define MAX_LEVELS				2
```

```c
#define MUSIC_PARQUE			LIB_MUS_PARQUE
```

### 4. `levelset.h`: write it down

And now the second column. Go through the file top to bottom and give each list its second value:

```c
const unsigned char * const l_names [] = 		{ "NIVEL 1", "EL PARQUE" };

const unsigned char l_scr_ini [] = 			{ 24, 0 };
const unsigned char l_ini_x [] = 			{ 2, 1 };
const unsigned char l_ini_y [] = 			{ 4, 11 };

const unsigned char l_map_w [] = 				{ LEVEL0_MAP_W, LEVEL1_MAP_W };
const unsigned char l_map_h [] =				{ LEVEL0_MAP_H, LEVEL1_MAP_H };

const unsigned char l_player_max_objects [] =	{ 24, 4 };
const unsigned char l_player_max_enems [] = 	{ KILLABLE_ENEMS_0, KILLABLE_ENEMS_1 };

const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg, sms_pal_bg };
const unsigned char * const l_pal_fg [] = 		{ sms_pal_spr, sms_pal_spr };

const unsigned char * const l_ts_tmaps [] = 	{ ts0_tmaps, ts0_tmaps };
const unsigned char * const l_ts_pals [] = 		{ 0, 0 };
const unsigned char * const l_behs [] = 		{ behs0, behs1 };
const unsigned char * const * const l_spr_enems [] = { spr_enems0, spr_enems0 };

const unsigned char l_map_chr_rom_bank [] = 	{ MAP_00_CHRROM, MAP_01_CHRROM };
const unsigned int * const l_map [] = 			{ map_00_scr_offsets, map_01_scr_offsets };
```

There's a detail about locks. If a map has none, the converter doesn't make a list for it, and you have to say so. Change the two lines of `l_locks` and `l_n_bolts` to this:

```c
	#if MAP_01_N_LOCKS == 0
		#define map_01_locks 0
	#endif
	const unsigned char * const l_locks [] = 	{ map_00_locks, map_01_locks };
	const unsigned char l_n_bolts [] = 			{ MAP_00_N_LOCKS / 2, MAP_01_N_LOCKS / 2 };
```

And finally, enemies, hotspots and music:

```c
const unsigned char l_enems_chr_rombank [] = 	{ LIB_ENEMS_0_BANK, LIB_ENEMS_1_BANK };
const unsigned int l_enems [] = 				{ LIB_ENEMS_0_ADDR, LIB_ENEMS_1_ADDR };
const unsigned int l_hotspots [] = 				{ LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0, LIB_ENEMS_1_ADDR + HOTSPOTS_OFFSET_1 };

const unsigned char l_music [] = 				{ MUSIC_INGAME, MUSIC_PARQUE };
```

If you forget one, **the compiler won't complain**. The engine will read whatever is after the list, which can be anything, and the second level will come out black, or mute, or in another dimension. When a level looks weird, count the commas.

Build, use the cheat (up + button 1 + button 2), and there's the park.

## Changing its colour

Both levels use the same tiles, but nobody said they had to be the same **colour**. It's the oldest and most profitable trick there is: the drawings are the same, and by changing 16 bytes you have another place.

`sms_pal_bg` is written by `smsgfx` in `dev/assets/gfx_sms.h`:

```c
const unsigned char sms_pal_bg [16] = { 0x00, 0x39, 0x05, 0x3E, 0x28, 0x06, 0x13, 0x27, 0x14, 0x3C, 0x3B, 0x0E, 0x02, 0x08, 0x34, 0x00 };
```

Each number is a colour. You count how much red, green and blue it has, from 0 to 3, and add them up like this:

> red + green × 4 + blue × 16

`0x3C`, which is 60, is 0 red, 3 green and 3 blue: the cyan in the bricks. If instead we have 3 red, 1 green and 1 blue, that's 23, which is `0x17`: red.

Copy the list into `levelset.h`, right above the palettes, with another name, and change its cyans and its blues:

```c
// Like sms_pal_bg (assets/gfx_sms.h), with the cyans and blues turned red
const unsigned char pal_night [] = {
	0x00, 0x2B, 0x05, 0x3E, 0x12, 0x06, 0x13, 0x27, 0x14, 0x17, 0x3B, 0x0E, 0x02, 0x08, 0x01, 0x00
};
```

And use it:

```c
const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg, pal_night };
```

How do you know which is which? You can reason it out, or you can change one at a time, build, and see what turned ugly. We do the latter.

**Careful:** the order is decided by `smsgfx` as it comes across the colours in the drawings. If you change the tiles, it may change. Leave palettes for the end.

## What's carried over and what isn't

When going to the next level, the engine:

| Keeps | Sets to zero |
|---|---|
| Life | Items |
| | Keys |
| | Creatures taken out |
| | Everything you put in `extra_inits.h` |

If you want each level to start with full life, it's one line in `extra_inits.h`:

```c
plife = PLAYER_LIFE;
```

And if you want something **not** to be erased, like the score, don't put it there. Put it in `game.c`, next to `level = 0;`, which only runs when the gaem starts.

### Hooks per level

Hooks are the same in every level, but the `level` variable tells you which one you are in. The storm from chapter 9, only in the castle?

```c
if (level == 0) {
	// …the storm thing
}
```

Careful with the recipes that check `n_pant`. The castle's screen 24 isn't the park's screen 24, and you have to ask about both things.

### Picking up where you left off

If the gaem is long, having the `GAME OVER!` send you back to the beginning is very eighties, but there's no need. In `game.c`, where each play starts, there's this:

```c
		level = 0;
		plife = PLAYER_LIFE;
```

Remove the first line, and the new play will start **in the level you got to**. But then, when the gaem is finished, you have to go back to the beginning by hand. Look for `pres (PRES_THE_END);` and put this after it:

```c
				level = 0;
```

## How many fit?

The castle's 30 rooms take under 6 KB. The enemies, another half. A dozen castles fit in the template's 128 KB cartridge without ruffling its hair, and if not, you make it 256 by changing a number, like Espitene, which has **18 levels**.

What runs out first is the **tileset**: 48 tiles for everybody. For each level to have its own, they have to be loaded on entry; that's called `LEVEL_GFX_SETS` and it's in chapter 14.

## Down to business

### 1. Back to front

Change the order: start with the park. It's an easier level and it teaches the controls. You have to swap the columns in `levelset.h`, **and nothing else**. If you get it right first time, you've understood the chapter.

### 2. The same map, at night

Make a third level which uses **the same map** as the first, with another palette, another song and other creatures. We do it in Espitene: it's free, and the player, who thought they knew it already, gets a fright.

Aportador helps: `Mapa > Usar el mapa de otro proyecto…` (*use another project's map*) makes two `.apor` share the map, each with its own enemies.

### 3. An ending for each

In `my/pres.h`, in the level sign, put a different sentence under the name depending on `level`. You know how: `if (level == 1)`…

## Summing up

* A level is **a column** in `levelset.h`.
* `--maplist` for the first map, **`--mapadd`** for the others.
* `MAP_W` and `MAP_H`, the ones of the biggest map.
* If something looks weird, count the commas.
* Changing the palette is the cheapest level in the world.

There's only one thing left to look like an expensive gaem. Making the background move.

[← Chapter 10: More creatures and more stuff](./tutorial-ch10.md) · [Index](./README.md) · [Chapter 12: Scrolling →](./tutorial-ch12.md)
