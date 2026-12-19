# The API: `neslib_sms` and the engine

Everything you can call from your code, in `dev/my/`, in `game.c` or in a file of your own. To know **where** to write it, see [the hooks](./hooks.md), which also has the list of variables. If it's your first time, you'd better start with [chapter 9](./tutorial-ch09.md).

There are two layers:

* **`neslib_sms`** talks to the console: sprites, colours, sound, pads. It works without the engine too. It's in `neslib_sms/include/neslib_sms.h`.
* **The engine** talks about gaems: tiles, enemies, text boxes. It's in `agnes/engine/`, with the delicate parts in assembly, in `sms_runtime/`.

* [Three things before you start](#three-things-before-you-start)
* [Sprites](#sprites)
* [Colours](#colours)
* [Sound](#sound)
* [Pads](#pads)
* [Time and chance](#time-and-chance)
* [Writing and drawing on the background](#writing-and-drawing-on-the-background)
* [Raw VRAM](#raw-vram)
* [Resources and banks](#resources-and-banks)
* [Turning the screen on and off](#turning-the-screen-on-and-off)
* [Scrolling and screen effects](#scrolling-and-screen-effects)
* [The map](#the-map)
* [Bumps](#bumps)
* [The player](#the-player)
* [The enemies](#the-enemies)
* [Bullets](#bullets)
* [HUD, boxes and screens](#hud-boxes-and-screens)
* [Macros](#macros)
* [If you come from the NES](#if-you-come-from-the-nes)

## Three things before you start

### 1. There are two ways to pass data

`neslib_sms` functions take parameters, like any C function:

```c
pal_col (4, 0x3f);
```

Many of the engine's don't. They read and write **global variables**, because that's much faster on a Z80. First you fill them in and then you call:

```c
_x = 4; _y = 3; _t = 1; map_set ();
```

In the tables, when a function has variables in front, set them yourself first. And careful: most functions **wreck** them. If you are calling twice, fill them in twice.

### 2. A lit screen is the boss

While the console is drawing, you can't just write to VRAM as you please, or you get scribbles. So there are two worlds:

| | With the screen **off** | With the screen **on** |
|---|---|---|
| When | `pres.h`, `game.c`, between levels | During the gaem |
| Texts | `pr_str`, `cls` | `pr_ul_str`, `p_t`, `ul_putc` |
| Tiles | `draw_tile` | `map_set`, `update_list_tile` |
| VRAM | `vram_write`, `lib_vram`… | `vram_job`, or wait |

The ones on the right don't write: they **note down** what has to be written in the *update list*, and the console does it by itself on the next blank. 32 characters fit per frame, that is, 8 tiles. If you note down more, you step on memory that isn't yours.

### 3. Sprites work backwards

You don't "remove" a sprite. Each frame starts from scratch and you draw the ones you need. If you don't draw it in a frame, it isn't there.

## Sprites

| Function | What it does |
|---|---|
| `oam_index = oam_spr (x, y, tile, 0, oam_index);` | An 8×8 sprite. The fourth parameter does nothing: there's no flipping or palettes per sprite here |
| `oam_index = oam_meta_spr (x, y, oam_index, drawing);` | A whole drawing, the kind `smsgfx` makes |
| `oam_clear ();` | None |
| `oam_hide_rest (oam_index);` | "This far". Only the ones before it are shown. The gaem calls it every frame, but **in your own screens you have to call it yourself** |
| `oam_fix (oam_index);` | The ones drawn so far never flicker. The engine calls it after drawing the player |
| `oam_rotate (0);` | Turns off taking turns to flicker. With `1`, it's on. By default, on |
| `spr_stream (drawing);` | Brings a `STREAM` drawing to VRAM before drawing it. Chapter 15 |
| `scr_y (y)` | Turns the Y of a creature or the player into the one on screen: without scrolling it takes away the extra 16, and with scrolling it does the whole sum. Always use it for whatever is on the map |

`oam_index` is the sprite number times 4. It's a NES inheritance, and it doesn't matter as long as you always write `oam_index = …`.

Only **8 sprites per line** can be seen, and 64 in total. Beyond that they take turns, and flicker.

An item which bobs over Lala, in `extra_routines.h`:

```c
oam_index = oam_meta_spr (
	prx - 4, scr_y (pry - 32 + ((frame_counter >> 2) & 7)),
	oam_index,
	spr_hs [1]
);
```

## Colours

| Function | What it does |
|---|---|
| `pal_bg (palette);` `pal_spr (palette);` | The 16 background colours. The 16 sprite colours |
| `pal_all (palette);` | All 32 at once, the background's first |
| `pal_col (n, colour);` | One. 0 to 15, background. 16 to 31, sprites |
| `pal_clear ();` | All black |
| `pal_bright (n);` | Brightness: 0 is black, 4 is normal and 8 is white |
| `fade_out ();` `fade_in ();` | Fades. `fade_delay` is how many frames per step |

A colour is `red + green × 4 + blue × 16`, each from 0 to 3. White, `0x3f`.

## Sound

| Function | What it does |
|---|---|
| `music_play (MUSIC_SOMETHING);` | Starts a song |
| `music_stop ();` | Silence |
| `music_pause (1);` | Pause. With `0`, it carries on |
| `sfx_play (SFX_SOMETHING, 0);` | An effect. The second number does nothing, but it has to be there |

Songs and effects are resources: their names come from `res.lst` and `config.h`. Chapter 8.

## Pads

In the engine, `pad_read ();` is already called every frame and leaves two variables:

* `pad0`: what's being pressed.
* `pad_this_frame`: what has **just** been pressed.

In your own screens, call it yourself before looking.

| Constant | Button |
|---|---|
| `PAD_A` | **Button 2**: jump |
| `PAD_B` | **Button 1**: action |
| `PAD_START` | The *Pause* button on the console |
| `PAD_UP`, `PAD_DOWN`, `PAD_LEFT`, `PAD_RIGHT` | The d-pad |
| `PAD_SELECT` | Doesn't exist. It's never on |

Check them with `&`:

```c
if (pad_this_frame & PAD_B) sfx_play (SFX_USE, 0);
```

The low level ones are `pad_poll (n)`, which reads pad 0 or 1, `pad_trigger (n)`, which reads it and gives you only what's new, and `pad_state (n)`, which repeats what the last read got. If you want a second player, it's `pad_poll (1)`.

## Time and chance

| Function | What it does |
|---|---|
| `ppu_waitnmi ();` | Waits for the next frame. Every loop of yours needs one inside |
| `delay (n);` | Waits n frames, with everything stopped |
| `ppu_system ()` | 0 if it's a 50 Hz console. The engine already keeps it in `ntsc` |
| `rand8 ()`, `rand16 ()` | A random number, from 0 to 255 or from 0 to 65535 |
| `set_rand (n);` | Sets the seed. The same seed always gives the same numbers |

For a number from 0 to 3, `rand8 () & 3`. With powers of two it's free. With `%` it's terribly slow.

## Writing and drawing on the background

Coordinates in **characters**: 32 wide by 24 high.

| Function | Screen | What it does |
|---|---|---|
| `cls ();` | Off | Clears everything |
| `_x, _y` `pr_str (text);` | Off | Writes. A `%` is a line break |
| `_x, _y, _t` `draw_tile ();` | Off | A 16×16 tile |
| `_x, _y` `gp_gen = text; pr_ul_str ();` | On | Writes. Waits for two frames. Needs `ENABLE_UL_PRINTER` |
| `_x, _y, _n` `p_t ();` | On | A two digit number, from 0 to 99 |
| `_x, _y, _t` `update_list_tile ();` | On | A 16×16 tile, **without touching the map** |
| `gp_addr, _n` `ul_putc ();` | On | One character. Leaves `gp_addr` at the next one |
| `clear_update_list ();` | | Forgets what was noted down |

If the compiler warns you with a `Converting type: char *`, it's fine. To keep it quiet, write the text like this: `pr_str ((unsigned char *) "HELLO");`.

The font has capitals, digits and symbols: ASCII codes 32 to 95. For `ul_putc`, a letter's number is its code minus 32, and you get the address with `NT_ADDR`:

```c
gp_addr = NT_ADDR (2, 22);
_n = 'L' - 32; ul_putc ();
_n = 'A' - 32; ul_putc ();
```

If the font doesn't start at tile 0, but at 256, set `ul_attr = 1`. That's what Cheril and Espitene do.

All of this writes **on the background**, that is, over the map. It stays there until you erase it, and with scrolling it goes for a walk with the map. That's why the HUD is made of sprites.

## Raw VRAM

With the screen off:

| Function | What it does |
|---|---|
| `vram_write (source, addr, n);` | Copies n bytes to VRAM |
| `vram_read (dest, addr, n);` | And the other way |
| `vram_adr (addr);` | Picks an address, for the next two |
| `vram_put (n);` | Writes a byte, and moves on |
| `vram_fill (value, n);` | Writes the same thing n times |
| `unrle_vram (data, addr);` | Unpacks an RLE |

With the screen on, and during the gaem:

| Function | What it does |
|---|---|
| `vram_job (addr, source, tiles);` | Copies tiles on the next blank. Up to 4 jobs per frame. The data has to still be there by then: when `hal_job_n` goes back to 0, it's done |

The VRAM map:

| Address | What's there |
|---|---|
| `0x0000` | Tiles 0 to 255. In the template, the background |
| `0x2000` | Tiles 256 to 447. In the template, the sprites |
| `0x3800` | The screen's layout, 2 bytes per character. `NT_ADDR (x, y)` gives you the address |
| `0x3f00` | The sprite table. Don't touch it |

Each tile is 32 bytes. Tile n is at `n * 32`.

If you want sprites to use the first 256 tiles and the background the rest, it's `spr_tiles_at (0);` at startup, and `BGBASE 256` in the `smsgfx` script. Cheril and Espitene do it because they have lots of sprites.

A puddle animated by changing its tiles, twice a second and without touching the map:

```c
// water_tiles: 2 drawings of 4 tiles, in an .h. They go to tile 200
if (ticker == 0 || ticker == 25)
	vram_job (200 * 32, water_tiles + (ticker ? 128 : 0), 4);
```

## Resources and banks

A resource is a line in `res.lst`. Its number is `LIB_` and its name in capitals. [Chapter 14](./tutorial-ch14.md).

| Function | What it does |
|---|---|
| `lib_vram (LIB_X, addr);` | The whole resource to VRAM. With the screen off |
| `lib_unrle_vram (LIB_X, addr);` | The same, unpacking it |
| `lib_copy (LIB_X, dest);` | The whole resource to RAM |
| `bank_copy (bank, source, dest, n);` | n bytes from a bank to RAM |
| `lib_size (LIB_X)`, `lib_bank (LIB_X)`, `lib_addr (LIB_X)` | How big it is, which bank it's in, and at which address |
| `lib_map (LIB_X)` | Puts its bank in the window and gives you a pointer |
| `bankswitch (bank);` | Puts a bank in the window |

The first four leave the window as it was, and can be used from `BANKED` code. **`lib_map` and `bankswitch` can't.**

If the resource is known when compiling, there are constants: `LIB_X_BANK`, `LIB_X_ADDR` and `LIB_X_SIZE`.

Reading the third byte of a table which is in a bank:

```c
bank_copy (LIB_TABLE_BANK, (const unsigned char *) LIB_TABLE_ADDR + 2, &rda, 1);
```

To send code to bank 2:

```c
#include "engine/bank_code.h"
void my_screen (void) BANKED {
	cls ();
}
#include "engine/bank_fixed.h"
```

## Turning the screen on and off

| Function | What it does |
|---|---|
| `ppu_off ();` | Turns it off. Music goes on |
| `ppu_on_all ();` | Turns it on |
| `ppu_on_bg ();` `ppu_on_spr ();` | On the Master System, background and sprites go together: they do the same as `ppu_on_all` |

## Scrolling and screen effects

| Function | What it does |
|---|---|
| `scroll (x, y);` | Shifts the whole screen. During the gaem the engine uses it. It's yours in `pres.h` |
| `hal_split (line, x);` | From that line down, a different shift. `0` turns it off. [Chapter 15](./tutorial-ch15.md#trick-5-splitting-the-screen) |
| `hal_left_mask (1);` | Covers the leftmost 8 pixels |
| `hal_backdrop (n);` | The screen border uses sprite colour n |

## The map

Coordinates in **tiles**: from 0 to 15 and from 0 to 11.

| | |
|---|---|
| `QTILE (x, y)` | Which tile is there |
| `ATTR (x, y)` | Which behaviour |
| `_x, _y, _t` `map_set ();` | Changes a tile: the drawing, the map and the behaviour. Don't do more than two per frame |
| `_x, _y` `breakable_break ();` | Hits the block, as if you had shot it. Needs `ENABLE_BREAKABLE` |
| `draw_scr ();` | Draws the whole screen again. With the screen off |

Changes made with `map_set` last **until you leave the screen**. For a door to still be open when you come back, note down in a variable that you opened it, and open it again in `map_renderer_customization.h`:

```c
// The door in room 7, at (12, 4), if it's already open
if (n_pant == 7 && door_open) map_buff [COORDS (12, 4)] = 0;
```

## Bumps

| | |
|---|---|
| `collide ()` | Are the player and the 16×16 box at `_en_x`, `_en_y` touching? |
| `collide_in (x, y, ex, ey)` | Is the point inside the 16×16 box which starts at (ex, ey)? |
| `cx1, cy1, cx2, cy2` `cm_two_points ();` | Leaves the behaviour of two squares in `at1` and `at2`. Here Y has **one extra row**: it's `pry >> 4`, with nothing subtracted |
| `distance ()` | Distance from the player to the point `rdx`, `rdy`. Rough, but fast. It's only there if there are cocos or ghosts which chase you |
| `IF_PLAYER_TOUCHES (x, y)` | A ready-made `if`: the player is touching tile (x, y) |

```c
IF_PLAYER_TOUCHES (4, 10) {
	sfx_play (SFX_USE, 0);
}
```

**About the 16 pixels.** Y for the player and the enemies is 16 in the top row. For tiles, 0. So `row = (pry - 16) >> 4`. And when drawing, `scr_y (pry)`, which takes them away. To draw something in map row f, `scr_y ((f << 4) + 16)`.

## The player

| | |
|---|---|
| `jump_start ();` | Jumps. Only in side view |
| `pkill = 1;` | Dies, with everything that means in your `config.h` |
| `player_stop ();` | Stops dead: speed to zero |
| `player_to_pixels ();` | Works out `prx`, `pry` from `px`, `py` |
| `player_render ();` | Draws it. Only if you make a loop of your own |

To put it somewhere else you have to change both pairs:

```c
prx = 32; pry = 64;
px = prx << FIXBITS; py = pry << FIXBITS;
player_stop ();
```

And to teleport it to another screen, `n_pant = 12;` as well.

## The enemies

There are three per screen, 0 to 2. With scrolling, six, as there are two rooms loaded.

| | |
|---|---|
| `EN_T (n)` | Type. At 0, there's none |
| `EN_X (n)`, `EN_Y (n)` | Position |
| `EN_X1 (n)`, `EN_Y1 (n)`, `EN_X2 (n)`, `EN_Y2 (n)` | Its stroll |
| `EN_MX (n)`, `EN_MY (n)` | Speed |
| `EN_CT (n)`, `EN_STATE (n)`, `EN_FACING (n)`, `EN_S (n)` | Counter, state, which way it's facing (0 right, 4 left) and its first drawing |
| `en_life [n]` | Life. It only counts with `NEEDS_LIFE_GAUGE_LOGIC` |
| `en_flags [n]` | If it isn't 0, it's dead or up to something odd |
| `en_cttouched [n]` | Frames of explosion left |

**Inside** a hook in the enemy loop (`enems_custom.h`, `on_player_hit.h`, `on_enems_killed.h`), the current enemy is in `_en_t`, `_en_x`, `_en_y`… and its number in `gpit`. Change those, because when it's done they are copied over the others. **Outside**, use the macros.

| | |
|---|---|
| `enems_hit ();` | Hits the current enemy. Only inside the loop, and only if enemies can die |
| `enems_load ();` | Loads the screen's enemies again |

Counting the creatures left in the screen:

```c
rda = 0;
for (gpit = 0; gpit < 3; ++ gpit) if (EN_T (gpit) && en_flags [gpit] == 0) ++ rda;
```

## Bullets

| | |
|---|---|
| `fire_bullet ();` | Lala shoots, the way she's facing. Needs `PLAYER_CAN_FIRE` |
| `rdx, rdy` `cocos_shoot_aimed ();` | An enemy bullet from there, towards Lala |
| `rdx, rdy, rda` `cocos_shoot_linear ();` | An enemy bullet in a straight line. `rda`: 0 left, 1 up, 2 right, 3 down |

The last two are only there if some enemy uses them, like turrets or monococos. If you want bullets of your own and have none of those, turn on `ENABLE_COCOS` in `config.h`, and also `COCOS_ENABLE_AIMED` or `COCOS_ENABLE_LINEAR`, depending on which one you use. The last two aren't in the template: add them. It's fine to ask for too many: if there's no room, it doesn't come out.

A rain of balls in room 3, one per second:

```c
if (n_pant == 3 && ticker == 0) {
	rdx = rand8 () & 0xf0; rdy = 16; rda = 3;
	cocos_shoot_linear ();
}
```

## HUD, boxes and screens

| | |
|---|---|
| `hud_show (icon, n);` | Shows an icon and a number from 0 to 99 for a while. Icons are `HUD_TILE_LIFE`, `HUD_TILE_KEYS`, `HUD_TILE_OBJECTS`, `HUD_TILE_AMMO` or any tile you like |
| `gp_gen = text; textbox_do ();` | A box. It stops the gaem until a button is pressed. Needs `ENABLE_TEXT_BOX`. With portraits, `rdd` is which one |
| `textbox_dialogue_do (a, b);` | Sentences a to b from `dialogues.h`. Needs `TEXT_BOX_DIALOGUES` |
| `pres (PRES_SOMETHING);` | Your screens. Chapter 7 |
| `draw_game_frame ();` | Gets the screen ready when the level starts. It's in `my/game_frame.h` |

## Macros

| | |
|---|---|
| `COORDS (x, y)` | A square's index in `map_buff` and `map_attr` |
| `ABS (n)`, `MIN (a, b)`, `MAX (a, b)` | The usual |
| `ADD_SIGN (a, v)` | `v` with the sign of `a`. If `a` is 0, 0 |
| `ADD_SIGN2 (a, b, v)` | `v` if a > b, `-v` if a < b, 0 if they are equal. To go from `b` towards `a` |
| `DELTA (a, b)` | The distance between two unsigned numbers |
| `ROUGHLY_EQUAL (a, b, n)` | Are they alike, within n? |
| `saturate (v, max)` | Clips v between `-max` and `max`. This one is a function |
| `FIXBITS` | 6. Fine positions are in 64ths of a pixel |
| `NT_ADDR (x, y)` | Address of a character on screen |
| `memfill (where, value, n);` | Fills memory. Also a function |

## If you come from the NES

If you already know **neslib** or **AGNES** on the NES, this is what changes:

* **Colours** are `0bBBGGRR`. No `0x0f`.
* **VRAM addresses** are different: the screen is at `0x3800`, and each character is **2 bytes**. Use `NT_ADDR`.
* **There's no attribute table.** Each character carries its own.
* **Sprites can't be flipped.** You need the drawings for both sides, and `smsgfx` makes them.
* **Metasprites** are 3 bytes per piece, with no attribute, and end with `0x80`.
* **The *update list*** uses 4 bytes per character.
* `vram_inc`, `bank_bg`, `bank_spr`, `oam_size` and `split` exist and do nothing.
* **There's no *Select*.** *Start* is the *Pause* button, which is on the console and not on the pad.
* **There's no zero page**, and you won't miss it.

[Index](./README.md) · [The hooks](./hooks.md) · [`config.h`](./config.md) · [The tools](./tools.md)
