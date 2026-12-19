# The `my/` hooks

Reference for the 31 files in `dev/my/`. To learn how to use them, go to [chapter 9](./tutorial-ch09.md) instead.

Unless we say otherwise, they are **pieces of code which are pasted inside an engine function**: write them with no function around them.

## Before you start

| File | What it is |
|---|---|
| `extra_vars.h` | Declare your variables here. It's outside any function |
| `extra_modules.h` | Write your functions here, or include your files. It's outside any function, before the player and the enemies |
| `extra_inits.h` | When each level starts, with the screen off and everything in the engine already initialised |
| `interactives_setup.h` | When each level starts, right after. To set the `flags` for the interactives. Needs `ENABLE_INTERACTIVES` |

## Every frame, in this order

Those marked with **P** also run while the gaem is paused. On 60 Hz consoles, those run 60 times per second, and the rest 50.

| File | | What you have at hand |
|---|---|---|
| `extra_hud_update.h` | P | The HUD has just been drawn. Draw with `oam_spr` and `oam_meta_spr`, and always store the result in `oam_index` |
| `player_kill_custom.h` | P | Only if `pkill`, and with `KILL_PLAYER_CUSTOM`. It replaces normal death **completely**: you have to set `pkill = 0`, take life away, and decide whether `game_over = 1` |
| `custom_flickscreen.h` | P | Before checking whether the screen changes. With `flick_override = 1` the engine doesn't change it, and it's up to you |
| `effects.h` | P | Right before waiting for the blank. The place for palette cycles (`pal_col`), flashes (`pal_bright`) and splitting the screen (`hal_split`) |
| `player_frame_selector.h` | | When the player has finished moving. It has to leave an index into `spr_player` in `psprid` |
| `player_move_custom.h` | | The player has moved (`prx`, `pry`) and hasn't been drawn yet |
| `extra_checks.h` | | Before checking whether you win. With `WIN_LEVEL_CUSTOM`, set `win_level` here |
| `extra_routines.h` | | The last thing in the frame, with everything moved and drawn. For your own sprites |

## When the screen changes

| File | When |
|---|---|
| `map_renderer_customization.h` | The map is in `map_buff` (192 tiles) and **hasn't been drawn yet**. Change whatever you like. Needs `MAP_RENDERER_COMPLEX` |
| `on_entering_screen.h` | It's been drawn and loaded, but it's dark: the fade comes later. Don't show text boxes here, nobody would see them |

In scrolling builds, `map_renderer_customization.h` runs for **each room that comes into the window**, even if the player isn't in it. Check `n_pant`, which in there is the room being put together.

## When something happens

| File | When | Variables |
|---|---|---|
| `on_player_hit.h` | An enemy touches the player | `gpit` and `_en_*` are the enemy. `en_sg_2` to 0: the player gets away with it. `en_sg_1` to 1: the enemy takes a hit (if enemies can die) |
| `on_player_spike.h` | The player touches a tile that kills | `en_sg_2` to 0: gets away with it |
| `on_player_coco.h` | The player is hit by an enemy bullet | `en_sg_2` to 0: gets away with it |
| `enems_custom.h` | For each living enemy, before it moves | `gpit` and `_en_*` |
| `on_enems_killed.h` | An enemy has just died | `gpit`, `_en_t` |
| `extra_hotspots.h` | The player touches a hotspot of a type the engine doesn't know | Write a `case`. `rda` is the sound effect to play. With `rda` at 0, the hotspot isn't used up |
| `on_object_got.h` | The carried item changes | `pinv`, and `opinv` is the previous one. Needs `ENABLE_EASY_OBJECTS` or `ENABLE_ONLY_ONE_OBJECT` |
| `on_object_used.h` | An item is used in its place | `rda` the item, `rdb` the hotspot. Needs `ENABLE_EASY_OBJECTS` |
| `on_interactive.h` | The player touches an interactive | `rdc` says which. Needs `ENABLE_INTERACTIVES` |
| `on_tile_got.h` | A tile with behaviour 34 is picked up | `cx1`, `cy1`. Needs `ENABLE_TILE_GET` |
| `on_tile_break.h` | A block breaks | `_x`, `_y`. Don't change them. Needs `ENABLE_BREAKABLE` |
| `on_tile_pushed.h` | A box is pushed | From `x0`, `y0` to `x1`, `y1`. Needs `PLAYER_PUSH_BOXES` |
| `on_timer_tick.h` | A second goes by | `timer`, and `timer_zero` if it got to zero. Needs `ENABLE_TIMER` |
| `custom_center_detections.h` | Every frame | `at1` is the behaviour of the tile at the player's centre. Needs `CUSTOM_CENTER_DETECTIONS` |

## These are something else

| File | What it is |
|---|---|
| `pres.h` | The function `pres (which)`: title, level, ending. Chapter 7 |
| `game_frame.h` | The function `draw_game_frame ()`, which gets the screen ready when the level starts |
| `extern.h` | The function `do_extern_action (n)`, for scripting and for compiled enemies |
| `chac_chacs_config.h` | Not in the template. With `USE_CUSTOM_CHAC_CHAC`, the animation for your blades |

## The variables

### The player's

| Variable | What it is |
|---|---|
| `prx`, `pry` | Position in pixels. `pry` is 16 in the top row |
| `px`, `py` | The same in 64ths. If you move the player, change **both**: `prx = 100; px = prx << FIXBITS;` |
| `pvx`, `pvy` | Speed, in 64ths per frame. Negative to the left and upwards |
| `pfacing` | Which way it's facing: `CELL_FACING_RIGHT` or `CELL_FACING_LEFT` |
| `ppossee`, `pgotten` | Standing on the ground. Riding a platform |
| `pj` | Jumping |
| `plife`, `pobjs`, `pkeys`, `pammo`, `pkilled` | Life, items, keys, bullets and enemies taken out |
| `pflickering` | How many frames of invulnerability are left |
| `pinv` | Item being carried |
| `pkill` | Set it to 1 to kill the player |
| `vertical_engine_type` | `ENGINE_TYPE_JUMP`, `ENGINE_TYPE_JET_PAC`, `ENGINE_TYPE_SWIM` or `ENGINE_TYPE_AUTO_JUMP`. The one you set has to be on in `config.h` |

### The gaem's

| Variable | What it is |
|---|---|
| `n_pant`, `on_pant` | Current screen, and the one in the previous frame. Change `n_pant` to teleport |
| `level` | Level, from 0 |
| `win_level`, `game_over`, `level_reset` | To 1: win (with `WIN_LEVEL_CUSTOM`), lose, or start the level again |
| `pad0`, `pad_this_frame` | What's being pressed, and what has just been pressed |
| `a_button`, `b_button` | Button 2 (jump) or button 1 (action) has just been pressed |
| `frame_counter`, `real_frame_counter` | Gaem frames (50 per second) and console frames (50 or 60) |
| `half_life` | Alternates 0 and 1 every frame |
| `paused`, `ntsc` | It's paused. It's a 60 Hz console |
| `timer`, `timer_on`, `timer_zero` | The clock |
| `flags []` | `MAX_FLAGS` variables for whatever you like, shared with scripting |

### The map's

| | |
|---|---|
| `map_buff [COORDS (x, y)]` | The tile in that square. `QTILE (x, y)` is the same, only shorter |
| `map_attr [COORDS (x, y)]` | Its behaviour. `ATTR (x, y)` is the same |
| `hrt`, `hrx`, `hry` | Type and position of the screen's hotspot. `hrt` at 0: there's none |
| `ht []`, `hact []` | Hotspot type in each screen, and whether it's still there |

Squares go from 0 to 15 and from 0 to 11.

### The current enemy's

In `enems_custom.h`, `on_player_hit.h` and `on_enems_killed.h`:

| Variable | What it is |
|---|---|
| `gpit` | Which one: 0, 1 or 2 (up to 5 with scrolling) |
| `_en_t` | Its type |
| `_en_x`, `_en_y` | Position |
| `_en_x1`, `_en_y1`, `_en_x2`, `_en_y2` | The limits of its stroll |
| `_en_mx`, `_en_my` | Speed, signed |
| `_en_ct`, `_en_state` | Counter and state. Each type uses them its own way |
| `en_status [gpit]` | For those on patrol, 1 is "go at half speed" |

From any other hook, look at the enemies with `EN_T (n)`, `EN_X (n)`, `EN_Y (n)`, `EN_MX (n)` and friends.

### Use and throw away

`rda`, `rdb`, `rdc`, `rdd`, `rdm`, `rdt`, `rdx`, `rdy` (0 to 255), `rds16` (signed, 16 bits) and the counters `gpit`, `gpjt`. The engine overwrites them all the time, so don't keep anything in them from one hook to another. And **don't touch `gpit`** in enemy hooks.

## The most used functions

| | |
|---|---|
| `_x = 4; _y = 3; _t = 1; map_set ();` | Changes a tile on screen: drawing, map and behaviour. In squares. One or two per frame |
| `oam_index = oam_spr (x, y, tile, 0, oam_index);` | Draws an 8×8 sprite |
| `oam_index = oam_meta_spr (x, y, oam_index, drawing);` | Draws a whole drawing. For something on the map, subtract 16 from Y |
| `sfx_play (SFX_SOMETHING, 0);` | A sound effect |
| `music_play (MUSIC_SOMETHING);` `music_stop ();` | Music |
| `hud_show (HUD_TILE_LIFE, 12);` | Shows an icon and a number in the HUD |
| `pal_col (colour, value);` | Changes a colour. 0 to 15, the background. 16 to 31, the sprites |
| `pal_bright (n);` | Brightness: from 0 (black) to 8 (white). 4 is normal |
| `rand8 ()` | A random number, from 0 to 255 |
| `jump_start ();` | Makes the player jump |
| `collide_in (x, y, ex, ey)` | Is the point inside the 16×16 box which starts at `ex`, `ey`? |
| `gp_gen = text; textbox_do ();` | A text box. Chapter 7 |
| `delay (n);` | Stops everything for `n` frames |

All the functions are in [the API](./api.md).

[Index](./README.md)
