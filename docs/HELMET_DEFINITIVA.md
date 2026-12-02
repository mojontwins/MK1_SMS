# Plan: Sgt. Helmet "Edición Definitiva" on the SMS

Agreed on 2026-12-01. Base: the CPC version in `mojontwins/MK1_Pestecera`, `released/helmet` (MK1 v5, 8 levels), rebuilt on the AGNES engine that already runs Helmet R1.0 on the SMS (`games/01_sgt_helmet`).

Next step after this one: the vertical-scrolling version (`docs/SCROLLER_STUDY.md`, and §8 below).

## 1. The game

The 8 levels use 3 maps (A, B, C), 5 enemy/hotspot sets and 4 palettes. All maps are 1×24 rooms.

| # | Name (EN) | Map | Enemies | Start (room, x, y) | Life | Palette | Tune | Mission |
|---|---|---|---|---|---|---|---|---|
| 0 | FIRST BOOT! | C | 4 | 23, 13, 7 | 5 | day | in-game A | Reach the goal (rooms 18/6, top), dodging fences and rays |
| 1 | GET'EM SAFE | C | 4 | 17, 12, 7 | 5 | dusk | in-game B | Rescue 5 hostages (tile 13 becomes a hostage) |
| 2 | EVIL COMPUTER | A | 0 | 23, 12, 7 | 10 | day | in-game A | Classic: plant 5 bombs in the computer (room 0), return to base (room 23) |
| 3 | NIGHT MISSION | B | 1 | 23, 12, 7 | 10 | night | in-game B | Classic, map B |
| 4 | PEACE MAKER | C | 4 | 11, 12, 7 | 5 | night 2 | in-game A | Reach the goal with no ammo |
| 5 | GHOST ARMY | A | 2 | 23, 12, 7 | 10 | dusk | in-game B | Classic; keys come from killing ghosts (fanties), which don't respawn |
| 6 | GHOST NIGHT | B | 3 | 23, 12, 7 | 10 | night 2 | in-game A | As level 5, on map B |
| 7 | BIKE RENEWAL | C | 4 | 5, 12, 7 | 5 | dusk | in-game B | Blow up the bike with a bomb |

The table follows `dev/my/levelset.h` and `my/ci/*` of the CPC version.

- **Palette names:**
  - day = `pal`
  - night = `pal_b`
  - dusk = `pal_c`
  - night 2 = `pal_d`
- **Coordinates:** the start positions above are CPC tile coordinates. They move with the map expansion (§3).

**Also from the CPC version:**
- **Continue:** a continue screen after game over restarts the current level.
- **Persistence:** broken walls and rescued hostages stay changed in the map.
- **Pushable boulders:** they push enemies aside, or kill the rays (types 1–2).
- **Decorations:** the computer in room 0, the planted bombs after the mission, and the bike in room 21 (levels 2 and 5) and room 5 (level 7).
- **The "HALF NEW MOTORBIKE FOR SALE!" gag** in room 21.
- **Fanties:** they need 10 shots (`FANTIES_LIFE_GAUGE`). Other enemies need 2.
- **Ammo:** maximum 99, and an ammo pickup adds 25.
- **Messages:** level names and briefings, plus in-game messages ("BOMBS ARE SET! RETURN TO BASE!").

## 2. Decisions

| Topic | Decision |
|---|---|
| Maps | All three expanded from the CPC maps (15×10 → 16×12). Fine-tune by hand afterwards |
| Palettes | All four from the CPC, auto-converted, edited afterwards. Night/dusk tint the sprites too (as on the CPC) |
| Music / SFX | Convert the CPC WYZ tunes and effects (AY → SN76489) |
| Messages | Briefing on a level intro screen (level name + briefing). In-game messages in a text box in the middle of the screen that stops the game until button 1 or 2 is pressed (sprites hidden meanwhile); then the map under it is rebuilt and play goes on |
| Language | English only for now |
| Art | A guide of what's needed (`games/01_sgt_helmet/ART_GUIDE.md`). Missing pieces use auto-converted CPC graphics as placeholders |
| HUD | The dynamic sprite HUD already in the engine (life, ammo, objects/hostages, keys) |

## 3. Maps: `cpcmap2sms`

A new FreeBASIC tool, with `.sh`/`.bat` wrappers. Input: a CPC `.MAP` (15×10 rooms, 1-based tiles) and its `.ene` files. Output: a 16×12 `.MAP` and transformed `.ene` files.

- **Rows:** a copy of row 0 goes on top and a copy of row 9 at the bottom. Neighbouring rooms' edges get the same treatment, so vertical openings stay open.
- **Column:** one extra column per room, a copy of an existing one.
  - The default choice is the column whose copy doesn't split a two-tile-wide feature: it is chosen where the column equals one of its neighbours, so a run just gets one tile longer.
  - The choice can be overridden per room in a small text file.
  - The tool reports its choices, and the viewer ROM shows the result.
- **Coordinates:**
  - y' = y + 1.
  - x' = x + 1 for columns at or right of the inserted one.
  - This applies to enemies (start, end, and path limits), hotspots, start positions, decoration positions and the coordinates in the mission code (`gpy < 48` becomes `gpy < 64`, and so on). Those are kept as tile constants in `my/` so they move with the expansion.
- **Map format:** the maps are then converted for AGNES (`rle44`), as Helmet's maps are now.

## 4. Palettes: remap tables

- **Base palettes:** the base pair (background palette 0, sprite palette 1) comes from the art, as now.
- **Variant files:** each variant (night, dusk, night 2) is a small PNG in `gfx/`. Row 1 holds base colours, and row 2 what each becomes. An artist can edit it directly.
- **Converter:** `smsgfx` gets a `PALVARIANT name file.png` command that writes `sms_pal_bg_<name>` and `sms_pal_spr_<name>`. `levelset.h` picks the pair per level, and fades keep working.
- **First version:** made automatically from the CPC tables. Each CPC palette entry that changes between `pal` and the variant is applied to the SMS colours nearest to that entry's base colour.

## 5. Music and SFX: WYZ → SN76489

The CPC has 5 tunes: title, in-game A, in-game B, game over and stage clear. It also has the WYZ sound effects.

- **Plan:** run the WYZ player (Z80) in a small emulator inside a new tool, record the AY-3-8912 register writes every frame, and convert them to SN76489 writes in a VGM. `vgm2psg` then makes PSGlib data with the rate header, as for the other music.
  - The rate is 50 Hz: the CPC is a PAL machine.
  - The tool can be reused for the ZX/CPC 128 games.
- **Conversion details:**
  - **Tone periods:** converted from the CPC's 1 MHz AY clock to the SN's 3.58 MHz. The AY plays 1 MHz / (16·P) and the SN plays 3.58 MHz / (32·N), so N = P × 1.79. Notes that would need N > 1023 (below ~109 Hz) are raised by octaves, as `ftxt2vgm` does.
  - **Volumes:** both chips use logarithmic steps, so volumes map almost 1:1.
  - **Mixer:** AY tone/noise mixing per channel becomes SN tone channels plus the single noise channel. A channel playing noise maps to the SN noise channel, with the pitch chosen from the 3 SN noise rates.
  - **Envelopes:** if a song uses the AY hardware envelope, it is approximated with volume steps.
- **SFX:** WYZ effects are converted the same way and played on channels 2 and noise.

## 6. Engine work (on AGNES, in the game's `my/` hooks where possible)

- **Levels:** 8 levels, using AGNES `MULTI_LEVEL` and `levelset.h`: map, enemies, start, life, palette and music per level. The level variables follow the CPC tables.
- **Missions:**
  - classic (plant bombs, return to base);
  - reach the goal;
  - no ammo;
  - hostages (special tile → counter, persisted);
  - ghost keys (fanty killed → key; no fanty respawn);
  - bike.
- **Decorations:** room decoration lists (computer, bombs, bike), drawn when entering a room.
- **Persistence:** of broken walls and taken hostages. AGNES's map persistence keeps the list in VRAM on the SMS.
- **Boulders:** pushed boulders against enemies (custom `on_tile_pushed`).
- **Screens:** level intro screen, in-game text box, continue screen.
- **Rays:** electric fences and rays are linear enemies of types 1–2 and evil tiles.

## 7. Order of work

1. ~~Plan saved~~ (done).
2. ~~Art guide~~ (done): `games/01_sgt_helmet/ART_GUIDE.md`, with reference images.
3. ~~`cpcmap2sms`; the 3 maps in the viewer ROM~~ (done). Every room got its column at 12, the column the NES maps had and the CPC dropped; no room split the fence pair. The 5 enemy sets get converted with step 5.
4. ~~Palette variants~~ (done): `PALVARIANT`, auto-made from the CPC swaps, shown in the viewer.
5. ~~Level structure~~ (done): `dev/assets/levelset.h` (8 levels: maps, enemy sets, start positions, life, palettes), `game.c` level loop with continue and ending. The maps and enemies are converted from `map_def/` by the build.
6. Missions: **coded, partly tested**. In `dev/my/` (`extra_modules.h`, `extra_inits.h`, `extra_routines.h`, `on_entering_screen.h`, `map_renderer_customization.h`, `on_tile_got.h`, `on_enems_killed.h`, `helmet_decos.h`): classic bombs and return, goal, no ammo, hostages (13 → 21, tile_get, persistent), ghosts give keys and stay dead, bike, decorations, broken-wall persistence. Checked in the emulator: all 8 levels start with the right map, room, palette, life and decorations; the ending follows level 8. Boulders vs enemies (CPC `on_tile_pushed.h`) done in `my/on_tile_pushed.h` + `my/enems_custom.h`: a boulder pushed onto a type 3 kills it; types 4+ are pushed one tile and die against an obstacle or the screen edge; checked in the emulator. Pushing works holding button 1 (`FIRE_TO_PUSH_HELD`). Still to do: playing each mission through.
7. ~~Intro screen, in-game messages, continue screen~~ (done). In-game messages first used a timed text bar over the bottom map row; in the scroller it could not line up with the screen edge (the name table is a ring, `cam_y` moves by pixels), so it became a text box in the middle of the screen that stops the game until button 1 or 2 is pressed (sprites hidden meanwhile); then the map under it is rebuilt and play goes on. `ingame_text ()` takes the message; `textbox_do ()` (called from `my/effects.h`, at the end of the frame) shows it. Code: `dev/my/extra_modules.h`.
8. ~~WYZ → SN conversion~~ (done): `tools/wyz2vgm` runs the CPC WYZ player in a Z80 interpreter and converts the AY registers to SN76489 (see `docs/MUSIC_TOOLS.md`). The 5 tunes (title, in-game A/B alternating by level, game over, stage clear on the new "ZONE CLEAR" screen) and the 15 effects, mapped onto the engine's SFX ids in `dev/data/res.lst`. Converted at build time from `cpc/mus/*.mus` and `mus/` (instruments, effects, wrapper).
9. Placeholder art replaced as the new art arrives.

## 8. Scrolling version (next step): camera

Not a centred camera. The player moves freely inside a central band of the screen. The camera only starts to move when the player passes a threshold near the top or bottom, and then catches up gradually.

- **Dead zone:** the band in which the player moves without scrolling, e.g. the middle 64–96 px.
- **Catch-up:** past the threshold, the camera moves by a fraction of the distance, with a maximum speed per frame, until the player is back inside the band. No snapping.
- **Limits:** the camera is clamped at the top of room 0 and the bottom of room 23.

The band sizes and the catch-up speed are `config.h` values, tuned in play.

## Memory

Maps and enemies + hotspots (5 × 336 bytes) live in data banks, not in the fixed banks: AGNES' CHR-ROM modes with the `CHR_*` macros of `sms_runtime/chrrom_sms.h` (`patches/0004` applied to `dev/engine`). This took the fixed banks from 2.3 KB to 9.3 KB free. The maps were first RLE44 (3 × ~1.8 KB, 16 tiles); they are now unpacked (`MAP_FORMAT_RAW_CHRROM`, `tools/rawmapchrrom`, 3 × 4.5 KB), so any of the 48 tiles can be painted, and a room is one `ldir`. `agnes_lib` places each map in any bank; the enemy sets stay together (group `levels`).

CPU, profiled over the same 300 frames of play (NTSC), before → after:

| | before | after |
|---|---|---|
| frame time used | ~43 % | ~36 % |
| `l_asr` (sccz80's shift loop) | 4.5 % | gone |
| `hud_update` + draw | 5.2 % | 2.6 % |
| fixed banks free | 9.3 KB | 8.8 KB |

- **Shifts:** sccz80 calls a loop (`l_asr_hl_by_e`, ~35 cycles a bit + the call) for every `x >> n`, even `unsigned char >> 4`. `toolchain/sccz80_shifts.rules` (zcc `-custom-copt-rules`) unrolls them: `srl l` ×n when the value is a byte, `sra h / rr l` ×n otherwise, and na_th_an's `HLshr6_A` for `>> 6` into a byte (the fixed point → pixel conversions). Costs ~550 bytes of code, all builds of the game use it.
- **HUD:** `hud_draw ()` (in `engine/frame.h`) writes the 4 sprites straight into the HAL's SAT shadow (`hal_sat_hi`, now PUBLIC in `neslib_sms`).
- **Enemies:** `enems_move` is Z80 (`engine/enems_move_asm.h`, on with `ENEMS_MOVE_ASM` in `config.h`; the C version in `enengine.h` stays as the reference). The original C is kept as comments next to the asm. Level 8 benchmark: flick screen 22.9 % → 15.1 % of a frame, scroller 55.8 % → 34.1 % (the enemy fields are one record per slot, copied with LDIR). 1.2 KB smaller. Checked against the C with `test/emu/ab_test.py`: every game frame of 48 runs identical.
- **Next, if needed:** `player_move` (~10 %), `oam_meta_spr` (~900 cycles per enemy) (docs/TODO.md).

## Vertical scroller

Built: `build.bat scroll` → `sgt_helmet_scroll.sms`. Design and status: `docs/SCROLLER.md`.
