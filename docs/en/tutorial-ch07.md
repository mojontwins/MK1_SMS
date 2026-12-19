# Chapter 7: Title, HUD and texts

## The cover

Our gaem starts with some blue letters on a black background. It's honest, but it doesn't make you want to play. In this chapter we'll fix the **title screen**, set up the **HUD** to our liking, and get the characters to **talk**.

For the first time we are going to touch code files, the ones in `dev/my/`. It's very little and nearly all of it is copy and paste. Make a copy of your gaem first and lose your fear.

## `pres.h`

All the screens which aren't for playing are in `dev/my/pres.h`: the title, the `NIVEL 1` (*level 1*), the `GAME OVER!` and the `LO LOGRASTE!!!` (*you made it!*). Inside there's a function, `pres`, which is told which one to show. (The `NIVEL 1` text is the only one that lives elsewhere: it's in `l_names`, in `assets/levelset.h`, because each level has its own.) This is the title bit:

```c
case PRES_TITLE:
	_x = 10; _y = 8;  pr_str ((unsigned char *) "LALA PROLOGUE");
	_x = 9;  _y = 14; pr_str ((unsigned char *) "PULSA BOTON 1!");
	_x = 5;  _y = 22; pr_str ((unsigned char *) "@ 2016 THE MOJON TWINS");
	music_play (MUSIC_TITLE);
	break;
```

It speaks for itself: `_x` and `_y` say where, and `pr_str` writes. The `(unsigned char *)` thing is one of the compiler's whims. Copy it and don't think about it.

Coordinates are in **8×8 characters**. The screen is **32 wide and 24 high**:

![The title screen with its grid](../es/img/07_rejilla.png)

To centre a text, take 32, subtract its letters, and divide by 2. `LALA PROLOGUE` is 13 letters: (32 − 13) / 2 = 9 and a half. We made it 10 because we felt like it.

If you put a `%` in the text, it **jumps to the next line** and goes on writing in the same column.

### The letters

The font is in `gfx/font.png` and has 64 characters:

![The font, with the key that gets each drawing](./img/07_fuente.png)

Under each drawing there's the key that gets it. The ones in yellow are the tricky ones:

| To get… | type… |
|---|---|
| **©** | `@` |
| **Ñ** | `\\` (two slashes, as just one means something else in C) |
| **¡** | `^` |
| **¿** | `_` |
| A heart | `#` |

There are no lowercase letters and no accents. If you need them, the slots you don't use are yours: paint over them in `font.png`. If you write in English you have Ñ, ¡ and ¿ to spare. Just not the `%`, which is the line break.

### Making it pretty

The cover doesn't have to be just text. You can use **the gaem's tiles** and **the sprites**. Replace the `LALA PROLOGUE` line with this:

```c
_x = 10; _y = 5;  pr_str ((unsigned char *) "LALA PROLOGUE");

// The floor, made of bricks
c_ts_tmaps = ts0_tmaps;
for (gpit = 0; gpit < 32; gpit += 2) {
	_x = gpit; _y = 18; _t = 1; draw_tile ();
}

// A table, a pot and a tombstone
_x = 6;  _y = 16; _t = 11; draw_tile ();
_x = 22; _y = 16; _t = 12; draw_tile ();
_x = 26; _y = 16; _t = 8;  draw_tile ();

// Lala, and a lollipop on the table
oam_index = oam_meta_spr (124, 128, 0, spr_player [CELL_IDLE]);
oam_index = oam_meta_spr (48, 112, oam_index, spr_hs [1]);
oam_hide_rest (oam_index);
```

Piece by piece:

* `c_ts_tmaps = ts0_tmaps;` tells the engine which tileset we are going to use. During the gaem the engine does it, but here it hasn't started yet.
* `draw_tile ()` draws tile `_t` at `_x`, `_y`. Coordinates are still in characters, and a tile is 2×2. That's why the loop goes two by two.
* `oam_meta_spr` draws a sprite. You tell it X, Y, where the sprite count is at, and which drawing. These coordinates are in **pixels**. It returns where the count is at now, and you hand that to the next one.
* `oam_hide_rest` hides all the ones we haven't used. It **always** goes at the end.

![Two covers](./img/07_titulos.png)

The one on the left is this one. The one on the right comes next.

### With a picture

If you'd rather draw all of it, `smsgfx` can swallow a full screen. It has to be a **256×192** `png`. There's a sample for you to try in [`docs/es/ejemplos/cap07/titulo.png`](../es/ejemplos/cap07/titulo.png). Copy it to your `gfx` folder.

Three steps. First, in `gfx/gfx.spt`, right **before** the sprites part:

```
OPEN titulo.png
SCREEN titulo, 0, 0, 32, 24, ../dev/data/titulo_nt.bin RLE
```

Second, at the end of `dev/res.lst`, the list of everything which goes into the cartridge:

```
titulo_nt   data/titulo_nt.bin      group=gfx
```

And third, in `pres.h`, replace the `LALA PROLOGUE` line with:

```c
lib_unrle_vram (LIB_TITULO_NT, 0x3800);
```

Texts and sprites you draw **afterwards** show on top of the picture.

Two things to know before you start drawing like crazy:

* The picture shares its **palette** with the tileset. 16 colours between the two of them.
* It also shares the **memory**. There's room for 256 background patterns of 8×8, and the font and the tiles already take 122. A full screen is 768 little pieces, so many of them must be **repeated**: plain backgrounds, bricks, letters with the same fill. The converter spots the repeated ones on its own, even if they are flipped. When you build, it tells you how many you have.

If you need a full-blown title with nothing repeated, the title can bring its own graphics and you load the gaem's later. Cheril does that, and we'll see it in chapter 14.

## The HUD

On the Master System the gaem takes the whole screen. There's no strip for the score, as on the Spectrum. What we have is a **dynamic HUD**: four sprites which show **the last thing that changed** and hide after a while.

It's configured in section **III** of `config.h`:

```c
#define HUD_X					8		// Screen pixels
#define HUD_Y					8
#define HUD_SHOW_FRAMES			250		// ~5 seconds of game frames
```

Where it shows, in pixels, and how long it stays. 50 is one second, and the maximum is 255.

And these say **what is counted**:

| Directive | What it shows |
|---|---|
| `LIFE_X` | Life |
| `OBJECTS_X` | Items |
| `KEYS_X` | Keys |
| `KILLED_X` | The creatures you've taken out |
| `AMMO_X` | Bullets |

The number next to them **doesn't matter**. On the NES it was the column where each thing was shown, and here all that counts is that the line is on. If you don't want life to be shown, put the slashes on `LIFE_X`.

`AMMO_X` also needs a drawing for the bullets, as there isn't one in `hud_spr.png`. You can reuse the creatures', if you don't count them: paint a bullet over it and add `#define HUD_TILE_AMMO (HUD_FIRST + 2)`.

### Countdown

With `OBJECTS_REMAINING` on, instead of the lollipops you carry you get **the ones you are missing**. It's a silly thing and it changes how you play: 23 is a promise and 1 is a threat.

![The HUD at the bottom, centred, and counting down](../es/img/07_marcador.png)

Here it has also been moved, with `HUD_X` at 112 and `HUD_Y` at 176. Put it where it covers the least in **your** map. In ours, there's nearly always a wall at the top left.

## Let them talk

**Text boxes** are a frame which shows on top of the gaem, stops it, and waits for you to press a button. They are good for instructions, for dialogues and for bad jokes.

### The frame

The frame is drawn with **nine tiles**, which have to be in the tileset from **32** on:

![The nine tiles of the frame](../es/img/07_marco.png)

So you have to add a **third row** to `ts.png`. The picture becomes 256×48. So you don't have to draw it now, there's a [`ts.png` with the frame in it](../es/ejemplos/cap07/ts.png) among the examples. Copy it over yours if you hadn't changed the tiles. If you had, cut the third row from there and paste it.

In `gfx/gfx.spt`, say that there are now three rows:

```
METATILES ts0, 0, 0, 16, 3
```

And in Aportador, `Archivo > Reimportar el tileset actual`, so it finds out.

### The box

Now, in `config.h`:

```c
#define ENABLE_TEXT_BOX
#define TEXT_BOX_FRAME_TILE_OFFSET		0x20	// We need tiles in the active metatileset to draw the frame
//#define TEXT_BOX_WITH_PORTRAITS				// Draw spr_hs [rdd] if != 0 in the text box if defined
//#define TEXT_BOX_DIALOGUES					// Add code for dialogues
```

`0x20` is 32 in hexadecimal: the first tile of the frame. We turn the other two off for now.

From then on, showing a text is two lines:

```c
gp_gen = (unsigned char *) "HELLO, LALA.";
textbox_do ();
```

**6 lines of 20 letters** fit. You change lines with `%`, and if you go over 20 the text eats the frame and carries on across the screen. It doesn't warn you, so count.

And where do those two lines go? Wherever you want someone to talk. Let's have a message show **when the gaem starts**. Three files from `dev/my/` are involved:

In `extra_vars.h`, a variable to remember whether we've already said hello:

```c
unsigned char hello;
```

In `extra_inits.h`, which runs when the level starts:

```c
hello = 1;
```

And in `extra_checks.h`, which runs **every frame**:

```c
if (hello) {
	hello = 0;
	oam_hide_rest (0);
	gp_gen = (unsigned char *) "IT SMELLS LIKE%STRAWBERRY LOLLIPOP.%%OR IS IT THE POT?";
	textbox_do ();
}
```

`oam_hide_rest (0)` hides the sprites, which otherwise go **over** the box.

![Text boxes](./img/07_cajas.png)

### Dialogues, with mugshots

There's something handier for conversations. Turn on the two directives we had turned off, and open `dev/assets/dialogues.h`:

```c
// Who speaks in each one: a cell of spr_hs (assets/metasprites.h), 0 = nobody
const unsigned char dialogue_portraits [] = {
	0, 1
};

// What they say
const unsigned char * const dialogue_texts [] = {
	"HELLO, LALA.",
	"I'M A LOLLIPOP.%TAKE ME."
};
```

It's two lists that go together: who speaks and what they say. The "who" is a drawing in the `spr_hs` table, the one for items, in `metasprites.h`. 0 is nobody. If you want a spider to speak, add it at the end of that table:

```c
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00, ssen_00_a
};
```

And it's number 4. With a portrait, lines are **18 letters** long, as the mugshot takes room.

To let out the whole conversation, instead of the two lines from before:

```c
textbox_dialogue_do (0, 1);
```

From dialogue 0 to 1, one after another, with a button press each.

## Down to business

### 1. Sign your work

Change the title, the year and the author. And the `NIVEL 1` and the `GAME OVER!`, to something witty. It's your gaem, and the first thing people read is your name.

### 2. A scene

With `draw_tile` and `oam_meta_spr`, put together a cover that tells something. A piece of advice: show the main character **and** what they are after. That's a story already.

### 3. The warning

Have the message show when you **enter a particular screen**, 25 for instance, and not at the start. It's a one line change in `extra_checks.h`:

```c
if (hello && n_pant == 25) {
```

`n_pant` is the screen you are in. You've just programmed an event. A tiny one, but an event.

## Summing up

* Text screens are in `my/pres.h`, and you write with `_x`, `_y` and `pr_str`.
* Tiles are drawn in **characters**. Sprites, in **pixels**.
* The HUD shows the last thing that changed. It's configured with `HUD_*`.
* Text boxes: nine tiles from 32 on, `gp_gen` and `textbox_do ()`. 6 lines of 20.
* Ñ is `\\`, © is `@`, ¡ is `^` and ¿ is `_`.

It looks good and it reads well. Now it has to sound.

[← Chapter 6: `config.h`](./tutorial-ch06.md) · [Index](./README.md) · [Chapter 8: Music and sound effects →](./tutorial-ch08.md)
