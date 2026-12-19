# Chapter 14: Banks and memory

## It won't fit

This chapter starts on the day you build and get this:

```
agnes_lib: ERROR: the fixed banks are full: 33647 bytes, and only 32752 fit (895 too many). Move code or data to a bank
```

The cartridge is 128 KB, you've used 50, and it tells you it **doesn't fit**. How can that be?

It can. A Master System cartridge isn't a drawer, it's **a wardrobe with several drawers**, and you've filled one of them. Let's see which ones there are, how to check what's left in each, and how to move things from one to another. Along the way, our castle will treat itself to two luxuries: a level with **its own tileset** and a full screen **title picture**.

![The title picture and the two levels](./img/14_lujos.png)

## The wardrobe

![The four places](./img/14_armario.png)

There are four places, and none of them can do another's job:

| Place | How big | What lives there |
|---|---|---|
| **Fixed banks** (0 and 1) | 32 KB | The engine, your code, and the tables in the `.h` files. Always in sight |
| **Data banks** (2 onwards) | 16 KB each | Graphics, maps, enemies, music, sound effects. **Only one can be seen at a time** |
| **RAM** | 8 KB | Variables |
| **VRAM** | 16 KB | The tiles which can be drawn right now |

The console's processor can only see 64 KB, and that's why there's a trick to it. The fixed 32 KB are always there. The other banks take turns behind a 16 KB **window**: ask for 5 and you see 5 through the window. Ask for 3 and 5 is gone.

When you build, `agnes_lib` tells you how you are doing:

```
agnes_lib: fixed banks 0-1: 13647 / 32752 bytes used, 19105 free
agnes_lib: RAM: 1483 / 8176 bytes used, 6693 free (for the stack too)
```

That's the template. To give you an idea, this is how the gaems in the repository are doing:

| Gaem | Fixed, free | RAM, free | Cartridge |
|---|---|---|---|
| The template | 19,105 | 6,693 | 128 KB |
| **Sgt. Helmet** | 9,036 | 6,016 | 128 KB |
| **Cheril the Writer** | 11,489 | 4,912 | 128 KB |
| **Espitene** | 2,683 | 3,845 | 256 KB |

Always leave at least **half a KB** of RAM **free**. The stack lives there too, which is where the processor writes down where it was. If the stack and your variables meet, the gaem does paranormal things.

Data banks have their own report in `dev/assets/res_report.txt`, bank by bank, with every item and what it takes. Open it. It's like looking into the fridge.

## Move number 1: the code

The engine has a fair amount of code which is only used **when a level starts or when a screen is entered**. It doesn't have to be in sight all the time. One directive sends it to bank 2:

```c
#define CODE_BANK				2
```

Put it in `config.h`, at the end of section **I**. And in `dev/res.lst`, under `@rom 128`, set aside some room for it:

```
@codebank 2 4096
```

That means "the first 4,096 bytes in bank 2 aren't yours, code goes there". The rest of the bank is still used for data. Build:

```
agnes_lib: fixed banks 0-1: 12172 / 32752 bytes used, 20580 free
agnes_lib: bank 2: 1567 bytes of code (4096 reserved)
```

A KB and a half, gone. It's not much in the template, because nearly everything in the engine is off. In Cheril it's over 4 KB.

If you didn't set aside enough, `agnes_lib` tells you and doesn't make the cartridge. And if you set aside too much, you are wasting room. Adjust it at the end.

### Your code too

You can send your own functions there. The screens in `dev/my/pres.h` are the perfect candidates: they are big and only show when nobody is playing. It's marked like this, with a line before, `BANKED` on the function, and another line after:

```c
#include "engine/bank_code.h"

void pres (unsigned char what) BANKED {
	// …what was already there
}

#include "engine/bank_fixed.h"
```

Calling it doesn't change: `pres (PRES_TITLE)`, as always.

There are three rules. They are few, but breaking them doesn't give you an error, it gives you a crash:

1. **You can't see a data bank from a code bank**, because they share the window. Use the functions which go and come back by themselves: `lib_vram`, `lib_copy`, `lib_unrle_vram` and `bank_copy`. Never `bankswitch` or `lib_map`.
2. **Nothing that runs every frame.** Each call costs a little. For a title screen it doesn't matter, for moving twenty bullets it does.
3. **Don't mark functions which the engine declares** in `agnes/engine/prototypes.h`, like `do_extern_action`. The engine would call them as if they were normal and jump into the void.

## Move number 2: the texts

Texts take much more than it seems. One letter, one byte. Cheril is a chatterbox, and has nearly 3 KB of talk.

`cstr2bin` takes an `.h` full of texts and splits it in two: the texts, into a `.bin` for the banks, and a new `.h` which says where each one is. In Cheril it's this line in `build.bat`:

```
%T%\cstr2bin.exe ..\texts\custom_texts.h data\texts.bin assets\custom_texts.h LIB_TEXTS_ADDR
```

with this one in `res.lst`:

```
texts       data/texts.bin
```

and this one in `config.h`, which tells the text boxes from chapter 7 about it:

```c
#define TEXTS_BANK				LIB_TEXTS_BANK
```

If it's you who wants to print one, first you have to bring it to RAM:

```c
bank_copy (TEXTS_BANK, my_text, my_buffer, 32);
pr_str (my_buffer);
```

For a gaem with four sentences, it's not worth it. For an adventure, it is.

## A tileset for each level

In chapter 11 both levels shared the 48 tiles. Now Lala goes on a trip to **Cheril's ruins**, which have their own.

448 tiles of 8×8 fit in VRAM and that's that. You can't have everything in there at once, so each level **loads its own when it starts**. That's `LEVEL_GFX_SETS`.

Start with a new copy of the template in `games/ruinas`. The files are in [`docs/es/ejemplos/cap14`](../es/ejemplos/cap14):

| File | Copy it to | What it is |
|---|---|---|
| `ts1.png` and `ts1.spt` | `gfx/` | The tileset for the ruins and its script |
| `ruinas.apor` | `map/level1.apor` | The second map, 3×1 screens |
| `portada.png` and `portada.spt` | `gfx/` | The title picture (*portada* is *cover*), for later |

### Another `smsgfx` script

A script makes a pack of tiles with its palette. Two tilesets, two scripts. This is the new one:

```
PREFIX ts1
TRANSPARENT 255, 0, 255
BACKDROP 0, 0, 0

BGPAL 0,0,0  0,67,88  0,88,248  107,136,255

OPEN font.png
CHARSET font1, 0, 0, 32, 2

OPEN ts1.png
METATILES ts1, 0, 0, 16, 3

OUTPUT ../dev/assets/ts1_tiles.bin, ../dev/assets/nada.bin, ../dev/assets/gfx_ts1.h
```

Two things you haven't seen:

* `PREFIX ts1` has the palette called `ts1_pal_bg` instead of `sms_pal_bg`, so they don't fight.
* `BGPAL` says which colours go first and in which order. They are the **font's**. That way the font always uses slots 0 to 3, and texts look right no matter which palette is on.

For the trick to work, the other palette has to do the same. Put that very line in `gfx/gfx.spt`, under `BACKDROP`:

```
BGPAL 0,0,0  0,67,88  0,88,248  107,136,255
```

The font is repeated in both packs. That's 2 KB down the drain, but it's easy in return. Cheril has it separate and saves them: see `font.spt` and `BGSKIP` in [`games/02_cheril_the_writer/gfx`](../../games/02_cheril_the_writer/gfx).

### Customs

The same four as in chapter 11, plus the tiles.

**`build.bat`.** Where `gfx.spt` is converted, add the other two scripts:

```
..\dev\%T%\smsgfx.exe gfx.spt || exit /b 1
..\dev\%T%\smsgfx.exe ts1.spt || exit /b 1
..\dev\%T%\smsgfx.exe portada.spt || exit /b 1
```

In `build.sh` it's:

```
( cd ../gfx && "$T/smsgfx" gfx.spt && "$T/smsgfx" ts1.spt && "$T/smsgfx" portada.spt )
```

The second map and its enemies, just as in ["Two in one"](./tutorial-ch11.md#two-in-one).

**`res.lst`.** Enemies, tiles and title picture:

```
enems_1     data/enems1.bin     group=levels
ts1_tiles   assets/ts1_tiles.bin
portada_tiles  assets/portada_tiles.bin
portada_nt     assets/portada_nt.bin
```

**`game.c`**, each thing under its sister:

```c
#include "assets/gfx_ts1.h"
#include "assets/gfx_portada.h"
```

```c
#include "assets/behs1.h"
#include "assets/enems1.h"
```

**`config.h`.** The sizes of the second map, before `level0.h`:

```c
#include "assets/level1.h"
```

and this:

```c
#define MAX_LEVELS				2
```

```c
#define LEVEL_GFX_SETS
#define LEVEL_BG_VRAM			0x0000
#define LEVEL_SPR_VRAM			0x2000
```

The two numbers are **where in VRAM** each thing is loaded: the background, from tile 0, and the sprites, from 256. They are the same ones `game.c` uses when it starts. Each tile takes 32 bytes, which is `0x20` in hexadecimal. Tile 64 would be at `0x0800`.

**`levelset.h`.** The second column for everything, as you know, but now with two new lists:

```c
// Background tiles and sprites for each level (LEVEL_GFX_SETS)
const unsigned char l_bg_tiles [] = 			{ LIB_BG_TILES, LIB_TS1_TILES };
const unsigned char l_spr_set [] = 				{ LIB_SPR_TILES, LIB_SPR_TILES };
```

Sprites are the same in both. If your levels have different creatures, this is where you change it. And the others end up like this:

```c
const unsigned char * const l_names [] = 		{ "THE CASTLE", "THE RUINS" };

const unsigned char l_scr_ini [] = 			{ 24, 0 };
const unsigned char l_ini_x [] = 			{ 2, 3 };
const unsigned char l_ini_y [] = 			{ 4, 11 };

const unsigned char l_map_w [] = 				{ LEVEL0_MAP_W, LEVEL1_MAP_W };
const unsigned char l_map_h [] =				{ LEVEL0_MAP_H, LEVEL1_MAP_H };

const unsigned char l_player_max_objects [] =	{ 24, 3 };
const unsigned char l_player_max_enems [] = 	{ KILLABLE_ENEMS_0, KILLABLE_ENEMS_1 };

const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg, ts1_pal_bg };
const unsigned char * const l_pal_fg [] = 		{ sms_pal_spr, sms_pal_spr };

const unsigned char * const l_ts_tmaps [] = 	{ ts0_tmaps, ts1_tmaps };
const unsigned char * const l_ts_pals [] = 		{ 0, 0 };
const unsigned char * const l_behs [] = 		{ behs0, behs1 };
const unsigned char * const * const l_spr_enems [] = { spr_enems0, spr_enems0 };

const unsigned char l_map_chr_rom_bank [] = 	{ MAP_00_CHRROM, MAP_01_CHRROM };
const unsigned int * const l_map [] = 			{ map_00_scr_offsets, map_01_scr_offsets };

const unsigned char l_enems_chr_rombank [] = 	{ LIB_ENEMS_0_BANK, LIB_ENEMS_1_BANK };
const unsigned int l_enems [] = 				{ LIB_ENEMS_0_ADDR, LIB_ENEMS_1_ADDR };
const unsigned int l_hotspots [] = 				{ LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0, LIB_ENEMS_1_ADDR + HOTSPOTS_OFFSET_1 };

const unsigned char l_music [] = 				{ MUSIC_INGAME, MUSIC_INGAME };
```

Locks, with the detail from chapter 11, as there are none in the ruins either:

```c
	#if MAP_01_N_LOCKS == 0
		#define map_01_locks 0
	#endif
	const unsigned char * const l_locks [] = 	{ map_00_locks, map_01_locks };
	const unsigned char l_n_bolts [] = 			{ MAP_00_N_LOCKS / 2, MAP_01_N_LOCKS / 2 };
```

Build, cheat, and Lala shows up at Cheril's place. Not one tile in common.

### What about the tables?

Each tileset also has its metatile table (`ts1_tmaps`), which says which four tiles make each block. They are 384 bytes, and they are in the fixed banks. With two it doesn't matter. With ten it's nearly 4 KB.

They can be sent to a bank with `TMAPSOUT` in the `smsgfx` script and `LEVEL_TMAPS_RAM` at `384` in `config.h`. Then the right one is copied to RAM when the level starts. Cheril and Espitene do it that way.

## The title picture

In chapter 7 the cover could be a picture, but it had to share colours and tiles with the castle. This picture brings **its own**: 256×192 pixels, 16 colours all to itself, and the whole VRAM.

![The title picture](../es/img/14_portada.png)

The difference is that it has its own script, `portada.spt`. The command is the same, `SCREEN`, which takes the picture, cuts it in 8×8 tiles, removes the repeated ones, and writes down where each one goes:

```
OPEN portada.png
SCREEN portada, 0, 0, 32, 24, ../dev/assets/portada_nt.bin
```

Two files come out: the tiles and the screen's **layout**, which is 1,536 bytes. A screen has 768 squares and only **448** different tiles fit, so the picture needs plain or repeated areas: sky, black, large shadows. This one uses 303. If you go over, `smsgfx` will protest.

If your picture is simple, put `RLE` at the end of the `SCREEN` line to compress the layout, and load it with `lib_unrle_vram` instead of `lib_vram`. Cheril's end up under 500 bytes. With a very busy picture it can't be done, and `smsgfx` will tell you with this rather cryptic sentence: `no free byte value for the RLE tag`.

In `dev/my/pres.h`, the title case ends up like this:

```c
		case PRES_TITLE:
			lib_vram (LIB_PORTADA_TILES, 0x0000);		// the tiles
			lib_vram (LIB_PORTADA_NT, 0x3800);			// the screen's layout
			pal_bg (por_pal_bg);
			music_play (MUSIC_TITLE);
			break;
```

But, of course, we've just overwritten the font, the castle **and the sprites**, which are tiles too. We have to leave everything as it was. At the end of the function, after `ppu_off ();`:

```c
	if (what == PRES_TITLE) {
		lib_vram (LIB_BG_TILES, 0x0000);
		lib_vram (LIB_SPR_TILES, 0x2000);
	}
```

The `PULSA BOTON 1!` text is painted in the picture. If you wanted to write it with `pr_str`, the font's tiles would have to be in the pack. That's what Cheril does in `screens.spt`.

## The big cartridge

What if it's the data banks that fill up? Then `agnes_lib` complains earlier, when packing. Before buying a bigger wardrobe, look at `res_report.txt` and ask yourself what's big. It's nearly always the same:

* **Music.** 7 KB per song isn't unusual. Do you really need eight?
* **Full screens.** This title picture is 11 KB.
* **Tiles repeated** across tilesets, like our font.

And if it still isn't enough, you can make a **256 KB** cartridge. It's two places:

* `@rom 256` in `res.lst`
* `kb=256` in the last line of `build.bat`, where it says `kb=128`

Espitene is like that. The console can take more, but the laws of laziness recommend sticking to the minimum.

## Where to start pulling

When something doesn't fit, this is the order, from cheap to expensive:

| What's full | Try this |
|---|---|
| Fixed | 1. `CODE_BANK`. 2. `pres.h` and your slow functions, `BANKED`. 3. Texts, with `cstr2bin`. 4. The metatile tables, with `TMAPSOUT`. 5. Turn off whatever you don't use in `config.h` |
| Data | 1. `res_report.txt` and hunt for the big stuff. 2. `RLE` in the screens. 3. `@rom 256` |
| RAM | 1. `MAP_W` and `MAP_H` just right for your biggest map. 2. Fewer persistent things. 3. Lower `MAX_BULLETS` and `COCOS_MAX`. 4. Your own lists |
| VRAM | 1. Fewer different tiles. 2. Tiles and sprites per level. 3. Streaming the main character, which is in the next chapter |

## Down to business

### 1. Look into your fridge

Build your gaem and write down the three numbers: fixed, RAM and the fullest bank. Do it once a week. It's better to find out with 3 KB left than with minus 895.

### 2. Your title picture

Make your own. Draw it at 256×192, with 16 colours from the console's palette (components 0, 85, 170 and 255) and with plain areas. Remember that the leftmost 8 pixels can't be seen when there's scrolling.

### 3. The full move

In the ruins, turn on `CODE_BANK` and send `pres` to the bank. You have all you need to do it, and nothing inside `pres` breaks the rules. Why? Because `lib_vram` goes and comes back by itself.

### 4. Happy ending

Make another picture for `PRES_THE_END`. Reuse what you did for the title: another `SCREEN` in the same script and another line in `res.lst`. Both pictures share tiles and palette, so they count together towards the 448 limit.

## Summing up

* Four places: fixed, banks, RAM and VRAM. Having room in one doesn't help another.
* `agnes_lib` tells you how you are doing every time you build.
* `CODE_BANK` and `@codebank` send code to bank 2. `BANKED` sends yours.
* From a code bank, data is read with `lib_vram`, `lib_copy` and `bank_copy`.
* `LEVEL_GFX_SETS` gives each level its own tiles.
* `SCREEN` turns a whole picture into a screen.

There's one chapter left. In it there's a pink hedgehog with 256 KB, eighteen levels, and very little interest in respecting limits.

[← Chapter 13: Genital view](./tutorial-ch13.md) · [Index](./README.md) · [Chapter 15: Grown-up stuff →](./tutorial-ch15.md)
