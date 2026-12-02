# Sgt. Helmet's Training Day (SMS)

Pilot game for MK1_SMS. Base: MK1_NES `testers/01_tester_top_down` (Sgt. Helmet R1.0, AGNES 1.0 engine). Its maps, enemies, scripts and music are copied here unchanged: `map/`, `enems/`, `script/`, `ogt/`.

How to change the maps, enemies, graphics, music and SFX, and rebuild: **[HOWTO.md](HOWTO.md)**.

## Status

The game is now the **Edición Definitiva**: the 8 levels of the CPC version, on the AGNES engine. Plan and progress: `docs/HELMET_DEFINITIVA.md`.

| Step | State |
|---|---|
| Graphics converted to SMS (`tools/smsgfx`, `gfx/gfx.spt`) | done, CPC placeholders where art is missing (`ART_GUIDE.md`) |
| Asset viewer ROM (`viewer/`) | done: 3 maps, 4 palettes |
| Engine (AGNES R1.0 = template) on SMS | plays |
| HUD | dynamic sprite HUD: 4 sprites (icon, =, 2 digits) show whatever changed last for ~5 s |
| Maps and enemies | the 3 CPC maps and 5 enemy sets, expanded to 16×12 rooms (`map_def/`) |
| 8 levels | done: maps, enemy sets, start positions, life, palettes; level intro, continue, ending |
| Missions | coded (goal, hostages, classic bombs, no ammo, ghosts give keys, bike); not all played through yet |
| Messages | level intro screen (number, name, briefing); in-game messages in a text box that stops the game until button 1 or 2 is pressed |
| Title / ending screens | text screens for now |
| Vertical scroller | `build.bat scroll`: camera with dead zone, two-room window, 6 enemy slots, in Z80 (`docs/SCROLLER.md`) |
| Music / SFX | the 5 CPC WYZ tunes and 15 effects, converted to SN76489 by `tools/wyz2vgm` at build time |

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
2. converts the maps and enemies in `map_def/` to data-bank resources (`rawmapchrrom`, unpacked maps; `eneexp3 bin`);
3. converts the CPC music and effects (`mus/wyz_wrap.asm` assembled with z88dk-z80asm, then `wyz2vgm` and `vgm2psg`);
4. packs the data banks (`agnes_lib pack`);
5. compiles with z88dk sccz80 (with the char-promotion fix, `toolchain/`);
6. builds the ROM (`agnes_lib rom`).

`map_def/` holds the expanded maps and enemy sets. They were made once from the CPC files by `map_def/convert_cpc.sh` (`.bat`), and are source from then on: edit them by hand (Mappy / ponedor). Running that script again overwrites those edits.

**Controls:** d-pad to move, button 1 to fire, push boxes and use things (NES B). The game always starts at level 1; a game over from level 2 on offers a continue. Cheat (skip level): UP + button 1 + button 2 (the NES used SELECT, which the SMS pad doesn't have).

**Engine port notes** (what changed from the NES R1.0 code):

- **Hot routines:** `engine/printer.h` and the collision helpers in `engine/general.h` now come from `sms_runtime/` (Z80).
- **Screen geometry:** `autodefs.h` makes the play area the whole screen: `TOP_ADJUST 0`, `SCROLL_Y 0`, sprites at `pry - 16`.
- **No attribute table:** palette bits live in each name-table word on the SMS, so the attribute-table writes are gone from the map renderers and the frame.
- **6502 inline asm:** rewritten in C (`enengine.h`, `SET_FROM_PTR`).
- **Update list:** 4-byte records, `set_vram_update (&update_index, update_list)`.
- **Map persistence:** kept in VRAM, at `0x3400`.
- **Music and SFX:** librarian resource ids (`dev/data/res.lst`). The SFX come first, so their ids are the engine's SFX numbers; `res.lst` says which CPC effect each engine SFX uses. All SFX play on SN channel 2 + noise (`definitions.h` wraps `sfx_play`).
- **Graphics:** loaded once at boot from bank resources (`sms_load_graphics ()` in `game.c`).
- **Player animation:** 3 frames per direction (`config.h` `CELL_FACING_*`, `my/player_frame_selector.h`).
- **Push:** hold button 1 and walk into a boulder (`FIRE_TO_PUSH_HELD`). Boulders kill or shove enemies (`my/on_tile_pushed.h`, `my/enems_custom.h`).
- **Level data in a data bank:** `MAP_FORMAT_RAW_CHRROM` (unpacked, any of the 48 tiles) + `ENEMS_IN_CHRROM` (the engine's CHR-ROM reads go through `sms_runtime/chrrom_sms.h`).
- **Engine additions for Helmet:** `my/on_enems_killed.h` hook in `enems_kill`; `PERSISTENT_DEATHS_CUSTOM` (the hook decides which deaths persist: ghosts); `PERSISTENT_BREAKABLE` (broken walls share the `tile_got` bits and come back as `BREAKABLE_ERASE`); `my/enems_custom.h` hook for live enemies; `my/on_tile_pushed.h` hook in `process_tile.h`.
