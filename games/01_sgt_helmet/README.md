# Sgt. Helmet's Training Day (SMS)

Pilot game for MK1_SMS. Base: MK1_NES `testers/01_tester_top_down` (Sgt. Helmet R1.0, AGNES 1.0 engine). Its maps, enemies, scripts and music are copied here unchanged: `map/`, `enems/`, `script/`, `ogt/`.

## Status

| Step | State |
|---|---|
| 1. Graphics converted to SMS (`tools/smsgfx`, `gfx/gfx.spt`) | done |
| 2. Asset viewer ROM (`viewer/`) | done |
| 3. Engine (AGNES template) on SMS with Helmet's config | next |
| 4. Maps / enemies / scripts through the AGNES tools, music through `ftxt2vgm` + `vgm2psg` | with step 3 |

## Graphics (temporary art)

- **`gfx/ts.png`**: background metatiles, 16×16, 48 of them, in the 2013/R1.0 order. Map value *v* shows metatile *v−1* (the map converter's offset 1).
  - It is the redrawn set `mappy (2).bmp` with two fixes: metatile 47 moved to slot 0 (the dark grass), and one stray pixel in tile 9 set to grey.
  - Tiles 16–23 and 28–30 are still the 2013 NES-coloured ones.
- **`gfx/sprites.png`**: the redrawn sprite set.
  - **Row 1:** the player, 3 frames each for right, left, up and down. The walk cycle is 1 0 1 2; frame 1 is also the standing frame. Cell 13 holds the palette strip.
  - **Row 2:** enemies 1–4 with 2 frames each. Then the lock, which isn't used as a sprite (it's a copy of tile 15). Then the hotspot items: life recharge (burger), bomb (detonator), keycard (safe) and ammo (gun).
- **`gfx/font.png`** (64 chars) and **`gfx/extras.png`** (explosion, bullet) are from the R1.0 tester.

## Palettes

**Palette 1** is the sprite palette, in the order of the palette strip: transparent (85,85,0), black, then the 12 strip colours, plus the explosion's (255,255,170).

**Palette 0** holds the other background colours. Background tiles whose colours are all in palette 1 use palette 1, so the sprite colours don't take background slots.

With the 2013 tiles still in NES colours, palette 0 needs 19 colours. `smsgfx` merges the 3 rarest, and its report lists them:

- (170,0,0), 15 px → (85,0,0)
- (255,255,255), 11 px → (170,255,255)
- (255,0,0), 2 px → (255,85,0)

This goes away once those tiles are redrawn with the SMS palette.

## Viewer

`viewer/build.sh` (or `.bat`) converts the graphics and builds `viewer.sms`. The screen shows every room of both levels, with the sprites animated over the map.

Controls: UP/DOWN change room, button 2 switches level.
