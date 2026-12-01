# Sgt. Helmet's Training Day (SMS)

Pilot game for MK1_SMS. Base: MK1_NES `testers/01_tester_top_down` (Sgt. Helmet R1.0, AGNES 1.0 engine). Its maps, enemies, scripts and music are copied here unchanged: `map/`, `enems/`, `script/`, `ogt/`.

## Status

| Step | State |
|---|---|
| 1. Graphics converted to SMS (`tools/smsgfx`, `gfx/gfx.spt`) | done |
| 2. Asset viewer ROM (`viewer/`) | done |
| 3. Engine (AGNES R1.0 = template) on SMS with Helmet's config | **boots and plays**: title, both missions, flick-screen rooms, enemies, hotspots, music |
| 4. HUD | dynamic sprite HUD: 4 sprites (icon, =, 2 digits) show whatever changed last for ~5 s (`engine/frame.h`, `gfx/hud.png`, temporary icons) |
| 5. Title / frame / cut screens redrawn for 256×192 | text screens for now |
| 6. SFX | silent placeholders until the FamiTracker SFX are exported as text |
| 7. Maps / enemies / scripts rebuilt by the AGNES tools inside this repo | the R1.0 generated headers are used as they are (`dev/assets/`) |
| 8. Level 1 (night) palette | uses level 0's for now |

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

## Building the game

`dev/build.sh` (or `dev/build.bat`) runs the whole build and writes `dev/sgt_helmet.sms` (128 KB):

1. converts the graphics (`smsgfx`);
2. converts the music (`ftxt2vgm` and `vgm2psg`);
3. packs the data banks (`agnes_lib pack`);
4. compiles with z88dk sccz80 (with the char-promotion fix, `toolchain/`);
5. builds the ROM (`agnes_lib rom`).

**Controls:** d-pad to move, button 1 to fire, push boxes and use things (NES B). On the title screen, UP/DOWN choose the mission. Cheat (skip level): UP + button 1 + button 2 (the NES used SELECT, which the SMS pad doesn't have).

**Engine port notes** (what changed from the NES R1.0 code):

- **Hot routines:** `engine/printer.h` and the collision helpers in `engine/general.h` now come from `sms_runtime/` (Z80).
- **Screen geometry:** `autodefs.h` makes the play area the whole screen: `TOP_ADJUST 0`, `SCROLL_Y 0`, sprites at `pry - 16`.
- **No attribute table:** palette bits live in each name-table word on the SMS, so the attribute-table writes are gone from the map renderers and the frame.
- **6502 inline asm:** rewritten in C (`enengine.h`, `SET_FROM_PTR`).
- **Update list:** 4-byte records, `set_vram_update (&update_index, update_list)`.
- **Map persistence:** kept in VRAM, at `0x3400`.
- **Music and SFX:** librarian resource ids (`dev/data/res.lst`). The SFX come first, so their ids are the engine's SFX numbers.
- **Graphics:** loaded once at boot from bank resources (`sms_load_graphics ()` in `game.c`).
- **Player animation:** 3 frames per direction (`config.h` `CELL_FACING_*`, `my/player_frame_selector.h`).
