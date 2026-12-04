# The scroller (MAP_SCROLL)

A compile-time option of the AGNES engine on SMS. The flick-screen engine is unchanged when it is off. Two ways to turn it on:

- `MAP_SCROLL_VERTICAL`: the whole map is one vertical section (maps one room wide). Sgt. Helmet: `build.bat scroll` (`sgt_helmet_scroll.sms`).
- `MAP_SCROLL_SECTIONS`: each map is cut into **sections** in `games/<game>/sections.txt`. A section is a straight row of rooms (horizontal scrolling) or a straight column (vertical scrolling); a room in no section is a flick-screen room. Cheril the Writer: `build.bat scroll` (`cheril_the_writer_scroll.sms`).

Both define `MAP_SCROLL`, which is what the engine tests. The design follows `SCROLLER_STUDY.md`. This file describes what was built.

## sections.txt

One block per map file, in any order:

```
# comment
map level1.MAP
ABBBBBBC
ADDDEFFF
AGHIIIII
```

- `map <file>`: the map file as it is named in `data/maps.txt` (path and case don't matter). Levels pick their map in `assets/levelset.h`, so the block goes with the map, not with the level number.
- Then one line per row of rooms, one character per room, as the rooms are laid out in the map (`MAP_W` × `MAP_H`).
- The same letter marks one section. Its rooms must be a straight row (horizontal) or a straight column (vertical), with no gaps. Letters can be reused in another block.
- `.` or a letter used for a single room: a flick-screen room.

`tools/sections` (`sections.bas`) checks the file and writes `assets/sections.h`: `MAP_nn_sec_room []` (the section of each room) and `MAP_nn_sec_info []` (first room, length, axis of each section). The game's build script runs it; `levelset.h` lists the arrays per level (`l_sec_room`, `l_sec_info`).

Entering a section, or moving to another one, is a flick: the screen is redrawn (`prepare_scr`) and the camera is placed on the player's room. Inside a section the player walks from room to room with no redraw.

## Model

- **Room-local coordinates.** Every object keeps the engine's own coordinates inside its room (8-bit pixels, `px` / `py` in fixed point) and a room. The player's room is `n_pant`. Nothing in the engine's movement code changes.
- **Camera.** `cam` is the world pixel along the section's axis (`sec_axis`: 0 vertical, 1 horizontal) at the top or left of the screen. `cam_k` is the room of the section under it, `cam_room` its map room, `cam_room2` the next room (0xff past the end of the section).
- **Dead zone.** The camera doesn't move while the player is between `SCROLL_ZONE_TOP` / `BOTTOM` (64 / 104) or `SCROLL_ZONE_LEFT` / `RIGHT` (96 / 144) on screen. Past them it catches up at up to `SCROLL_MAX_SPEED` (3) px per frame. It stops at the ends of the section. All can be set in `config.h`.
- **Window.** The rooms on screen are always `cam_room` and `cam_room2`. They are decoded back to back: `win_map` (tiles), `win_attr` (behaviours, with walls around) and `win_brk` (breakable lives). `map_attr`, `map_buff` and `brk_buff` point to the player's room in the window, so collision code sees across the boundary without knowing about it. Horizontally, the next room's column 0 is 192 bytes on; `attr_at` follows the seam (`p_seam`).
- **Window shift.** When the camera enters another room, the window slides one room and the incoming room is decoded in asm (`scroll_unrle`, the game's renderer customisation, locks, `scroll_blit`), under one frame.
- **Name table ring.** Vertical: 14 metatile rows (224 px), a row built when the camera crosses it (`scroll_row_build`) and copied in the next vblank (`nt_row_upload`). Horizontal: 32 character columns, a column built when the camera crosses it (`scroll_col_build`) and copied in vblank (`nt_col_upload`); the leftmost 8 pixels are masked (`hal_left_mask`, VDP register 0) because the incoming column is drawn there.
- **Offsets.** `pdx` / `pdy` place the player's room on screen, `scr_dx` / `scr_dy` the room being drawn now. `scr_y ()` turns a room-local position into a screen one; sprites get `scr_dx` through the HAL (`hal_spr_dx`: added to sprite X in `oam_spr` / `oam_meta_spr`, pieces outside 0..255 left out).
- **Enemies.** 6 slots, 3 per room, by the parity of the room's place in the section. The incoming room takes the bank of the room that left, after its enemies are saved (`PERSISTENT_ENEMIES`). In `enems_move`, each enemy runs in its room's context (`scroll_en_ctx`: its half of the window, `en_dx` / `en_dy`, `cs_dx` / `cs_dy` for its shots). For an enemy in the other room the player is seen from that room along the axis: near the boundary that is the real place (`en_far` 2), so chasers aim right and touching works across it; further away he is "far" (`en_far` 1: coordinate 0 or 255), and nothing touches.
- **Bullets** (vertical sections): each bullet has a room (`broom`) and goes on into the next room of the section; walls and breakables are tested in its room (`scroll_room_ctx`).
- **Enemy shots** live in the player's room frame with 16-bit coordinates, so they can be anywhere in the window. A shooter in the other room shoots from its room offset. Shots collide with walls in either room. When the player changes room they move by 192 (vertical) or 256 (horizontal).
- **Hotspots, interactives, propellers, shines.** Both rooms show their items; the player's room's hotspot is the active one. Propeller columns and their "floaty" attribute effect are set up for every decoded room.
- **Player between rooms.** No redraw: `scroll_player_room` moves `n_pant` and the coordinate by one room, and `scroll_enter_room` does the rest of `prepare_scr`'s job (hotspot, room lists, interactives, shots, the game's `on_entering_screen`).
- **tile_got** (broken walls, collected tiles) is kept for every room in RAM (`tg_all`), not in VRAM: rooms are decoded while the display is on.
- **Text box.** Drawn on the ring around the middle of the screen, from fixed-bank code (`scroll_textbox_frame`, `scroll_textbox_text`); afterwards the rows or columns under it are rebuilt from the window.

## Code

| File | What |
|---|---|
| `engine/scroller_early.h` | Variables; `scr_y`, window pointers, row and column builders, `map_set`, `scroll_unrle`, `scroll_blit`. Z80 |
| `engine/scroller.h` | Window load and shifts, enemy banks, ring, camera, player between rooms, section start. Z80, except `scroll_enter_room` (game hooks) |
| `engine/enengine.h` | `scroll_en_ctx` (Z80), the 6-slot loop of the C `enems_move` |
| `neslib_sms` HAL | `nt_row_upload`, `nt_col_upload`, `hal_left_mask`, `hal_spr_dx`; `scroll ()` takes 16-bit values |
| `sms_runtime/general_sms.asm` | `attr_at` reads through the `map_attr` pointer, across the seam (`-Ca-DMAP_SCROLL`) |
| `sms_runtime/printer_sms.asm` | its `map_set` is left out (the scroller has its own); `update_list_tile_h` for the column ring |
| `tools/sections.bas` | `sections.txt` → `assets/sections.h` |
| engine, `#ifdef MAP_SCROLL` | `mainloop.h`, `player.h`, `hotspots.h`, `cocos.h`, `bullets.h`, `interactives.h`, `propellers.h`, `shines.h`, `textbox.h`, `map_renderer_complex.h`, `enem_*`, `ram/*.h` |

## Tests (`test/emu`)

- `ab_test.py`: game-frame A/B of two builds (all game RAM, every frame).
- `nt_check.py`: the visible name table against the map, during random walks.
- `spr_check.py`: sprites missing or left over, against the objects in RAM.
- `smsshot --hist F file`: cycles per PC from game frame F (profiling).

## Cost

Helmet (vertical, `ENEMS_MOVE_ASM`): about 60 % of an NTSC frame; the scroller itself ~1.5 %.

Cheril (`ENEMS_MOVE_ASM` since the platformer types were added to the Z80 `enems_move`): two rooms of enemies run every frame instead of one. Frames that took more than one vblank during 2,100 game frames of random walking per level (PAL / NTSC):

| Level | 0 | 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|
| scroll, PAL | 0 | 9 * | 14 | 4 * | 2 |
| scroll, NTSC | 5 | 11 * | 33 | 4 * | 14 |

(*: the long ones are text boxes, which wait for the button.)

Levels 2 and 4 have many fanties. Done: the tile collision lookup inlined per axis, the room offsets of `scroll_en_ctx` worked out once per room and frame, `scr_y` and the sprite-stream lookup trimmed, the column build and the vblank column upload unrolled, 8-bit fanties (`FANTY_PRECALC`), `cocos_do` in Z80 (`COCOS_DO_ASM`), enemy records copied with unrolled LDIs and without the fixed-point bytes for types that do not use them, the other room's interactives looked up once, `scroll_en_player_ctx` in Z80, the Z80 `enems_move` (linear without wall checks, moving platforms, stepping on enemies, resonators, steady shooters, saws, compiled enemies), no 16-bit multiplies in the C slot loop (`en_t_gpit`), `scroll_en_ctx` in Z80, a faster `oam_meta_spr` path for `hal_spr_dx`.

## Not done yet

- Horizontal sections: player bullets don't cross rooms (Cheril and Espitene don't shoot).
- Espitene: the ring Espinete drops goes away when he changes room (as on the NES, where it was a flick); the water split of Broken Fridge is off in vertical sections.
- Tile chac-chacs (`ENABLE_TILE_CHAC_CHAC`) are not supported in a scroll build (`#error`).
- Level design: the rooms were designed as separate screens; some enemy placements may need a look now that two rooms are visible at once.
