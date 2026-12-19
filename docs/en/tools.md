# The tools

Everything in `tools/`, what it's for and how to talk to it. You'll never call most of them by hand: `build.bat` does. But when something complains, or you want to do something unusual, here it is.

| For | Tool | In | Out |
|---|---|---|---|
| **Maps and creatures** | [`aportador`](#aportador) | Your hands | `.apor` |
| | [`apor2sms`](#apor2sms) | `.apor` | `.map`, `.ene`, behaviours and sizes |
| | [`rawmapchrrom`](#rawmapchrrom) | `.map` | Maps for the cartridge |
| | [`eneexp3`](#eneexp3) | `.ene` | Enemies and hotspots for the cartridge |
| | [`sections`](#sections) | `sections.txt` | The scrolling sections |
| | [`pencompiler`](#pencompiler) | Boss scripts | `compiled_enems.h` |
| **Graphics** | [`smsgfx`](#smsgfx) | `.png` and a script | Tiles, palettes and drawings |
| **Music and sound effects** | [`vgm2psg`](#vgm2psg) | `.vgm` | `.psg` |
| | [`ftxt2vgm`](#ftxt2vgm) | FamiTracker | `.vgm` |
| | [`ftsfx2vgm`](#ftsfx2vgm) | FamiTone2 effects | `.vgm` |
| | [`wyz2vgm`](#wyz2vgm) | WYZTracker | `.vgm` |
| | [`ftxt2dmf`](#ftxt2dmf) | FamiTracker | DefleMask, to edit |
| **Texts** | [`cstr2bin`](#cstr2bin) | An `.h` with texts | Texts in a bank |
| **The cartridge** | [`agnes_lib`](#agnes_lib) | All of the above | The ROM |
| **For porting** | [`cpcmap2sms`](#cpcmap2sms) | 15×10 maps | 16×12 maps |

## Building them

You only have to do it once, and again if you change one or download a new version of the repository.

```
tools\build_tools.bat          (Windows)
tools/build_tools.sh           (Linux)
```

All of them need **FreeBASIC**, except `apor2sms`, which is C++ and wants a `g++`. On Windows, `smsgfx` also needs three `libpng` files. The details are at the top of the `build_tools` files themselves. **Aportador** comes already built for Windows.

We leave out the `.exe` in the examples. On Windows they are called `smsgfx.exe`, `vgm2psg.exe`…

## The whole journey

When you double click `build.bat`, this happens:

1. `smsgfx` converts the graphics.
2. `apor2sms` takes the map, the creatures and the behaviours out of the `.apor`.
3. `rawmapchrrom` and `eneexp3` get them ready for the cartridge. With `scroll`, `sections` reads `sections.txt`.
4. `ftxt2vgm`, `ftsfx2vgm` and `vgm2psg`, the music and the sound effects.
5. `agnes_lib pack` shares all that out in banks and makes an index.
6. `zcc`, the compiler, compiles the engine and your code.
7. `agnes_lib rom` puts it together, adds the Sega header, and you have an `.sms`.

Everything that comes out goes to `dev/data/` and `dev/assets/`. Don't edit it: it will be overwritten next time.

## Aportador

The editor for maps, enemies and behaviours. It opens with a double click and has its own chapters: [3](./tutorial-ch03.md) for the map and [5](./tutorial-ch05.md) for the rest. Its full manual, in Spanish like its menus, is in [`tools/aportador/README.md`](../../tools/aportador/README.md).

Prefer Mappy and Ponedor? Look [here](./legacy.md).

## apor2sms

Reads an `.apor` and gets whatever you ask for out of it:

```
apor2sms level.apor [options]
```

| Option | What it does |
|---|---|
| `--info` | Says what's in there: size, items, keys and refills |
| `--map F` | Writes the map |
| `--maplist F LOCK PREFIX` | Starts the list of maps for `rawmapchrrom`. `LOCK` is the tile number for locks, and `PREFIX`, the name |
| `--mapadd F LOCK PREFIX` | The same, but adds at the end. For the second level and onwards |
| `--ene F` | Writes the enemies and the hotspots |
| `--behs F NAME` | Writes the behaviours, in C |
| `--header F PREFIX` | Writes the sizes and the counts: `LEVEL0_MAP_W`, `LEVEL0_OBJECTS`… |

And the other way round, it makes an `.apor` from loose files:

```
apor2sms --new new.apor --map-in map.map --ene-in creatures.ene --behs-in behs.txt --tileset-in ts.png --size 6 5
```

With `--fixmappy` it subtracts 1 from every tile, which is what you have to do when Mappy has added a black one at the beginning.

**It complains about:** today's `ts.png` not being the one inside the `.apor`. It builds anyway, but use *Reimportar el tileset actual* (*reimport the current tileset*) in Aportador.

## rawmapchrrom

```
rawmapchrrom in=data/maps.txt bin=data/maps.bin out=assets/maps.h maxtile=47
```

| | |
|---|---|
| `in=` | The list of maps. One line per map: `file,width,height,lock,prefix=NAME`. `apor2sms` writes it |
| `bin=` | What the output files are called |
| `out=` | The `.h`, with where each screen starts and the list of locks |
| `maxtile=` | Warns you if you use a higher tile. With a 48 tile tileset, 47 |

Each screen is 192 bytes, and if two are the same only one is stored. It also writes `maps.bin.lst`, which is what `res.lst` includes.

The list can also have `fixmappy`, and several locks separated by dashes (`15-31`).

**It complains about:** a map it can't find. On Linux, `level00.map` and `level00.MAP` are different.

Its cousins `rle44mapMK1`, `rle44mapchrrom` and `rle53mapchrrom` make **compressed** maps, NES style. They take less, but only allow 16 or 32 tiles. There's room to spare on the Master System, and nobody uses them. The last one isn't even built with the rest.

## eneexp3

```
eneexp3 data/level0.ene assets/enems0.h 0 1 gencounter bin
```

In order: what goes in, what comes out, the level number, and what's added to Y, which is always 1. Then:

| | |
|---|---|
| `gencounter` | Counts the enemies which can be taken out, in `KILLABLE_ENEMS_0` |
| `bin` | The data, to a `.bin` for the cartridge, and only the numbers in the `.h` |
| `nohotspots` | No hotspots |

Each enemy takes 4 bytes, so a screen is 12, plus 2 for the hotspot.

## sections

```
sections in=sections.txt maps=data/maps.txt out=assets/sections.h
```

Reads the drawing in `sections.txt` and checks that each letter is a straight line. It's all in [chapter 12](./tutorial-ch12.md). The map is looked up by its name, without the folder: `map level0.map`.

## pencompiler

```
pencompiler scripts.spt assets/compiled_enems.h
```

Converts the bosses' choreographies. The commands are in [chapter 15](./tutorial-ch15.md#trick-2-a-boss). The first `BEGIN` is script 0, the second is 1, and that's the number you set as the attribute in Aportador. With `debug` at the end, it shows you what each line turns into.

**It complains about:** a command it doesn't know, a number outside 1 to 7, and a `RETURN` to a mark which isn't there or is more than 63 bytes away. Each command is one byte, and `EXTERN`, two.

## smsgfx

The one you'll use the most. You give it a script and it does everything the script says:

```
smsgfx gfx.spt
```

File names in the script are relative to the folder you are in, which is why `build.bat` goes into `gfx` first.

A script is a list of commands, one per line. Coordinates are in **pixels** and sizes in 8×8 **characters**, except in `METATILES`, where they are 16×16 blocks. `#` starts a comment.

### The basics

| Command | What it does |
|---|---|
| `OPEN file.png` | Opens a picture. The next commands cut from it |
| `TRANSPARENT r, g, b` | The transparent colour for sprites |
| `BACKDROP r, g, b` | The screen border's colour, if it isn't the transparent one |
| `CHARSET name, x, y, cols, rows` | A font. Characters are kept in order and repeated ones aren't removed |
| `METATILES name, x, y, cols, rows` | The tileset. Writes the `name_tmaps` table |
| `SPRITES name, x, y, width, height, cols, rows, dx, dy` | Drawings of width×height characters. You get `name_00`, `name_01`… `dx, dy` is the offset, from [chapter 4](./tutorial-ch04.md) |
| `SPRCHARSET name, x, y, cols, rows` | Loose 8×8 sprites, in a row: the HUD, the bullets. Defines `NAME_FIRST` |
| `SCREEN name, x, y, cols, rows, layout.bin` | A whole picture. With `RLE` at the end, it compresses the layout |
| `OUTPUT background.bin, sprites.bin, header.h` | Where everything goes. **Always last** |

### After `SPRITES`

| | |
|---|---|
| `FLIPPED` | Makes the mirrored version too. Names end in `_a` (as is) and `_b` (mirrored) |
| `STREAM` | Streamed: it only takes the room of one drawing. [Chapter 15](./tutorial-ch15.md#trick-3-streaming-the-main-character) |
| `BASE n` | Starts numbering at n. To carry on with a series which starts somewhere else |

### Colours

| Command | What it does |
|---|---|
| `SPRPAL r,g,b r,g,b …` | The sprite colours, from 1 on, in this order |
| `BGPAL r,g,b r,g,b …` | The background's, from 0. So that two tilesets have the font's in the same place |
| `BGEFFECT r,g,b …` | The ones you are going to change during the gaem. They go right after the ones in `BGPAL` |
| `PALVARIANT name, changes.png` | Another palette: row 0, the usual colours, and row 1, what they turn into. You get `sms_pal_bg_name` and `sms_pal_spr_name` |

If you don't write `SPRPAL` or `BGPAL`, it decides the order itself, and it may change if you change the drawings.

### For big gaems

| Command | What it does |
|---|---|
| `PREFIX name` | Palettes are called `name_pal_bg`, so you can have several scripts |
| `BGBASE n` | The background starts at tile n. With the sprites in the first 256 tiles, `BGBASE 256` |
| `BGSKIP n` | Doesn't write the first n tiles, as somebody else loads them. To share the font |
| `TMAPSOUT file.bin` | The metatile table, to a bank |
| `SPRSET name, file.bin` | From here on, sprites belong to a separate set. Defines `NAME_SPR_FIRST`. So that each level loads its own |
| `STREAMOUT file.bin` | Where the `STREAM` drawings go |
| `PRIORITY name, n, n-m, …` | Those metatiles are drawn **in front** of the sprites. To walk behind a column. The player is hidden too |
| `NAMES HEX` | Numbers in hexadecimal: `_0A`. NES habits |

Cheril's scripts, in `games/02_cheril_the_writer/gfx/`, use nearly all of it.

### What it does without being asked

* Rounds the colours to the console's 64.
* Stores repeated bits of background just once, even if they are flipped. With sprites, only if they are identical.
* If a bit of background fits in the sprite palette, it uses that one, and you save colours.
* If there are too many background colours, it merges the least used ones with the closest, and tells you.

### When it complains

| It says | It means |
|---|---|
| `background palette full` | There are more than 16 colours in the background. It tells you which one it swapped for which |
| `background tiles past 447` | Too many different bits |
| `only 192 fit from tile 256` | Too many sprites. Remove mirrored versions, use `STREAM`, or make sets with `SPRSET` |
| `no free byte value for the RLE tag` | The picture is too busy to be compressed. Remove `RLE` |
| `BGEFFECT colour … is not in the pictures` | That colour isn't in the drawings. Check that you typed it right |

## vgm2psg

```
vgm2psg song.vgm song.psg -q
vgm2psg jump.vgm jump.psg -sfx 23 -q
```

Any `.vgm` or `.vgz` for the Master System chip, be it from DefleMask, from Furnace or from the tools below.

| | |
|---|---|
| `-sfx 23` | It's a sound effect: keep only channel 2 and the noise, which are the ones for effects |
| `-rate 50` or `60` | How many frames per second it's written for. It usually knows by itself |
| `-q` | Quiet |
| `-raw`, `-nocomp`, `-compat` | For other players. With ours they **won't** do |

The first byte in the `.psg` says whether the song is for 50 or 60 frames, and that's how it plays at the same speed on every console.

## ftxt2vgm

```
ftxt2vgm music.txt data/mus.vgm -all
```

Takes what FamiTracker gives you with *File > Export text* and plays it for the Sega chip.

| | |
|---|---|
| `-all` | All the songs: `mus_00.vgm`, `mus_01.vgm`… |
| `-t N` | Only N |
| `-list` | Lists them and that's it |
| `-map ABCD` | Which channel each of the four goes to. By default, `0123`. With `-`, it's silent |
| `-sfx` | No loop |
| `-trivol N` | Triangle volume: 0 is the loudest, and 15, nothing |
| `-periodic` | The NES short noise, with Sega's periodic noise |

You can listen to the `.vgm` in any player, without building the gaem. What gets lost on the way is in [chapter 8](./tutorial-ch08.md).

## ftsfx2vgm

```
ftsfx2vgm sounds.s data/fx.vgm
```

The sound effects from a NES AGNES gaem, as they are, one per file. With `-n 3` it only does number 3, and with `-list` it lists them. Then, `vgm2psg … -sfx 23`.

## wyz2vgm

```
wyz2vgm player.bin song.mus song.vgm
wyz2vgm player.bin -sfx 4 fx.vgm
```

Songs and effects from **WYZTracker**, from Amstrad gaems. It doesn't translate them: it runs the real player in a make-believe Z80 and writes down what it plays. `player.bin` is put together with the gaem's instruments, and the example is in `games/01_sgt_helmet/mus/wyz_wrap.asm`.

## ftxt2dmf

```
ftxt2dmf music.txt song.dmf -t 0
```

This one is for your musician. It turns a FamiTracker song into a **DefleMask** module for the Master System, with its patterns and its instruments, so it can be fixed by hand and exported to `.vgm`. It opens in Furnace too.

## cstr2bin

```
cstr2bin texts.h data/texts.bin assets/texts.h LIB_TEXTS_ADDR
```

Takes the texts out of an `.h` and sends them to a bank. Texts have to be written like this:

```c
const unsigned char hello [] = "HELLO, LALA!";
```

With `-D SPANISH` at the end it picks a branch of the `#ifdef`. That's how you get two languages from the same file. How to use them afterwards is in [chapter 14](./tutorial-ch14.md#move-number-2-the-texts).

## agnes_lib

The librarian. It works twice.

### `pack`: sharing out

```
agnes_lib pack res.lst assets/res
```

Reads `res.lst` and puts each thing in a bank, big ones first. It leaves:

| | |
|---|---|
| `assets/res.h` | The `LIB_…` |
| `assets/res_index.asm` | The index used by the gaem |
| `assets/res_BANK_02.bin`… | The banks |
| `assets/res_report.txt` | What's in each bank and how much is left |

In `res.lst`, each line is a resource: name, file and, if you like, options.

| | |
|---|---|
| `name file.bin` | A resource. 16 KB at most |
| `… group=sfx` | Everything in the same group goes together, in the same bank |
| `… bank=5` | In that bank, and that's final |
| `… align=256` | Have it start at a multiple of 256 |
| `@rom 128` | Cartridge size: 128, 256 or 512 |
| `@codebank 2 4096` | The first 4,096 bytes of bank 2 are for code |
| `@firstbank 3` | Don't use the banks before 3 |
| `@include file.lst` | Adds another list. The one for maps is written by `rawmapchrrom` |

Sound effects go **first** and in order, because the engine calls them by number.

### `rom`: putting it together

```
agnes_lib rom lala.tmp assets/res lala.sms kb=128
```

Joins the code and the banks, makes the header, and tells you how you are doing:

```
agnes_lib: fixed banks 0-1: 13647 / 32752 bytes used, 19105 free
agnes_lib: RAM: 1483 / 8176 bytes used, 6693 free (for the stack too)
```

`kb=` has to match `@rom`. `region=` changes the header's country code, which by default is 4, *Export*.

### When it complains

| It says | It means |
|---|---|
| `the fixed banks are full` | The code doesn't fit. [Chapter 14](./tutorial-ch14.md) |
| `bytes of code, but @codebank reserves` | You didn't set aside enough of bank 2. Raise it |
| `bank 2 has code … and data` | You turned on `CODE_BANK` and didn't put `@codebank` in `res.lst` |
| That a file isn't there | Check that the name in `res.lst` is the one the previous tool writes |

## cpcmap2sms

```
cpcmap2sms in.map out.map 1 24 -ene in.ene out.ene
```

Turns the 15×10 screens in Spectrum and Amstrad gaems into the 16×12 ones used here. It repeats the top row, the bottom row and one column, picked where it's least noticeable. Creatures move along. That's how Sgt. Helmet was ported.

| | |
|---|---|
| `-pair a b` | Those two tiles are one drawing: don't put anything in the middle |
| `-prefer C` | The column it would rather repeat. By default, 12 |
| `-cols file.txt` | Or you say which, room by room |
| `-base0` | Writes the tiles counting from 0, the way Aportador wants them |

Afterwards you always have to go over the map by hand, because a machine doesn't know where a column looks ugly.

## Doing things separately

Want to listen to a song without building everything? See if the tileset fits? Open a console in `dev` and call just one:

```
..\..\..\tools\vgm2psg.exe data\mus_00.vgm data\test.psg
```

If you call them with nothing after, nearly all of them tell you how they are used.

[Index](./README.md) · [The API](./api.md) · [`config.h`](./config.md) · [The hooks](./hooks.md)
