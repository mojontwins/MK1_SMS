# Study: Sgt. Helmet as a top-down vertical scroller

Status: **study only**. Nothing here is implemented.

Base: `testers/01_tester_top_down` (Sgt. Helmet R1.0 on AGNES 1.0), whose map is 1 screen wide and 24 screens tall (`MAP_W 1`, `MAP_H 24`).

## 1. Summary

It is feasible. The data formats and the per-screen design of the engine can stay as they are, because Helmet's map is a single column of screens:

- **Vertical only.** The map is 16 metatiles wide, which is 256 px: the SMS screen width. Only the vertical scroll register moves, and nothing ever needs horizontal streaming.
- **At most two rooms on screen.** A room is 192 px tall, exactly the visible height. So any camera position that isn't a multiple of 192 shows the bottom of room *n* and the top of room *n+1*, and never more than those two.
- **Enemy slots need no dynamic allocation.** Room *n* always uses the slot bank given by its parity (`n & 1`). The room that scrolls in (*n+2*) has the same parity as the room that scrolls out (*n*), so it simply takes over that bank.
- **Coordinates stay local to each room.** Every object keeps its room-local position. Only rendering and the few interactions that cross a room boundary need a room index.

The hard parts are the **HUD** (§5) and the **cost of running two rooms of enemies** (§6). Both need measuring before deciding.

## 2. Screen and name table

- **Display:** SMS mode 4 shows 192 lines from a name table of 32×28 cells (224 px). The vertical scroll register wraps at 224, so the name table works as a ring of 28 character rows, which is 14 metatile rows. Only 12 are visible at once.
- **Streaming:** whenever the camera crosses a metatile boundary (every 16 px), the incoming metatile row is written to the ring row just outside the view. That is 32 words per character row, ×2: 128 bytes. One `OTIR`-style burst of ~1.5 k cycles in vblank fits easily next to the SAT upload (~3.1 k) inside the ~15.9 k-cycle NTSC vblank.
- **Pace:** at 1 px/frame the camera crosses a metatile row every 16 frames. At the player's top speed (about 2 px/frame) it is every 8 frames. The ring always has spare rows, so a row can be prepared a frame or more ahead.
- **Latching:** the VDP latches the vertical scroll once per frame. It can't be changed in the middle of the screen, unlike the horizontal scroll. This is what makes the HUD the hard part (§5).
- **Sprite Y:** in 192-line mode, a Y of `$D0` (208) ends the sprite list. The HAL's off-screen Y must never be 208, and that has to be checked for sprites leaving at the bottom edge.

## 3. Map, collision and room data

- **Two-room window:** keep a window of the two rooms on screen. That means two `map_buff` (2 × 192 bytes) and two `map_attr` (2 × 192 bytes), 768 bytes in all, against the 384 bytes used now.
- **Decoding:** each room still comes from the same per-screen RLE44 map data, decoded whole when the room enters. Decoding a 192-byte RLE44 screen takes a few thousand cycles, and it happens once every 192 px of scrolling.
- **Map queries:** collision probes (`cm_two_points`, `cm_three_points`, `collide` in `general_sms.asm`, plus `map_detectors.h`) take a room index. In practice the player's probes need one extra case: when a probe lands at y < 0 or y ≥ 192, use the other half of the window. Enemies and bullets stay inside their own room.
- **Map persistence:** the NES keeps breakable/pushed tiles in spare VRAM (`MAP_CLEAR_LIST_ADDRESS 0x2c40`). On SMS this becomes a RAM list. Any change to a room that is currently in the window is also written into the window and, if the row is visible, into the name table.
- **Per-room data:** hotspots, enemy sets, flags and script triggers are already stored per room. With two rooms live, two hotspots can be active at once, one per window half.

## 4. Objects and coordinates

**Player.** It keeps `px`/`py` as 10.6 fixed point local to its current room, plus `n_pant`.

- A 24-screen world is 4,608 px tall, which doesn't fit in 10.6 fixed point. So the room-local scheme isn't just convenient, it is needed.
- When `pry` leaves 0…191, `n_pant` changes and `py` is adjusted. This is the same thing `flickscreen_do_vertical` does now, but without redrawing anything.
- What counts as the player's room is still `n_pant`, so "entering screen" script events and level-progress logic keep their meaning.

**Camera.**

- It is kept as `cam_room` + `cam_y` (0…191).
- It follows the player with a dead zone, and is clamped at the top of room 0 and the bottom of room 23.
- The rooms in the window are `cam_room` and `cam_room + 1`.

**Rendering.** For an object in room `r` at local y, the sprite Y is `(r - cam_room) * 192 + y - cam_y`, clipped to the screen. This is one subtraction for objects in `cam_room` and one add of 192 for the other room.

**Enemies.**

- The slot bank is chosen by room parity: room `r` uses slots `(r & 1) * 3 … +2`, so 6 slots in total. When a room enters, it loads into its bank (`enems_load` with a slot base), and the outgoing room's slots in that bank are simply overwritten.
- Room-bounded behaviours (linear, compiled, steady shooters) need no change: they live inside their room's rectangle.
- The behaviours that chase the player (pursuers, fanties, homing) compare their position with the player's. When the player is in the other room, the player's y has to be converted into the enemy's room (±192). That is one helper, applied where those modules read `pry`.
- `PERSISTENT_ENEMIES` already keeps enemy state per room, so a room scrolling out and back in keeps its state.

**Bullets and enemy shots.** They have to carry a room index, or wrap into the neighbouring room like the player does. Bullet-vs-enemy checks test the enemies of the bullet's room. Shots that leave the window are removed.

**Screen-change hooks.** `flickscreen.h` is replaced by a scroll manager.

- These hooks fire on a different event than they do now:
  - `my/custom_flickscreen.h`
  - the on-enter scripts
  - `RESPAWN_ON_ENTER`
  - the `hotspots` setup
- "Room enters the window" (load data, enemies, hotspot) is a separate event from "player enters room" (scripts, respawn point, `n_pant`).
- Which hook belongs to which event has to be decided per feature.

**Fixed-screen effects.** Text boxes, the shaker and pause draw over the play area. With scrolling they either freeze the camera while they show (the simplest choice), or they are drawn with sprites.

## 5. The HUD problem

On SMS the 256×192 screen is entirely play area, even without scrolling. Helmet's NES layout (`GAME_AREA_TOP`: play area plus a HUD band below) doesn't fit anyway. With vertical scrolling, a HUD drawn in the name table would scroll with the map, and the scroll can't be split mid-frame. The options:

| Option | How | Cost |
|---|---|---|
| A. Side strip in sprites | Icons and digits stacked down one 8-px column, on the left edge, with VDP reg 0 bit 5 blanking map column 0 | 1 sprite per line, so it barely touches the 8-per-line limit. Loses 8 px of map at the left edge (Helmet's edges are walls) |
| B. Top band in sprites | Life / ammo / objects across the top 8–16 px | Up to 8 sprites on those lines, so game sprites there get dropped or flicker |
| C. HUD only when it matters | Show it on pause, and for a second after a value changes | No permanent cost, but a different feel |
| D. 224-line mode | Extra 32 lines | SMS2/Game Gear only; doesn't work on SMS1. Rejected |

The SMS VDP can also lock columns 24–31 against vertical scrolling (reg 0 bit 7). That would allow a tile HUD on the right, but it shrinks the play area to 192 px and would need horizontal scrolling of a 256-px map. Rejected for Helmet.

**Recommendation:** A, possibly combined with C for detail (for example, keys and objects shown on pause).

## 6. CPU and sprite budget

- **CPU:** the frame budget is 59,736 cycles on NTSC and ~71,364 on PAL.
  - With scrolling, the worst case doubles the enemy work: 6 active enemies instead of 3, plus collisions against both rooms, a metatile row every 8–16 frames, and a room decode every 96+ frames.
  - The study measured the C costs of sccz80 hot paths (`docs/FINDINGS.md` §5, `docs/HOTPATHS.md`), but not yet a full AGNES frame on SMS. That measurement is milestone 4 of the plan below, the flick-screen port.
  - **Decision rule:** if 3 enemies plus the player plus bullets use more than ~45 % of the frame in the flick-screen build, the scroller needs the enemy hot paths (`enems_move` and its modules) in Z80 first.
- **Sprites:** both NES and SMS allow 8 sprites per line, and a 16-px metasprite uses 2 per line. With two half-rooms on screen, up to 6 enemies plus the player plus 4 bullets plus enemy shots plus the HUD can share lines. Flicker by rotating the sprite order each frame (the usual NES/SMS remedy) has to be part of the sprite writer. That is a small change in `oam_meta_spr` ordering, done in the engine rather than the HAL.

## 7. What changes in the engine (template files)

| Area | Files | Change |
|---|---|---|
| Room window, map decode, persistence | `engine/printer.h` (`draw_scr`), `mapmods/map_renderer_*.h`, `engine/breakable.h`, `engine/tile_chac_chac.h` | Two-room buffers; row streaming instead of full-screen draws; RAM persistence |
| Collision | `general_sms.asm`, `mapmods/map_detectors.h`, `playermods/process_tile.h` | Room-aware probes |
| Player | `engine/player.h`, `mainloop/flickscreen.h` | Room wrap without redraw; camera follow |
| Enemies | `engine/enengine.h`, `enemmods/*` | Slot banks by parity; room-relative render; chasers convert the player's y |
| Shots | `playermods/bullets.h`, `engine/cocos.h` | Room index; cross-room hit tests |
| Hotspots, scripting | `engine/hotspots.h`, `mainloop/hotspots.h`, `playermods/scripting.h`, `mainloop/scripting.h` | Two live hotspots; separate "room loaded" and "player entered" events |
| HUD | `my/extra_hud_update.h`, the game frame | Sprite HUD |
| Overlays | `engine/textbox.h`, `mainloop/pause.h`, `mainloop/shaker.h` | Freeze the camera, or draw with sprites |

All of these become compile-time options (`MAP_SCROLL_VERTICAL`) so the flick-screen engine is unchanged for the other games.

## 8. Effort and order

1. **First, the flick-screen Helmet on SMS** (the current plan). It gives the playable baseline and the frame-time measurement §6 needs.
2. **Scroller prototype:** the camera, the ring name table, the two-room map window and room-aware collision, with the player only and no enemies. This proves the scrolling and the collision at the boundary.
3. Enemy slot banks, room-relative rendering, chasers, bullets and shots.
4. Hotspots, scripting events, persistence.
5. HUD (option A) and sprite flicker rotation.
6. Level design pass: Helmet's rooms were designed as separate screens. A continuous view changes how enemies appear and how fair some placements are, so the maps probably need small edits.

**Rough size:** steps 2–5 are on the order of the whole flick-screen port. Most of it is engine plumbing rather than new algorithms.

**Horizontal or 2D scrolling** (maps wider than one screen) isn't needed for Helmet. It would be a later, larger step: column streaming, up to 4 rooms visible, and 4× the enemy banks.
