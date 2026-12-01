# Art guide: Sgt. Helmet "Edición Definitiva" (SMS)

What the 8-level version needs. Anything not drawn yet is filled with **placeholders**, so the game always builds:

- auto-converted CPC graphics, snapped to SMS colours;
- or tiles from the current SMS set, where a fitting one exists.

Replace them at your own pace. Any SMS colour works: `smsgfx` builds the palettes from what is used, and tells you if the background goes over 16 colours.

The reference images are in `gfx/reference/`:

| File | What |
|---|---|
| `cpc_tiles_numbered.png` | The CPC tileset with its tile numbers (mode-0 pixels widened to 2×) |
| `cpc_sprites_numbered.png` | The CPC sprite set with cell numbers |
| `cpc_tiles_sms.png`, `cpc_sprites_sms.png` | The same, snapped to SMS colours (the placeholders come from here) |
| `sms_tiles_current_numbered.png` | Your current SMS tileset (`gfx/ts.png`) with numbers |

## 1. Background tiles: `gfx/ts_def.png` (256×48, 48 metatiles of 16×16)

The numbering is the CPC one, because the mission code, the decorations and the map data all use CPC tile numbers. Tiles 0–15 are the CPC map tiles; the rest are decorations and special tiles that the code draws. The maps are stored unpacked now, so any tile (0–47) can also be painted in the maps: the free ones below are a good place for details and shadows.

| Tile | What it is | Used for | Now in `ts_def.png` |
|---|---|---|---|
| 0–15 | Map tiles (same numbers as your current set) | All maps | Your tiles 0–15 |
| 1 | Also the broken-fence tile | Shot fences (`BREAKABLE_WALLS_BROKEN 1`) | Your tile 1 |
| 13 | Box | Level 1 ("GET'EM SAFE"): every tile 13 becomes a hostage (tile 21) | Your tile 13 |
| 14 | Pushable boulder | Pushed with fire + direction | Your tile 14 |
| 15 | Lock | Opened with a keycard | Your tile 15 |
| 16–20 | Hotspot items on CPC | **Not needed:** on the SMS the items are sprites | CPC placeholders (unused) |
| 17 | Planted bomb | Drawn 5 times on the computer when the bombs are set (room 0) | CPC placeholder |
| 21 | Hostage | Level 1; picked up by walking into it | CPC placeholder |
| 30 | Alternative grass | Randomly replaces some tile-0 grass when a room is drawn | Your tile 24 (grass variant) |
| 31 | Rubble | Not referenced by the CPC code; spare | CPC placeholder |
| 32–35, 36–39 | The evil computer: tiles 32, 33, 34 (top row) and 36, 37, 38 (bottom row) form a 3×2 block | Room 0 in the classic levels | CPC placeholder |
| 40–41 | The motorbike (2 tiles side by side) | Room 21 (levels 2 and 5) and room 5 (level 7) | Your tiles 22–23 (2013 bike) |
| 22–29, 42–47 | Free: can be painted in the maps (details, shadows) | — | CPC leftovers / empty |

Tiles 16–23 of your current set (TV, building, tables) aren't referenced by the 8-level game, so they aren't in `ts_def.png`. Tell me if any should be used as decorations.

## 2. Sprites: `gfx/sprites.png` (unchanged layout) plus one new row

Your current sheet already covers the player (3 frames × 4 directions), enemies 1–4 (2 frames each) and the 4 hotspot items. The 8-level game needs:

| Sprite | Frames | Used for | Now |
|---|---|---|---|
| Ghost (fanty) | 2 (16×16) | Levels 5 and 6: flying enemy, 10 shots to kill, drops a keycard | CPC placeholder (CPC cells 16–17), at `sprites.png` row 3, cells 0–1 |
| Explosion | 1 | Enemy killed | R1.0 tester (`gfx/extras.png`) |
| Bullet | 1 (8×8) | Player shots | R1.0 tester (`gfx/extras.png`) |

On the CPC, enemies 1 and 2 (the horizontal and vertical "worms") are the electric rays. Pushing a boulder into a ray kills it. If you redraw them, they should still read as rays or fences.

## 3. HUD icons: `gfx/hud.png` (8×8 each, sprite palette)

Order: heart (life), ammo, bomb (objects), keycard, `=`, then digits 0–9. These are my temporary drawings plus the font's digits.

- **New for the 8-level game:** a hostage icon, shown instead of the bomb in level 1 (the counter counts hostages). It would go after digit 9. Placeholder: the bomb icon.

## 4. Screens (256×192)

| Screen | Was on CPC | Now |
|---|---|---|
| Title | `cpc/gfx/title.png` | Text |
| Level intro (level name + briefing) | Text on the game frame | Text (planned layout: centred name, briefing below) |
| Game over / continue ("CONTINUE?") | Text | Text |
| Ending | `cpc/gfx/ending.png` | Text |

Any of these can become a picture: a 256×192 image converts with `smsgfx` into tiles plus a name table. It has to fit the remaining tile space: about 250 tiles after the game's own.

## 5. Palettes (night, dusk, night 2)

Generated automatically from the CPC palette swaps, as `gfx/pal_<name>.png` remap tables. Each is 2 rows: row 1 holds the base colours, and row 2 what each becomes. Edit them like any image. They tint background and sprites alike, as on the CPC.
