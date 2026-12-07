# Espitene (SMS): how to change things and rebuild

## Build

```
dev\build.bat          (Windows)
dev/build.sh           (Linux)
```

You need z88dk (`zcc` on the PATH, `ZCCCFG` set) and the MK1_SMS tools (`tools\build_tools.bat`). The ROM is `dev/espitene.sms` (256 KB). It is the scrolling version: the scroll sections come from `sections.txt`.

Extra arguments go to the compiler:

| Argument | Effect |
|---|---|
| `-DTEST_LEVEL=n` | the game starts at level *n* (0..17) |
| `-DTEST_SCR_INI=n -DTEST_INI_X=x -DTEST_INI_Y=y` | every level starts in room *n* at tile (*x*, *y*) (`dev/assets/levelset.h`) |
| `-DTEST_C_ENEMS`, `-DTEST_C_PLAYER` | the C enemies / player movement instead of the Z80 ones (for A/B tests) |

## Levels

Level = world × 3 + act; act 2 is the boss (`dev/assets/levelset.h`).

| Level | World | Map | Tileset | Sprite set | Music |
|---|---|---|---|---|---|
| 0, 1, 2 | Benny Hill | `level00`, `01`, `02` | ts0 | 1, 1, 5 | trogloditas, bossed |
| 3, 4, 5 | Broken Fridge | `level10`, `11`, `12` | ts1 | 1, 1, 5 | ana, bossed |
| 6, 7, 8 | Bosque de Badajoz | `level20`, `21`, `22` | ts2 | 2, 2, 5 | de mentira, bossed |
| 9, 10, 11 | Wet Ruins | `level30`, `31`, `32` | ts3 | 3, 3, 5 | cheril, bossed |
| 12, 13, 14 | Crap Brain | `level40`, `41`, `42` | ts4, ts4b, ts4 | 4, 4, 5 | trogloditas, bossed |
| 15, 16, 17 | Ola K Ase | `level50`, `51`, `52` | ts5, ts5b, ts4 | 4, 4, 6 | de mentira, bossed |

## Scroll sections

`sections.txt`: one block per map, one character per room. The same letter is one section (a straight row of rooms scrolls horizontally, a straight column vertically); `.` is a flick-screen room. Above each block there is a preview of the map (`o` = a room with something in it, `-` = an empty room) and the notes that matter:

- Levels 6 and 8 are one screen wide: vertical sections only.
- Wet Ruins acts 1 and 2: from room 10 on the rooms are underwater (palettes, timer). Don't let a section cross from row 1 to row 2.
- Broken Fridge: the water strip at the bottom of the rooms moves with a line interrupt in horizontal sections and flick rooms, not in vertical sections.
- Ola K Ase acts 1 and 2: falling off the bottom row kills.

## Where things are

| Folder | What | Edit with |
|---|---|---|
| `gfx/ts*.png` | The tilesets, 16 × 3 metatiles (row 3 free), as each level shows them | Any paint program |
| `gfx/ss.png`, `gfx/ss_boss.png` | The sprite sheets (the NES ones; light blue is transparent; the occlusion cell is empty) | Any paint program |
| `gfx/hud_spr.png` | HUD icons and digits: life, ring, `=`, 0..9 | Any paint program |
| `gfx/font*.png` | The in-game font (white), and the fonts of the title, cutscenes and text screens | Any paint program |
| `gfx/remap_*.png` | Palette variants: row 0 = colour in the picture, row 1 = the variant's | Any paint program |
| `gfx/*.spt` | How the art becomes SMS tiles (smsgfx scripts) | A text editor |
| `gfx/nes/` | The NES art and `nes2sms.py`, which made the tileset pictures, remaps and fonts once | — |
| `map/` | The maps (Mappy), decorations included; `fmp_update.py` puts a repainted tileset into a `.fmp` | Mappy |
| `enems/` | Enemies and hotspots (`levelNN.ene`) | Ponedor |
| `texts/custom_texts.h` | Cutscene texts | A text editor |
| `ogt/` | `music.txt` (FamiTracker text export of `music.ftm`), `sounds.s` | FamiTracker |
| `dev/` | The game's code (`game.c`, `config.h`, `my/`), level table, sprite tables (`assets/metasprites.h`), behaviours (`assets/behs.h`), resources (`res.lst`) | A text editor |

## Graphics

### What the SMS can hold

All the limits, in detail: `GRAPHICS.md`.

- **Background:** one palette of 16 colours per level. Entries 0, 1 are the font's (black, white). The tilesets use 10..14.
- **Background tiles:** 192 in VRAM (tiles 256..447): the font 64, the tileset up to 128 (they use 39..54 now). 48 metatiles per tileset.
- **Sprites:** one palette of 15 colours and 256 tiles. The SMS can't flip sprites: sprites that face both ways (`FLIPPED`) take their tiles twice. Common sprites (bits, Espinete's slot, items, HUD): 79 tiles. Each level loads one set on top (`SPRSET` in `gfx/sprites.spt`): set 1 (worlds 0, 1), 2 (world 2), 3 (world 3), 4 (worlds 4, 5), 5 (the bosses of worlds 0..4), 6 (Somari): 40..87 tiles.

### Palette variants

The NES changed palettes per level, underwater and for effects. Here each is a colour remap of the art (`gfx/remap_*.png`), and smsgfx makes the palettes (`ts2_pal_bg_2a`...). If you redraw a tileset, keep the colours of the remaps, or redo the remaps.

The colours that cycle in worlds 2 and 4 and in the final boss, and the one that flashes in Ola K Ase, are background entries 2, 3, 4 (2 in ts5): `BGEFFECT` in the tileset's `.spt` says which colours of the picture go there (`GRAPHICS.md`, Palette effects).

The border (and the column on the left that the scroller hides) shows each level's NES backdrop colour (`l_backdrop` in `dev/assets/levelset.h`).

### Espinete (streamed)

Espinete has one 6-tile slot; the frame he shows is copied into it during the vblank (`STREAM` in `sprites.spt`). The spin balls are drawn as 16 × 24 cells with an empty row on top.

## HUD

A sprite HUD shows the value that changed last, for 5 seconds: life or rings (`engine/frame.h`, `my/extra_hud_update.h`).

## Pads

The HAL maps button 1 to `PAD_B` and button 2 to `PAD_A` (the NES layout), so Espinete jumps with button 2, as he jumped with A. Down + jump spins. Title: button 1 or Pause starts, button 2 continues (the NES Select).

## Music

`mus/dmf/`: the seven songs as DefleMask modules for the SMS (`tools/ftxt2dmf`, from `ogt/music.txt`), a starting point to remake them. A remake exported from DefleMask / Furnace as VGM goes in `mus/vgm/NN.vgm` (00 cheril ... 06 cuts) and the build uses it instead of the conversion.

## Tiles in front of sprites

`PRIORITY ts1, 18` in a tileset's `.spt` (after its `METATILES`) puts those metatiles in front of the sprites (ranges too: `PRIORITY ts3, 8-11`). Only their pixels that are not colour 0 cover the sprites, and the player goes behind them as well. Espitene doesn't need it: its pezons start under the screen (on the NES a black sprite hid them on the lines below the play area, which the SMS doesn't show).

## Not done yet

- Espinete's speed: to be toned down (`config.h`, section IV).
