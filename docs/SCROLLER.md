# The vertical scroller (MAP_SCROLL_VERTICAL)

A compile-time option of the AGNES engine on SMS for maps **one room wide** (16 metatiles = 256 px) and `MAP_H` rooms tall. The flick-screen engine is unchanged when it is off. Sgt. Helmet builds both: `build.bat` (flick-screen, `sgt_helmet.sms`) and `build.bat scroll` (`sgt_helmet_scroll.sms`).

The design follows `SCROLLER_STUDY.md`. This file describes what was built.

## Model

- **Room-local coordinates.** Every object keeps the engine's own coordinates inside its room (y with the 16 px offset, `py` in 10.6 fixed point) and a room. The player's room is `n_pant`. A 24-room world is 4,608 px tall and wouldn't fit the engine's 8-bit pixel coordinates; this way nothing in the engine's movement code changes.
- **Camera.** `cam_y` is the world pixel at the top of the screen; `cam_room = cam_y / 192`. The vertical scroll register is `cam_y % 224`.
- **Dead zone.** The camera doesn't move while the player's screen y is between `SCROLL_ZONE_TOP` (64) and `SCROLL_ZONE_BOTTOM` (104). Past them it catches up at up to `SCROLL_MAX_SPEED` (3) px per frame. It stops at the top of room 0 and the bottom of the last room. All three can be set in `config.h`.
- **Window.** The rooms on screen are always `cam_room` and `cam_room + 1`. They are decoded back to back: `win_map` (tiles, 384 bytes), `win_attr` (behaviours, with a row of walls above and four below) and `win_brk` (breakable lives). `map_attr`, `map_buff` and `brk_buff` become pointers to the player's room in the window. So `map_attr [COORDS (x, 12)]` is row 0 of the room below, and the collision code sees across the boundary without knowing about it.
- **Window shift.** When the camera enters another room, the window slides one room (`ldir`) and the incoming room is decoded with the map renderer in asm (`scroll_unrle`, the game's `map_renderer_customization.h`, the locks, `scroll_blit`), under one frame.
- **Name table ring.** 14 metatile rows (224 px): world row R lives in character rows `(R % 14) * 2` and `+ 1`. When the camera crosses a row, that row is built from the window (`scroll_row_build`, ~3,000 cycles) and copied in the next vblank by the HAL (`nt_row_upload`, 128 bytes), together with the scroll register.
- **Enemies.** 6 slots, 3 per room, by room parity: room r uses slots `(r & 1) * 3 ..`. The incoming room takes the bank of the room that left, after its enemies are saved (`PERSISTENT_ENEMIES`). In `enems_move`, each enemy runs with its room's `map_attr` and screen offset (`en_room`, `en_dy`). For an enemy in the other room, `pry` / `py` are the player as seen from that room (`pry + pdy - en_dy`): near the boundary that fits in 8 bits and is the real place (`en_far` 2), so chasers aim right and the player can be touched across the boundary; further away the player is "far above" (`pry` 0) or "far below" (255) (`en_far` 1), so chasers still head the right way and nothing touches.
- **Bullets.** Each bullet has a room (`broom`) and a y local to it. At the top or bottom of its room it goes on in the next one; it is gone only when it leaves the two rooms on screen. Walls and breakable fences are tested in the bullet's room (`scroll_room_ctx`: `map_attr`, `map_buff`, `brk_buff`, `n_pant` and `scr_dy` of another room of the window, so `breakable_break` and `map_set` work there; `scroll_room_back` returns to the player's). Enemies are hit by bullets in their room. A breaking fence remembers its room (`brkr`); if that room leaves the screen before the animation ends, it is only marked broken (`tg_all`).
- **Enemy shots** live in the player's room frame with a 16-bit y, so they can be anywhere in the window (below 0: the room above; past 255: the room below). An enemy in the other room can shoot (`enems_shoot_aimed`: aims with the player's real position, from the shooter's room offset `coco_dy`; no shot if the player is more than 200 px away vertically). Shots collide with walls in either room (rows of `map_attr` below 0 or past 11 are the other room), and hit the player in his room. When the player changes room, their y moves by 192.
- **Hotspots.** Both rooms on screen show their item (`hotspots_paint`): the player's room's is the active one (`hrt`), the other room's is drawn from the hotspot arrays in RAM (`ht`, `hyx`, `hact`). When the player changes room, `scroll_enter_room` makes the new room's item the active one.
- **Player between rooms.** No redraw: `scroll_player_room` moves `n_pant` and `py` by one room (where `flickscreen.h` ran), and `scroll_enter_room` does the rest of `prepare_scr`'s job: the hotspot, enemy shots moved to the new room's frame, and the game's `on_entering_screen` hook.
- **tile_got** (hostages, broken walls) is kept for every room in RAM (`tg_all`, 24 bytes a room), instead of VRAM: rooms are decoded while the display is on.
- **Sprites.** `scr_y (y)` turns a room-local y into a screen y for the room being drawn (`scr_dy`), and says whether it is on screen.
- **Text bar.** Drawn over the two character rows at the bottom of the screen in the ring; the camera stops from the moment the message is queued until the bar is gone (`scroll_frozen`), and the bar is restored at the rows it was drawn on (`tb_cy`) and the player can't leave the screen meanwhile. Afterwards the rows under it are rebuilt from the window. In Helmet, the level's message shows once (not on every room), and the computer room's every time.

## Code

| File | What |
|---|---|
| `engine/scroller_early.h` | Variables; `scr_y`, the window pointers, `scroll_row_build`, `map_set`, `scroll_unrle`, `scroll_blit`. Z80 |
| `engine/scroller.h` | Window load and shifts, enemy banks, ring, camera, player between rooms, level start. Z80, except `scroll_enter_room` (game hook) |
| `neslib_sms` HAL | `nt_row_upload` (a block copied to VRAM in vblank, before the scroll registers); `scroll ()` takes a 16-bit y |
| `sms_runtime/general_sms.asm` | `attr_at` reads through the `map_attr` pointer, rows -1..12 (`-Ca-DMAP_SCROLL_VERTICAL`) |
| `sms_runtime/printer_sms.asm` | its `map_set` is left out (the scroller has its own) |
| engine, `#ifdef MAP_SCROLL_VERTICAL` | `mainloop.h` (level start, room changes, camera), `enengine.h` (6 slots, room context, rendering), `map_renderer_complex.h`, `player.h`, `hotspots.h`, `bullets.h`, `cocos.h`, `enem_pursuers.h`, `ram/*.h` (`EN_SLOTS`) |

## Cost (Helmet, NTSC, 400 frames scrolling through rooms 23 → 22)

- About 60 % of the frame; one frame in 400 ran long (the room decode).
- `enems_move` is now Z80 (`engine/enems_move_asm.h`, `ENEMS_MOVE_ASM`). On level 8 with 4 live enemies it takes 34 % of a frame; the C takes 56 % (with the slot bug below fixed: the earlier "37 %" was the buggy C, which skipped some enemies).
- **Fixed:** sccz80 miscompiled `en_bank_room [gpit >= 3]` (FINDINGS §17): slots 1–5 used the wrong room, and some enemies never moved. Pursuers also sometimes spawned with speed 0 (`rand8`, same section).
- **Fixed:** a black band (one character row) at a fixed place in the map: `prepare_scr` cleared the script text line (`LINE_OF_TEXT`, row 26), which in the scroller is a row of the ring (FINDINGS §19).
- The scroller itself (camera, ring, rows): ~1.5 % on average.

## Not done yet

- The text bar can sit up to 7 px above the bottom when `cam_y` isn't a multiple of 8.
- Maps more than one room wide (horizontal scrolling) are not supported.
- Level design: the rooms were designed as separate screens; some enemy placements may need a look now that two rooms are visible at once.
