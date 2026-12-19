# Chapter 9: Hooks

## I'm in charge here

With `config.h` you choose from the things the engine already knows. But some day you'll want something to happen that we didn't think of. That's what **hooks** are for: some files, in `dev/my/`, which the engine runs at particular moments and which come **empty** for you to fill in.

Does it mean programming? Yes, a bit. Everything in this chapter is pieces of under ten lines. If you've never written C, read them as if they were English and copy along. You get it sooner than you'd think.

## How they work

A hook is not a function. It's a chunk of code which is **pasted** in the middle of the engine when it's compiled. You write the bare lines, with no function around them or anything. If you write this in `on_player_hit.h`:

```c
plife = 0;
```

then every time a creature hits you, you run out of life. That's it. That's a hook.

The point is knowing **when** each one runs. The engine does the same thing 50 times per second, always in this order:

![The order of the hooks in a frame](./img/09_cuadro.png)

The **yellow** ones happen every frame, always. The **green** ones, only if something happens: if there's a creature, if you take an item. (Except `player_frame_selector.h`, which goes every frame.) And the **pink** ones, when the screen changes.

The ones you'll use the most:

| Hook | When | What for |
|---|---|---|
| `extra_vars.h` | Never: it's where your variables are declared | Remembering things |
| `extra_inits.h` | When the level starts | Setting them to zero |
| `extra_checks.h` | Every frame | Checking things. It's the odds and ends drawer |
| `on_entering_screen.h` | On entering a screen | Getting something ready in it |
| `map_renderer_customization.h` | On entering, **before** it's drawn | Changing the map |
| `on_player_hit.h` | When a creature touches you | Deciding what happens |
| `extra_hotspots.h` | When you touch a hotspot | Inventing new items |
| `extra_hud_update.h` | Every frame, with the HUD | Drawing things on screen |

There are 31, and they are all in the [hook reference](./hooks.md).

## What you can touch

The engine keeps everything in variables, and you can see **all of them** from a hook. These will last you a long while:

| Variable | What it is |
|---|---|
| `n_pant` | The screen you are in |
| `prx`, `pry` | Where Lala is, in pixels |
| `plife`, `pobjs`, `pkeys` | Life, items and keys |
| `pkilled` | Creatures taken out, if they can be taken out |
| `pad0` | What's being pressed: `PAD_LEFT`, `PAD_A` (button 2), `PAD_B` (button 1)… |
| `pflickering` | How much flickering is left. While it isn't 0, she can't be hit |
| `frame_counter` | A clock: it goes up by 1 every frame, and after 255 it goes back to 0 |
| `level` | The level, starting with 0 |

You can read them **and change them**. `plife = 9;` is a wonderful cheat.

A detail about `pry`: **the top row is 16**, not 0. The map row Lala is in is `(pry >> 4) - 1`. The column is more normal: `(prx + 4) >> 4`.

### Your variables

They are declared in `extra_vars.h` and given a value in `extra_inits.h`. Both things, always separately:

```c
// In extra_vars.h
unsigned char lightning;

// In extra_inits.h
lightning = 0;
```

Use `unsigned char`, which is numbers from **0 to 255**. It's what the Z80 does best. For throwaway things inside a hook, there are a few ready for you: `rda`, `rdb`, `rdc`, `rdd`. Don't count on them keeping what you put there, as the engine uses them too.

## Eight recipes

They have all been tested on the template, just as it comes. Add them one at a time.

### 1. Against the clock

You have a minute, and if it runs out you lose a life. The engine already has a clock. Turn it on in `config.h`:

```c
#define ENABLE_TIMER
#define TIMER_INITIAL			60
#define TIMER_START_ON
//#define TIMER_RESET_ON_ENTER
```

The last one, **off**. If you leave it on, the clock starts again in every screen, which is fine too, but it's another gaem.

That makes it count, but you can't see it and nothing happens when it gets to zero. Hooks to the rescue. In `on_timer_tick.h`, which runs once a second:

```c
if (timer_zero) {
	timer_zero = 0;
	timer = TIMER_INITIAL;
	pkill = 1;
}
```

`pkill = 1;` is "kill Lala". The engine takes care of the rest. And to see it, in `extra_hud_update.h`:

```c
oam_index = oam_spr (232, 8, HUD_TILE_DIGITS + timer / 10, 0, oam_index);
oam_index = oam_spr (240, 8, HUD_TILE_DIGITS + timer % 10, 0, oam_index);
```

![The clock, top right](../es/img/09_reloj.png)

`oam_spr` draws a single 8×8 sprite. The first line is the tens and the second, the units.

### 2. Now come back

Collecting 24 lollipops is fine. Collecting them and **having to go back home** is better. Turn on `WIN_LEVEL_CUSTOM` in `config.h`, and in `extra_checks.h`:

```c
win_level = (pobjs >= 24 && n_pant == 24 && prx < 64);
```

That is: if you have 24 or more, and you are in screen 24, right by the left side, you've won.

Notice the `>=`. If you write `==` and the player takes one too many on the way, they never win. You have to be careful with "equals".

### 3. A shortcut

When you have 3 lollipops, a gap opens in the wall of the first screen. In `map_renderer_customization.h`:

```c
if (n_pant == 24 && pobjs >= 3) {
	map_buff [COORDS (7, 1)] = 0;
	map_buff [COORDS (7, 2)] = 11;
}
```

![Before and after](./img/09_atajo.png)

`map_buff` is the whole screen, 192 tiles. `COORDS (x, y)` says which. Here coordinates are Aportador's, with Y from 0. As this hook goes **before** drawing, you only have to change the number: drawing and behaviour take care of themselves.

But if you want the change to show **while you are inside**, it has to be drawn. From any other hook:

```c
_x = 7; _y = 1; _t = 0; map_set ();
```

Just one or two per frame, as there's no time for more.

### 4. The guardian lollipop

If a creature hits you and you carry lollipops, you lose **a lollipop** instead of a life. In `on_player_hit.h`:

```c
if (en_sg_2 && pobjs) {
	-- pobjs;
	en_sg_2 = 0;
	pflickering = PLAYER_FLICKERS;
	sfx_play (SFX_PHIT, 0);
}
```

`en_sg_2` is the key: it's 1 if the engine is about to hurt you. Set it to 0 and you are off the hook. This is the rings trick from Espitene, which doesn't resemble any other gaem.

Now think for a second. If every hit eats a lollipop, and there are 26, and you need 24… after the **third hit you can't win any more**. And the gaem doesn't say so. Solutions: ask for fewer lollipops, have the lost one go back to its place, or put more in the map. Programming it is five lines. The hard part is thinking about the consequences, and that's design.

### 5. Short-tempered spiders

Have the spiders go at half speed until you get near their height, and then step on it. In `enems_custom.h`, which runs for each living creature:

```c
if (_en_t == 1) {
	en_status [gpit] = (DELTA (pry, _en_y) > 32);
}
```

`_en_t` is the type: it only happens to spiders. `en_status` at 1 means "move one frame yes, one frame no". `DELTA` is the distance between two numbers. Two tiles, in this case.

It works well with spiders of speed **2 and 4**. Everything about the creature being looked at starts with `_en_`: `_en_x`, `_en_y`, `_en_mx`, `_en_my`…

### 6. Storm

Every now and then, lightning. In `extra_vars.h`, `unsigned char lightning;`. In `extra_inits.h`, `lightning = 0;`. And in `effects.h`:

```c
if (lightning) {
	-- lightning;
	pal_bright ((lightning & 4) ? 7 : 4);
	if (lightning == 6) sfx_play (SFX_BREAKB, 0);
} else if (!paused && real_frame_counter == 0 && (rand8 () & 1)) {
	lightning = 16;
}
```

![Lightning](../es/img/09_rayo.png)

`pal_bright` changes the brightness of the whole screen: 0 is black, 4 is normal and 8 is white. `rand8 ()` is a random number, and with `& 1` we turn it into heads or tails. It tosses the coin every 5 seconds. Thunder comes a bit after the flash, as is proper.

### 7. A potion to fly

This one is our favourite. Lala drinks something and instead of jumping she **flies**.

In `config.h`, turn on `PLAYER_HAS_JETPAC` **without turning off** `PLAYER_HAS_JUMP`. That way the gaem has both engines inside, and starts with the jumping one.

We need a new hotspot, type **4**. In `extra_hotspots.h`, **outside** the comment that's there:

```c
case 4:
	vertical_engine_type = ENGINE_TYPE_JET_PAC;
	rda = SFX_USE;
	break;
```

`rda` is the sound effect to play. If you leave it at 0, the item isn't taken.

And it needs a drawing in `spr_hs`, in `metasprites.h`. Type 4 is the fifth in the list. We reuse the potion:

```c
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00, ssit_00
};
```

In Aportador, put a type 4 hotspot wherever you like. Drink it and keep button 2 pressed:

![Lala flying](../es/img/09_pocima.png)

It lasts until the end of the level. Want it to last ten seconds? A variable, a clock, and `vertical_engine_type = ENGINE_TYPE_JUMP;` when it gets to zero. You already have all the pieces.

### 8. Lala gets bored

A promise is a promise. The main character's drawing is chosen in `player_frame_selector.h`. This hook **doesn't come empty**: it checks whether she's on the ground, walking or jumping, and leaves the cell number in `psprid`.

Let's add something **at the end**. If Lala has been still for 4 seconds, have her look one way and the other:

```c
// If she's been still for a while, she looks around
if (pad0 || !ppossee) bored = 0;
else if (bored < 200) ++ bored;

if (bored == 200 && (frame_counter & 32)) {
	if (pfacing) psprid -= CELL_FACING_LEFT; else psprid += CELL_FACING_LEFT;
}
```

With its `unsigned char bored;` in `extra_vars.h` and its `bored = 0;` in `extra_inits.h`.

`ppossee` means she's standing on the ground. And `frame_counter & 32` is a very old trick: it's 0 for 32 frames and other than 0 for the next 32. It's the cheapest way in the world to make something alternate.

If you draw a new yawning cell for Lala, you just have to add it to `spr_player` and put its number here.

## Things that bite

The compiler is old, and so is the machine. This will save you a few evenings:

* **`unsigned char` goes from 0 to 255 and wraps around.** 255 plus 1 is 0. And 0 minus 1 is 255, which is much worse.
* **No decimals.** No `float` nor anything that looks like it.
* **Multiplying and dividing is slow.** If it's by 2, 4, 8 or 16, use `<<` and `>>`. A couple of divisions per frame, like the clock's, are fine.
* **Don't give variables a value when you declare them.** That's what `extra_inits.h` is for. Otherwise, the second play will start with whatever was left from the first.
* **Hooks are pasted pieces.** If you leave a brace open, the error will show up in an engine file you haven't touched. Look in your own stuff first.
* **Not too much text.** Your code and the engine share 32 KB. When it fills up you have to move house, and that's chapter 14.

And if something doesn't work, the oldest trick: make **something visible happen**. `pal_bright (8);` in the middle of an `if` tells you whether the `if` is true. There's no faster debugger.

## Down to business

1. Put **1** and **2** together: a minute and a half to get 10 lollipops and come back. It's a different gaem already, with the same map.
2. Make the potion last **10 seconds**, and show how much is left.
3. Have a **storm** in the little room's screen, and not in the others. Hint: `n_pant`.
4. Make up a rule you haven't seen anywhere. It has to fit in ten lines. Have somebody else try it **without explaining it**. If they get it on their own, it's a keeper.

## Summing up

* A hook is code that's pasted inside the engine. Its name says when.
* Variables in `extra_vars.h`, values in `extra_inits.h`.
* `extra_checks.h` for the usual, `on_*` for when something happens.
* `map_buff` before drawing, `map_set ()` after.
* `en_sg_2 = 0;` and you dodge the hit.

You can do very serious stuff with this. What makes Cheril, Helmet and Espitene different is in their hooks. Open them and copy shamelessly. In chapter 10 we go back to the engine, which has a whole zoo in there waiting for you to open the door.

[← Chapter 8: Music and sound effects](./tutorial-ch08.md) · [Index](./README.md) · [Chapter 10: More creatures and more stuff →](./tutorial-ch10.md)
