# Chapter 4: Sprites

## Things that move

A **sprite** is a drawing that does its own thing. It isn't stuck to the background grid: you can put it on any pixel of the screen, and the scenery behind doesn't even notice. Lala is a sprite, the creatures are sprites, and so are the lollipops and the HUD.

All those in **Lala Prologue** are in `gfx/ss.png`:

![Lala's sprite sheet, with the names on](./img/04_hoja.png)

We added the boxes and the names. Each little square is a **cell**, that is, a complete drawing. The names (`sspl_00`, `ssen_00`…) are the ones they'll have later in the code, and we'll soon see where they come from.

## A sprite is many sprites

The console can only draw sprites of **8×8 pixels**. Lala is 16×24, so she is really six small sprites that go everywhere together, like a synchronised swimming team:

![Six sprites and a reference point](./img/04_punto.png)

We call that a **metasprite**. The tool puts them together and you don't have to worry, but there are three console rules which do affect you when drawing.

### Eight per line

On the same horizontal line of the screen you can only see **8 sprites of 8×8**. Lala is two wide. So is each creature. So Lala and three creatures at the same height are exactly eight. Add the lollipop and two bits won't show.

The engine covers it up: **Lala is always drawn first**, so that she never disappears, and the rest take turns. If there are too many people on the same line, they flicker. How do you avoid it? By designing. Don't put all the creatures at the same height, and don't draw super wide enemies just because.

### The console has no mirror

It can't flip a sprite. Lala looking right and Lala looking left are **two different drawings** in memory. You only draw **the one looking right**, and the tool makes the other. But it takes twice the room.

### Fifteen colours

Sprites have their own palette: **15 colours plus the transparent one**, for all of them at once. Lala, the creatures, the items and the HUD. We use 13, plus the transparent one, and that's why it says `palette 1: 14 colours` when building.

Here the tool is less understanding than with the background. If you go over fifteen, it won't sort it out for you. It puts its foot down:

```
Fatal: sprites use more than 15 colours
```

## The transparent one

Whatever is **black** in `ss.png` isn't drawn, and you see the background behind it. We tell the tool in `gfx.spt`:

```
TRANSPARENT 0, 0, 0
```

The catch? Then you can't use black to draw. Look at the potion in the sprite sheet: it's black inside and, in the gaem, you can see the wall through the glass. As it's glass, we get away with it.

If your character needs **real** black, change the transparent colour to one you'll never use. The classic one is shocking pink:

1. In `ss.png`, fill the whole background with **255, 0, 255**, little gaps too: between the legs, the hole in the key…
2. In `gfx.spt`, write `TRANSPARENT 255, 0, 255` right **before** `OPEN ss.png`.
3. The HUD still has a black background, so write `TRANSPARENT 0, 0, 0` right before `OPEN hud_spr.png`.

Order matters: each `TRANSPARENT` is good for whatever comes next. And black becomes one more of the fifteen colours.

## `gfx.spt`, part two

In chapter 2 we saw how the tileset was cut. Sprites are cut with the `SPRITES` command:

```
OPEN ss.png
SPRITES sspl, 0, 0, 2, 3, 3, 1, -4, -8 FLIPPED

# Enemies: 4 types, 2 frames each, 2x2 characters
SPRITES ssen, 0, 24, 2, 2, 8, 1, 0, 0 FLIPPED

# Items: potion, key, lollipop
SPRITES ssit, 0, 40, 2, 2, 3, 1, 0, 0
```

Lots of numbers. Let's take Lala's, one by one:

| Value | What it means |
|---|---|
| `sspl` | The name. Cells will be called `sspl_00`, `sspl_01`… |
| `0, 0` | Which **pixel** of the picture to start cutting from |
| `2, 3` | The size of each cell, in 8×8 **characters**: 2×3 is 16×24 pixels |
| `3, 1` | How many cells there are: 3 columns, 1 row |
| `-4, -8` | The offset. We'll get to it in a moment |
| `FLIPPED` | Make the mirrored version too |

Careful with the units, as some are in pixels and some in characters. Even we get it wrong.

With `FLIPPED` you get two versions of each cell: `sspl_00_a`, just as you drew it, and `sspl_00_b`, mirrored. Items don't look anywhere, so they don't have it and are called plain `ssit_00`.

### The offset

The engine knows nothing about hats. To it, Lala is a **box of 8×16 pixels**: that's what bumps into walls, gets spiked and fits through gaps. And when it says "Lala is at such a place", it means the top left corner **of the box**, the yellow dot in the picture above.

But the cell is 16×24. It has to be drawn a bit further left and a bit further up so that the box is centred and the feet match. Four pixels left and eight up: `-4, -8`.

If your main character is **16×16**, the offset is `-4, 0`. 16×16 enemies and items have no mystery: `0, 0`.

The box is narrower than the drawing on purpose. If a creature brushes your sleeve, nothing happens, and the player thinks they are amazing. **Always forgive a little bit**. People don't notice when you help them, but they do notice when you kill them without touching them.

## Who uses each drawing

The cells are cut and named. Now we have to tell the engine which goes with what. That's in `dev/assets/metasprites.h`, which is three tables.

### Lala

```c
const unsigned char * const spr_player [] = {
	// Facing right (offset 0)
	sspl_01_a,										// Standing (offset 0)
	sspl_02_a, sspl_01_a, sspl_00_a, sspl_01_a,		// Walk cycle (offset 1)
	sspl_00_a,										// Airborne (offset 5)

	// Facing left (offset 6)
	sspl_01_b,
	sspl_02_b, sspl_01_b, sspl_00_b, sspl_01_b,
	sspl_00_b
};
```

Six entries looking right and another six, the same ones, looking left:

* **0** is Lala standing.
* **1** to **4**, Lala walking. Four steps made with just three drawings: foot, middle, other foot, middle. A trick as old as the hills.
* **5**, in the air.

Choosing which one is needed at each moment is the job of `dev/my/player_frame_selector.h`, a dozen lines of C. If one day you want a special drawing for when she falls, or for when she's been standing for a while and gets bored, that's the place. We'll do it in chapter 9.

### The enemies

```c
const unsigned char * const spr_enems0 [] = {
	ssen_00_a, ssen_01_a, 0, 0, ssen_00_b, ssen_01_b, 0, 0,		// 1
	ssen_02_a, ssen_03_a, 0, 0, ssen_02_b, ssen_03_b, 0, 0,		// 2
	ssen_04_a, ssen_05_a, 0, 0, ssen_04_b, ssen_05_b, 0, 0,		// 3
	ssen_06_a, ssen_07_a, 0, 0, ssen_06_b, ssen_07_b, 0, 0		// 4 (platform)
};
```

**One line per enemy type**, with eight slots: the two drawings of the animation looking right, two which are only used by those who attack or die in some special way, and the same to the left. As ours do none of that, we put zeros.

The four types are, in order, the pink spider, the blue thing, the green bat and the **moving platform**, which is always 4.

### The items

```c
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00
};
```

The position is the item type: 0 is nothing, 1 is **lollipops**, 2 is **keys** and 3 is **potions**, which give you a life. There isn't a single potion in Lala's map. You and I will put them there in the next chapter.

And the ones in `ts.png`? Those are just for you to see in the editor. The ones in the gaem are these.

## The HUD

The HUD is made of sprites too: the heart with the number at the top left. It's in `gfx/hud_spr.png`, fifteen little 8×8 drawings in a row: heart, key, enemies, item, the equals sign and the digits 0 to 9. You can paint over them, but **don't change their order**.

It shows for a few seconds every time something changes and then hides, so as not to cover the gaem. There's more about it in chapter 7.

## Does it all fit?

`112 sprite tiles`, said `smsgfx`. Those are the 8×8 patterns of all the sprites. There's room for **192** in the template.

The sums: Lala is 3 cells × 6 patterns × 2 sides, which is 36. The enemies, 8 cells × 4 × 2, another 64. The items, 12. And the HUD, 15. That's 127, but some bits are repeated and it ends up as 112.

There's room for a few more creatures. If one day it isn't enough, there are two solutions, and our gaems use both:

* Have **each level load its own enemies** instead of having all of them at once.
* Have the main character **copied to VRAM on the fly**, just the drawing you see. Cheril has 22 poses and takes the room of one.

We'll see them in chapters 14 and 15.

## Down to business

### 1. Lala in red

In `gfx/ss.png`, change Lala's purple (**152, 120, 248**) to a red (**255, 0, 0**) in all three cells. Build:

![Lala dressed in red](../es/img/04_gorro.png)

The number of colours is still the same: one purple left and one red came in.

### 2. Role swap

In `metasprites.h`, swap lines 1 and 2 of `spr_enems0`. Build. All the spiders are now blue things, and vice versa, without touching a single graphic. The table is the boss.

### 3. Bring a creature to life

Each enemy's animation is just two drawings which alternate. Take the green bat (cells `ssen_04` and `ssen_05`) and paint it as you like. A hint: if **only one thing** changes between drawings, the wings or the eyes, it looks like it's moving. If everything changes, it looks like it's shivering.

### 4. Your main character

Erase Lala (sorry, Lala) and draw yours in the same three 16×24 cells. Feet touching the bottom edge. Body centred. Looking right. Nothing else to change: build and play.

## Summing up

* Sprites are in `gfx/ss.png`, looking **right**.
* They are cut with `SPRITES` in `gfx.spt`, and handed out in `dev/assets/metasprites.h`.
* 15 colours for all of them, and 8 bits of 8×8 per line.
* You choose the transparent colour with `TRANSPARENT`.

We have a house and tenants. Time to share out the rooms.

[← Chapter 3: Maps](./tutorial-ch03.md) · [Index](./README.md) · [Chapter 5: Placing things →](./tutorial-ch05.md)
