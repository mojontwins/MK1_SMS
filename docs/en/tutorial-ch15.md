# Chapter 15: Grown-up stuff

## We made it

If you've followed the whole tutorial, you know how to make a gaem. This chapter is dessert.

**Espitene**, in `games/03_espitene`, is a pink hedgehog who runs, rolls, loses rings and faces his ugly twin. It's 18 levels in a 256 KB cartridge, and it's made with **the same engine as Lala**. The engine knows nothing about rings, or electricity, or water. All of that lives in `dev/my/`.

![Espitene](./img/15_espitene.png)

We are going to steal five tricks from it. The first three go in the **park** from chapter 10, with everything on. The fourth, in the **ruins** from 14. If you have them at hand, all the better.

## Trick 1: rings

In hedgehog gaems, if you get hit while carrying rings, you lose the rings. If you carry none, you lose a life. It's a brilliant idea, because you feel safe with just a single ring.

In the park, Lala picks up **candy** and, apart from a life every ten, it's no use. Well, now it is. The `on_player_hit.h` hook runs when a creature has touched you, **before** the engine hurts you, and `en_sg_2` says whether it's about to. If we set it to 0, we get away with it:

```c
// With candy it doesn't hurt: you lose all of it and that's that
if (en_sg_2 && candy) {
	candy = 0;
	pflickering = 100;
	sfx_play (SFX_PHIT, 0);
	en_sg_2 = 0;
}
```

`pflickering` is how many frames you spend flickering, during which you can't be hit again. Without that, the same creature would hit you again on the next frame, now with no candy.

Spikes go through `on_player_spike.h` and bullets through `on_player_coco.h`. They work the same, but there you don't need to check `en_sg_2`.

Espitene does exactly this, and on top of that the ring **flies off**, bounces on the floor, and you can pick it up again. That's a hundred lines, in `my/ring.h`, and it's explained step by step in its [`README_NES.md`](../../games/03_espitene/README_NES.md). When you want to learn how to make an object of your own that moves by itself, start there.

## Trick 2: a boss

A boss is a creature which performs **a choreography**. Espitene's follow a script, and we write it in a text file:

```
BEGIN bigghost
	:AGAIN
	SPEED 1
	LEFT 4
	FIRE
	RIGHT 4
	FIRE
	IDLE 1
	SPEED 4
	DOWN 5
	SPEED 1
	IDLE 2
	UP 5
	RETURN AGAIN
END
```

It reads by itself. It goes left, shoots, comes back, shoots, thinks about it, **drops like a stone**, stays on the ground for a while and goes up. And again.

| Command | What it does |
|---|---|
| `LEFT n`, `RIGHT n`, `UP n`, `DOWN n` | Moves n tiles, from 1 to 7. For more, two in a row |
| `UP LEFT n`, `DOWN RIGHT n`… | Diagonally |
| `SPEED n` | How fast from now on, in pixels per frame: 1, 2, 4 or 8 |
| `IDLE n` | Stops for n half seconds, from 1 to 7 |
| `FIRE` | Shoots at Lala |
| `EXTERN n` | Calls your function `do_extern_action (n)`, in `my/extern.h`. For whatever you come up with |
| `:NAME` and `RETURN NAME` | Goes back to that mark. Every script has to end with a `RETURN` |

Bosses don't look at the map. They go through walls as they please, so the sums are up to you: whatever goes down must come up.

### The drawing, and a problem

Our boss is the **Fantasmón** (*big fat ghost*): the ghost from the park, but blown up to 32×32.

![The Fantasmón](./img/15_jefe.png)

Copy `jefe.png` (*jefe* is *boss*) from [`docs/es/ejemplos/cap15`](../es/ejemplos/cap15) to `gfx/` and add it to `gfx/gfx.spt`, before the HUD part:

```
OPEN jefe.png
SPRITES ssje, 0, 0, 4, 4, 2, 1, -8, -16
```

The cells are 4×4 characters. The `-8, -16` makes the drawing stick out of the 16×16 box, which is what bumps into things: 8 pixels on each side and 16 above.

Build and see what `smsgfx` says:

```
Warning: 203 sprite tiles: only 192 fit from tile 256 (the rest would be written over the screen)
```

It doesn't fit. Sprites have 192 tiles of VRAM and we are at 203. Time for trick 3.

## Trick 3: streaming the main character

Lala has 3 drawings, and their mirrored versions, so 6. That's 36 tiles taken all the time, and at any given moment you only see **one** of the six. What a waste!

The solution is to set aside room **for just one drawing**, 6 tiles, and copy the right one there each time it changes. Cheril has 22 poses and takes 6 tiles in VRAM. Espitene, the same.

In `gfx.spt`, add `STREAM` to Lala's line:

```
SPRITES sspl, 0, 0, 2, 3, 3, 1, -4, -8 FLIPPED STREAM
```

and before `OUTPUT`, where to store the drawings:

```
STREAMOUT ../dev/assets/spr_stream.bin
```

They go to a bank, so in `res.lst`:

```
spr_stream  assets/spr_stream.bin
```

And in `config.h` we tell the engine:

```c
#define SPR_STREAM_RES		LIB_SPR_STREAM
#define SPR_STREAM_BUF		192
#define SPR_STREAM_VRAM		0x2000
```

`SPR_STREAM_BUF` is what the drawing takes: 6 tiles of 32 bytes, 192. If your main character is 2×2, it's 128. `SPR_STREAM_VRAM` is where the sprites start, which is `0x2000` in the template.

Build again: 175 tiles. It fits, and you don't have to change a single line of code.

### Introducing the boss

A line in `build.bat`, before the *librarian* part, to convert the script. Save the script in `dev/assets/guiones.spt` (*guiones* is *scripts*):

```
%T%\pencompiler.exe assets\guiones.spt assets\compiled_enems.h || exit /b 1
```

In `build.sh`:

```
"$T/pencompiler" assets/guiones.spt assets/compiled_enems.h
```

Its cells, at the end of `spr_enems0`, in `metasprites.h`. There are eight: walking, walking, still, still, and the same to the left. As it has no mirrored versions, it's always the same ones. Add a comma to the line above if it doesn't have one:

```c
	ssje_00, ssje_01, ssje_00, ssje_01, ssje_00, ssje_01, ssje_00, ssje_01		// 56: the boss
```

In `config.h`:

```c
#define ENABLE_COMPILED_ENEMS
#define COMPILED_ENEMS_SHOOT
#define COMPILED_ENEMS_BASE_SPRID		56
#define WIN_LEVEL_CUSTOM
```

And now place it. In Aportador, in room 3, remove the two creatures which are there and put one of type **14** (in hexadecimal, which is 20) on tile (10, 5). The attribute is **which script** it follows, and the first is 0.

The creatures in the park fall with a single shot. Not this one. To save time, the engine doesn't even keep track of creatures' life if they all fall at the first hit, so you have to ask for it, in `config.h`:

```c
#define NEEDS_LIFE_GAUGE_LOGIC
```

And now, the boss's eight hits. In `on_entering_screen.h`:

```c
// The boss is the first creature in its screen
if (EN_T (0) == 20) en_life [0] = 8;
```

And in `on_enems_killed.h`, the ending:

```c
if (_en_t == 20) win_level = 1;
```

![The fight](./img/15_combate.png)

Lala's bullets fly close to the ground, so you only hit it when it comes down. That's a boss: it hits you from where you can't reach, and every now and then it makes a mistake.

## Trick 4: colours that move

The lava in the ruins is still. It's scary, but not very. We could animate it by redrawing tiles, but there's something much cheaper: **moving the colours** around. The lava has three oranges. If every so often the first becomes the second, the second the third and the third the first, the lava flows. It costs three bytes each time.

You need to know **which palette slots** the three are in. `BGEFFECT` puts them right after the ones in `BGPAL`, in the order you say. In `gfx/ts1.spt`, under `BGPAL`:

```
BGEFFECT 255,163,71  231,95,19  170,85,85
```

`BGPAL` takes 0 to 3, so these are 4, 5 and 6. Now, in `dev/my/extra_vars.h`:

```c
unsigned char lava [3];
```

`extra_inits.h`:

```c
lava [0] = c_pal_bg [4]; lava [1] = c_pal_bg [5]; lava [2] = c_pal_bg [6];
```

and `effects.h`, which runs at the end of each frame:

```c
if (level == 1 && (real_frame_counter & 7) == 0) {
	rda = lava [2]; lava [2] = lava [1]; lava [1] = lava [0]; lava [0] = rda;
	pal_col (4, lava [0]);
	pal_col (5, lava [1]);
	pal_col (6, lava [2]);
}
```

One change every 8 frames. With `& 3` it boils, and with `& 15` it's mashed potatoes.

![The lava, at three moments](./img/15_lava.png)

Espitene uses it for the water, the waterfalls and the lights. And in the last world, for the **lightning**: it changes one colour a moment before, as a warning, and then makes the whole palette flicker.

Careful with shared colours. If the lava uses the same orange as a pot, the pot will flow too. That's why it's best that nobody else uses the colours in the effect.

## Trick 5: splitting the screen

In Espitene's fridge zone there's a strip of water at the bottom which slides while everything else is still. It's one call:

```c
hal_split (176, real_frame_counter);
```

It means "from line 176 down, the screen is shifted by whatever I tell you". It goes in `effects.h`, every frame, and one more pixel each frame. To turn it off, `hal_split (0, 0)`. Don't forget to turn it off when leaving that screen, or the floor will be running away in the whole gaem.

It only affects the background. Sprites on that strip don't move with it. And it doesn't go well with vertical scrolling, because the strip is on the screen, not on the map.

## At a glance: where everything is in Espitene

| I want to know how… | Look in `games/03_espitene/dev/` |
|---|---|
| The ring bounces | `my/ring.h` |
| Bridges fall to pieces | `my/bridge.h` and `my/on_tile_break.h` |
| You go slowly underwater and have to breathe | `my/espi_routines.h`, the `underwater` part |
| There are switches which open the way | `my/extra_hotspots.h`, the `TOGGLE` ones |
| Lightning warns you before it strikes | `my/espi_routines.h` and `my/effects.h`, `elec_state` |
| The dead one jumps and falls off the screen | `my/player_kill_custom.h` and `my/player_move_custom.h`, `pdying` |
| Bosses drop bouncing bombs | `my/extern.h`, with `EXTERN` in `script/enembehs.spt` |
| The final boss works | `my/somari.h`, a state machine in a few lines |
| There are worlds and acts | `my/extra_vars.h`: `base_level`, `base_world` and `base_act` |
| You pick the zone, and there are cutscenes | `my/pres.h` |
| You run that fast, and roll | `config.h`: `PLAYER_VX_MAX`, `PLAYER_SPINS` and `PLAYER_JUMP_TYPE_MK2` |

The worlds and acts thing is funny. The engine only knows about levels, from 0 to 17. Three tables say which world and which act each one belongs to, and the hooks ask for `level_world` and `level_act`. In other words: the worlds are a lie. It works just the same.

## Down to business

### 1. The flying candy

When Lala loses her candy, have one jump out. Copy `ring.h` and its variables, and adapt it. It's the hardest exercise in the tutorial, and once you get it done you won't need any tutorials.

### 2. The second phase

The Fantasmón has 3 lives left and gets angry. Write another script, `angry`, and when `en_life [0]` gets to 3, swap it: `en_behptr [0] = en_behptrs [1];`. Remember to do it only once.

### 3. Stormy night

The castle had lightning in chapter 9. Have it warn you first, like Espitene's, by lowering the brightness with `pal_bright (3)` a little before the flash.

### 4. Yours

This one has no solution at the back of the book. Take the template, erase Lala, and make **your gaem**. A tiny one, an evening's worth. Then another. The first is always a mess. So is the second, but less.

## Summing up

* `on_player_hit.h` and `en_sg_2`: you decide whether it hurts.
* `pencompiler` and a script: bosses with a choreography.
* `STREAM`: a main character with lots of drawings and little VRAM.
* `BGEFFECT` and `pal_col`: animating without animating.
* `hal_split`: two scrolls on one screen.

## And that's it

It's over. We started by painting a brick and ended with a final boss.

From here on you have the references: [`config.h`](./config.md), [the hooks](./hooks.md), [the API](./api.md) and [the tools](./tools.md). And three whole gaems, with their guts in the open, to copy shamelessly. We do it all the time.

If you make something, show us. Especially if it's weird.

[← Chapter 14: Banks and memory](./tutorial-ch14.md) · [Index](./README.md)
