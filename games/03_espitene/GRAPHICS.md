# Espitene (SMS): graphics limits

What the art can use, for repainting the tilesets and sprites. The figures are the build's (`dev/build.sh` prints them: `smsgfx: N bg tiles, M sprite tiles; palette 0: ...`). Where a limit is ours and not the hardware's, the table says how far it can go. Levels are numbered as in `HOWTO.md` (level = world × 3 + act; act 2 is the boss).

## VRAM

| Tiles | What |
|---|---|
| 0..255 | Sprite patterns: the common ones, then the level's sprite set |
| 256..319 | The font (64) |
| 320..447 | The level's tileset (128) |
| 448..511 | No tiles: the name table and the sprite table are there |

## Tilesets (`gfx/ts*.png`)

| What | Limit | Notes |
|---|---|---|
| **Metatiles** | **48** (16 × 3 in `ts*.png`, 16 × 16 pixels each) | Row 3 is free for new ones. They are copied to RAM per level (`LEVEL_TMAPS_RAM` in `dev/config.h`, 8 bytes each) and each has a behaviour (`dev/assets/behs.h`, 48 values per tileset). The engine can take up to 256: more needs those two sizes raised (there is RAM for it). |
| **Patterns** | **128** 8 × 8 tiles | Used now: ts0 39, ts1 44, ts2 44, ts3 47, ts4 51, ts4b 54, ts5 51, ts5b 39. The converter stops if a tileset needs more. |
| Repeated patterns | Free | smsgfx stores identical 8 × 8 tiles once, also mirrored ones (horizontally, vertically or both). Symmetric art is cheap. |
| Colours of a pattern | One palette per 8 × 8 tile | The background palette, or the sprite palette when every colour of the tile is in it (smsgfx chooses; it saves background entries). |
| Colours | Red, green and blue 0, 85, 170 or 255 each (64 colours) | Other values are rounded to the nearest. |
| In front of sprites | Any metatile: `PRIORITY tsN, n` in `gfx/tsN.spt` | Only pixels that are not colour 0 (black) hide sprites, and Espinete goes behind them as well. |
| Metatiles with a job | Keep their place, or change the code | 0: what a broken wall leaves (`BREAKABLE_ERASE`). 19: a wall while it breaks (`BREAKABLE_BREAKING`). 39: chac-chac detection, and the chac-chac frames from 16 (`CHAC_CHAC_*`). Level 13 (ts4b): 2 shows while the toggle switch is off, 4 while it is on (`my/map_renderer_customization.h`). Behaviours (`behs.h`) go by place too. |
| Broken Fridge water (ts1) | The bottom metatile row of the screen | A line interrupt scrolls the last 16 pixel lines sideways: whatever is drawn there moves. |

## Maps and decorations

The NES game decorated the rooms in code as it drew them (clouds, the water strip, joined pieces, sparkles, the Ola K Ase background...). Those decorations are in the maps now: what `map/*.MAP` and `*.fmp` hold is what the game draws, and they can be edited in Mappy like the rest. Only the toggle switch of level 13 stays in code (it changes while you play).

- Any of the 48 metatiles can go anywhere in a map.
- `map/fmp_update.py` (Python 3 + Pillow) puts the art of `gfx/tsN.png` into a map's `.fmp`, so Mappy shows the repainted tileset: `python fmp_update.py levelNN.fmp levelNN.MAP ../gfx/tsN.png`. It also copies the map of the `.MAP` into the `.fmp`. So export the `.MAP` from Mappy first if you edited the `.fmp`.
- Which tileset each map uses is in `HOWTO.md` (Levels).

## Sprites (`gfx/ss.png`, `ss_boss.png`, `hud_spr.png`)

| What | Limit | Notes |
|---|---|---|
| **Patterns** | **256** at once | The common ones (bits, items, HUD, Espinete's slot) are always there: 79 now. Each level adds one set (`SPRSET` in `gfx/sprites.spt`): up to **256 − common**, 177 now. Used now: set 1: 84, 2: 87, 3: 70, 4: 80, 5: 40, 6: 43. |
| Mirrored sprites | Cost double | The SMS can't flip sprites: a `FLIPPED` sprite keeps both directions in VRAM. |
| Espinete | 6 tiles in VRAM (16 × 24); frames: as many as you like | Only the frame on screen is copied to VRAM (`STREAM`). Bigger frames need a bigger slot (`SPR_STREAM_BUF` in `dev/config.h`). |
| On screen | 64 hardware sprites, 8 on a line | Past 8 on a line, the engine rotates which ones drop out each frame: flicker. Wide enemies at Espinete's height use the line up quickly. |
| Colours | 15 + transparent, one palette for every sprite | All sets, the HUD and Espinete share it. 9 used now, 6 free. |

## Palettes

- **Background:** 16 entries per tileset.
  - 0 and 1: the font's black and white (`BGPAL` in each `gfx/tsN.spt`). Black is also the colour that doesn't hide sprites in `PRIORITY` metatiles.
  - 2, 3, 4 in tilesets with palette effects (below).
  - The rest: the tileset's colours, as smsgfx finds them. If there are more than 16, it merges the least used into their nearest and says so in the build log.
- **Sprites:** see above. Entry 0 is transparent; the border shows the level's `l_backdrop` colour (`dev/assets/levelset.h`), which takes no entry.
- **Variants** (`gfx/remap_*.png`): the palettes the levels switch to (underwater, other acts, the rays). Row 0 is a colour of the picture, row 1 what it becomes. They work by colour: after repainting, row 0 must hold the new colours.

| Variant | Of | Used in |
|---|---|---|
| `remap_bg_ts2_2a` | ts2 | level 7 |
| `remap_bg_ts3_3a` | ts3 | levels 9–11, underwater (from room 10; level 11 always) |
| `remap_bg_ts4_4a` | ts4 | level 14 |
| `remap_bg_ts4_5c` | ts4 | level 17 |
| `remap_bg_ts5_5a` | ts5 | level 15, while the rays are on |
| `remap_spr_0a` | sprites | levels 9–11, underwater (from room 10; level 11 always) |
| `remap_spr_1` | sprites | levels 3, 4 |
| `remap_spr_2` | sprites | level 14 |

## Palette effects

The game changes some background entries while you play. It finds them **by entry, not by colour**: the colours are the artists' choice, written in `BGEFFECT` in the tileset's `.spt`. smsgfx puts them in entries 2, 3, 4, in that order.

| Tilesets | Entries | Effect |
|---|---|---|
| ts2 (levels 6–8), ts4 and ts4b (levels 12–14, 17) | 2, 3, 4 | They rotate every 8 frames (`my/effects.h`) |
| ts5 (level 15) | 2 | It turns `PAL_ELEC_WARN` (`my/extra_vars.h`, orange now) before the rays come. While they are on, the whole palette switches between ts5 and its 5a variant, and the level is one brightness step darker the rest of the time (any channel at 85 goes to 0). |

Rules for `BGEFFECT` colours:

- Paint with exactly those colours whatever should cycle or flash, and don't use them for anything else in that tileset: every pixel of that colour changes.
- They can repeat the font's black or white (ts4 cycles white): the tileset's pixels of that colour use the effect entry, the font keeps its own.
- The variants (`remap_*`) keep the entries, so a variant's effect colours come from the remap like the others.
- Their tiles always use the background palette.
- smsgfx warns if a `BGEFFECT` colour is not in the picture.

The entries are `PAL_CYC_0..2` and `PAL_ELEC` in `my/extra_vars.h`, if they ever have to move.
