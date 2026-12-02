# Cheril the Writer (SMS): how to change things and rebuild

## Build

```
dev\build.bat          (Windows)
dev/build.sh           (Linux)
```

You need z88dk (`zcc` on the PATH, `ZCCCFG` set) and the MK1_SMS tools (`tools\build_tools.bat`). The ROM is `dev/cheril_the_writer.sms` (128 KB).

Extra arguments go to the compiler:

| Argument | Effect |
|---|---|
| `-DSPANISH` | Spanish texts |
| `-DTEST_SCR_INI=n -DTEST_INI_X=x -DTEST_INI_Y=y` | every level starts in room *n* at tile (*x*, *y*), for testing (`dev/assets/levelset.h`) |

## Where things are

| Folder | What | Edit with |
|---|---|---|
| `gfx/nes/` | The NES art, as drawn for the NES | Any paint program |
| `gfx/ss.png` | The sprite sheet, as the NES one without the occlusion cell's 4 magenta corner marks. Black is transparent | Any paint program |
| `gfx/*.spt` | How the art becomes SMS tiles (smsgfx scripts) | A text editor |
| `gfx/ts1.png` | Tileset 1 with the quicksand recoloured (see Palettes) | Any paint program |
| `gfx/hud_spr.png` | HUD icons and digits (made from `hud.png` and `font.png`) | Any paint program |
| `gfx/remap_spr_*.png` | The sprite palettes of each level (see Palettes) | Any paint program |
| `map/` | The maps (`level0.map` ... `level4.MAP`), backgrounds of levels 3 and 4 | Mappy / Aportador |
| `enems/` | Enemies and hotspots (`levelN.ene`) | Ponedor |
| `texts/custom_texts.h` | Dialogues, cutscene texts, messages | A text editor |
| `ogt/` | `music.txt` (FamiTracker text export of `music.ftm`), `sounds.s` (FamiTone2 export of `sounds.ftm`) | FamiTracker |
| `script/enembehs.spt` | The compiled enemies' programs (`dev/assets/compiled_enems.h` is its output, copied from the NES build) | A text editor |
| `dev/` | The game's code (`game.c`, `config.h`, `my/`), level table (`assets/levelset.h`), sprite tables (`assets/metasprites.h`), behaviours (`assets/behs.h`) | A text editor |

The levels use the files in this order (`dev/assets/levelset.h`):

| Level | Map | Enemies | Tileset | Sprite set | Music |
|---|---|---|---|---|---|
| 1 | `level4.MAP` (6×2) | `level4.ene` | ts1 | e1 | ingame |
| 2 | `level1.MAP` (8×3) | `level1.ene` | ts1 | e1 | ingame |
| 3 | `level3.map` (4×6) | `level3.ene` | ts3 | e3 | graveyard |
| 4 | `level0.map` (6×4) | `level0.ene` | ts0 | e0 | tech |
| 5 | `level2.MAP` (6×4) | `level2.ene` | ts2 | e2 | pirate |

## Graphics

All the art is the NES art for now. To redraw it, paint over the PNG files and rebuild: the scripts take the colours from the pictures.

### What the SMS can hold

- **Background:** one palette of 16 colours per level, for the whole screen. smsgfx collects the colours of each tileset; if there are more than 16 it merges the least used and says so.
- **Background tiles:** 192 in VRAM (tiles 256..447).
  - The font takes 64 (256..319) and the propeller frames 4 (320..323).
  - Each tileset has 124 left for its 48 metatiles. smsgfx stores repeated tiles once, flipped ones too. The tilesets use 75 to 106 now.
- **Sprites:** one palette of 15 colours and 256 tiles. Black (0,0,0) is transparent, as on the NES sheet.
  - The SMS can't flip sprites, so sprites that face both ways (`FLIPPED` in `sprites.spt`) take their tiles twice.
  - The common sprites take 82 tiles: bits, Cheril's slot, items, platforms, fanties, HUD.
  - Each sprite set takes the rest, up to 174. Set e2 (level 5) uses 167.

### Sprite sets

`gfx/sprites.spt` lists the common sprites first, then one `SPRSET` per level group, with what those levels use: their enemies, characters and items. A level loads its set at its start.

- **Shared labels:** the characters (`sschar1`, `sschar2`) and the simple items (`sssit`) are used by the shared table `spr_hs`. They must get the same tiles in every set they are in, so they go first in each set, in the same order. smsgfx stops with an error if they don't match.
- **Per-set copies:** a sprite in two sets that isn't in `spr_hs` gets a name per set (`sssaw` / `sssaw3`), and that set's enemy table in `dev/assets/metasprites.h` uses it.

### Cheril (streamed)

Cheril's 22 frames would take 132 tiles, so she has one 6-tile slot, and the frame she shows is copied into it during vblank (`STREAM` in `sprites.spt`).

- **Any number of frames:** the frames go to a data bank, so redrawing her, or adding frames, costs no VRAM.
- **One frame at a time:** only one frame of a streamed sprite can be on screen. Text box portraits of Cheril work because the game's sprites hide while the box is open.

### Palettes

- **Sprite palette of each level:** the NES had one per level (`palss0..3`). `gfx/remap_spr_lv1/2/3.png` say which colour of the sprite art becomes which in that level: row 0 is the colour in `ss.png`, row 1 its replacement.
  - `remap_spr_grey.png` is the grey palette the resonators switch to.
  - Edit them with the colours you draw in.
- **Quicksand (levels 1–2):** it cycles three colours. On the SMS one palette covers the whole screen, so the quicksand (metatile 10) has its own colour (170,85,85) where it shared one with other tiles (`gfx/ts1.png`).
  - `dev/my/extra_inits.h` finds the entries by colour.
  - If you redraw the quicksand, keep three colours used only by it, and put them in `extra_inits.h`.

### Title and cutscenes

`gfx/screens.spt`: the title and the four cutscene pictures share one tile set, which can use all of VRAM while they show (305 tiles now, up to 448), and one 16-colour palette.

The NES pictures are 240 lines high, and rows 24..215 are used. Text printed over them is placed 3 rows higher than on the NES (`dev/my/pres.h`).

## Maps

The maps are the NES ones. Each room is stored unpacked (192 bytes, any tile 0..47), and identical rooms are stored once.

- **Decorations:** `dev/my/map_renderer_customization.h` changes tiles as each room is drawn, as on the NES. It adds the variants, the backgrounds of levels 3 and 4 (`map/level0_bg.MAP`, `level3_bg.MAP`), and the gates.
- **Tile behaviours:** `dev/assets/behs.h`, one array per tileset.

## Texts

`texts/custom_texts.h` is the NES file. The build (`tools/cstr2bin`) moves its strings to a data bank and writes `dev/assets/custom_texts.h` with the rest. Edit the first one.

The text box holds 20 characters a line and 6 lines; `%` breaks a line.

## Music and SFX

Both are converted at build time.

- **Music:** `ogt/music.txt` through `ftxt2vgm` and `vgm2psg`.
- **SFX:** `ogt/sounds.s` through `ftsfx2vgm` and `vgm2psg -sfx 23`. The effects play on the SN's tone 2 and noise.

To use a tune or effect made in DefleMask / Furnace for the SMS, export it as VGM and save it as:

| File | Replaces |
|---|---|
| `mus/vgm/00.vgm` ... `04.vgm` | ingame, graveyard, tech, pirate, cuts |
| `mus/vgm/fx_00.vgm` ... | effect 0 ... (numbers as in `dev/config.h`, `SFX_*`) |

The build uses them instead of the conversions. To export new text from FamiTracker: File > Export text (`music.txt`). For the effects, `sounds.s` comes from FamiTone2's `nsf2data`, as on the NES.
