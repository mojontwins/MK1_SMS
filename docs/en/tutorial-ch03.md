# Chapter 3: Maps

## Tiling

We've got tiles. Now we have to put them on the wall, one by one, until it looks like a castle. This is the chapter where your gaem stops being an idea and starts being a place.

This is ours, in full:

![The Lala Prologue map](../es/img/03_mapa.png)

That's **6×5 screens**. Each screen is **16×12 tiles**, so the whole map has 96×60 squares. We added the white lines and the numbers. Remember how screens are numbered, left to right and top to bottom starting with 0, because you'll need it all the time. Lala starts in 24, bottom left.

## How big should it be?

Each screen takes **192 bytes**, one per square, no matter which tiles you use. Lala's thirty are 5,760 bytes. There are over 75,000 left free in the 128 KB cartridge, so room isn't the issue. The real limit is another: **a map has to fit in a bank**, that is, in 16 KB, and that's **85 different screens**. If you repeat one exactly, it's stored only once.

But the fact that eighty five fit doesn't mean you have to put them in. You have to draw them, you have to fill them with creatures and you have to test them. For a first gaem, between fifteen and thirty is plenty. A small map with some charm is better than a huge one full of corridors.

You can change the size whenever you like, so don't worry. Start small and it'll grow.

## Before drawing: how far does she jump?

This is important and everybody skips it (ha!). You can't design a platformer map if you don't know how far your character can reach. We measured it with the template's configuration:

![Lala's jump](./img/03_salto.png)

* Upwards, **3 tiles**. Pressing the button all the way, of course.
* Forwards, a gap of **5 tiles** with a run-up. 6 can be done too, but you have to jump with the tip of your toe on the edge. That's being a bad person.
* If you just tap the button, Lala does a tiny hop. The player can measure.

When you change these values for your gaem in chapter 6, measure again. Make a test screen with steps and gaps of several sizes. It takes half an hour and saves you from redoing half a map.

## Aportador

We used to make maps in one program and place the creatures in another. You'd spend the day exporting, copying files, and forgetting to copy them. Not any more. Now it's all in **Aportador**: the map, the behaviours, the enemies and the items, in a single file ending in `.apor`.

(If you are old school and won't let go of **Mappy** and **Ponedor**, they still work. We tell you about it in [another document](./legacy.md), so as not to bother anyone.)

Open `map/level0.apor` with `Archivo > Abrir` (*File > Open*):

![Lala in Aportador](../es/img/03_apor_mapa.png)

* In the middle, the **whole map**. The yellow lines separate the screens, and each has its number in the corner.
* On the right, the **palette** with your tiles.
* At the bottom, the snitch: which screen you are in, which square, which pixel, and which tile is there. They are the same numbers the engine uses, so you'll need them for everything.

### Painting

At the top left, check that **Mapa** mode is on. Click a tile in the palette and paint. These are the basics:

| | |
|---|---|
| **Left button** | Paint. You can drag |
| **Right button** | Erase, that is, put tile 0 |
| **ALT + left button** | Pick the tile underneath |
| **Arrow keys** | Hop from screen to screen |
| **CTRL + wheel** | Zoom |
| **Middle button**, or SPACE + left | Drag the view |
| **CTRL + Z** | Oops |

And when you get a taste for it:

| | |
|---|---|
| **SHIFT + drag** | Select a piece |
| **CTRL + C**, **CTRL + V** | Copy it, and paste it as many times as you like. ESC ends |
| **CTRL + F** | Fill the selection with the current tile |
| **CTRL + R** | Replace one tile with another in the whole map |
| **G**, **N**, **E**, **B** | Grid, screen numbers, enemies and behaviours |

`CTRL + S` saves. **And that's it**: there's nothing to export. When you build, the script reads the `.apor` directly. The `Exportar` button makes the files for the old tools, and you don't need it here.

### Starting one from scratch

When it's time to make your own, `Archivo > Nuevo` (*File > New*):

![New project](../es/img/03_apor_nuevo.png)

Watch out, the values it suggests are for the Spectrum. For the Master System, **screens are 16×12** (*Pantalla*). If you forget, the script will refuse to build and tell you so. The map size (*Mapa*) is in screens, and there are always 3 enemies per screen.

Then:

1. `Archivo > Importar > Tileset` and pick your `gfx/ts.png`.
2. Set each tile's behaviour, as in chapter 2.
3. Save it in `map/level0.apor`. Now. Not when you finish.

## How to make screens you won't be ashamed of

There's no science to this, but after a few maps you learn a thing or two. Often, by doing it wrong.

* **Edges have to match.** If there's a corridor on the right of a screen, the same corridor has to be on the left of the next one, at the same height. If not, Lala will show up inside a wall, look at you, and demand an explanation. **It's the most typical bug in our gaems**, and we should know better.
* **Same thing up and down.** If there's a hole in the floor, the hole has to go on in the ceiling of the screen below.
* **Don't leave holes in the last row of screens**, there's nothing underneath.
* **Let people go back.** If the player falls somewhere with no way out, they have to restart. That's not hard, it's ugly.
* **You must be able to get out of the spikes.** Pits, two tiles deep at most.
* **Run from straight lines.** A completely flat floor of sixteen tiles is boring. Put a step, a stone, a pot with a worried face.
* **Teach before you punish.** The first spike, in plain sight and easy to dodge. Then you can start getting cocky.
* **Put recognisable things.** Players find their way with "the screen with the pots", not with "screen 27".

Look at Lala's map. The pink rooftops are always at the top, the brown earth is always at the bottom, and the dark brick wall means you are inside the castle. Without a single sign, you know more or less where you are.

## The edge checker

We get the edges wrong so often that we ended up teaching it to a machine. Press `CTRL + B`:

![Lala's edges](../es/img/03_apor_bordes.png)

Ahem. **Four errors in our own map.** I swear this wasn't staged.

Each line is an edge with an obstacle on one side and none on the other. Click one and it takes you there, with the squares marked in red. The blue warnings are holes through which you can leave the map. The ones at the top, if it's sky, don't matter.

An error doesn't always mean there's a problem. You have to look:

* The one in screens **27 and 28** is a **lock**. Of course, there's a door on one side and not on the other. It's fine as it is.
* The one in screens **25 and 26** is a **tombstone** right at the edge. We tried it: coming from the left it stops you and you have to jump over, and coming from the right you go through it. It's odd, but nobody gets stuck.
* The ones in screens **1 and 7** and **3 and 9** are between one floor and the next. We leave those to you.

What's really dangerous is being able to enter a screen **from inside a wall**. If you see a red line, go there and walk across it in both directions.

## Locks

A lock is just another tile: you put it wherever you want a door. In our tileset it's **15**, the one with the keyhole. Lala has four: in screens 5 and 25, and two in 27.

**Keys** don't go here. They go with the items, and we'll place them in chapter 5.

Four things to know:

* Each lock **spends a key** and any key works with any lock. There are no coloured keys.
* As you can't know in which order the player will open them, **think of the worst case**. If there's a key shut behind a door, make sure nobody can waste the others and be left without it.
* A door two tiles tall is **two locks**, and two keys. Make doors one tile tall, like we do: Lala's hat is very flexible.
* There can be **16** at most.

## From the map to the gaem

When you build, you'll see this go by:

```
== map, enemies and hotspots
apor2sms: ../map/level0.apor: 6x5 screens, 70 enemies, 26 objects, 4 keys, 0 refills
MK1_SMS rawmapchrrom ~ data/level0.map (6x5) 30 screens, 5760 bytes
```

`apor2sms` opens your project and hands things out: the map on one side, the creatures on another, and the behaviours on another. Then `rawmapchrrom` slices the map into screens and writes down where the locks are.

The first line is an **inventory**, and it's worth a look: do keys and locks match? Are there as many items as you thought?

`apor2sms` also complains when it sees odd things: a tile that doesn't exist, an enemy with an impossible speed, a tileset that has changed and you haven't reimported. Read what it says, it's for your own good.

### If you change the size

`Mapa > Propiedades` (*Map > Properties*), type the new one and save. What was there stays where it was, creatures included. The size gets to the engine by itself and you don't have to write it anywhere.

What you do have to check is `dev/assets/levelset.h`, which says **in which screen the player starts** and in which square. If you removed screen 24, you can't start in 24 any more:

```c
const unsigned char l_scr_ini [] = 			{ 0 };
const unsigned char l_ini_x [] = 			{ 2 };
const unsigned char l_ini_y [] = 			{ 4 };
```

Remember that Y starts counting at **1**. If the square is (2, 3) in Aportador, here it's a 2 and a 4.

A bit further down is how many items you have to collect to win. If the number of screens changes, this will probably change too.

## Down to business

### 1. Some platforms in the garden

Go to the first screen at the bottom left (24), pick **tile 6**, the hanging earth with grass, and paint three little platforms:

![Painting platforms in screen 24](../es/img/03_apor_plataformas.png)

They are in squares (1, 4) and (2, 4), (4, 6) and (5, 6), and (2, 8) and (3, 8). Save, build and play:

![Platforms in the garden](../es/img/03_plataformas.png)

Lala starts standing on the top one, because you put it right under the place where she appears.

Notice that you can jump from one to another **from below**, going through them. That's because tile 6 has behaviour 4. Try the same with the brick (tile 1) and see what a bump you get.

### 2. Playing detective

Open the edge checker and look at the two that are left, screens 1 and 7, and 3 and 9. Can you get there? Does anything bad happen if you do? Start the gaem next to them, with the trick from chapter 1, and try. Then decide whether to fix it or leave it. Both answers are fine, as long as you know why.

### 3. No trespassing

Put a lock (tile 15) in the middle of a corridor and build. If you open `dev/assets/maps.h`, you'll see that yours has shown up in the list:

```c
const unsigned char map_00_locks [] = {
	0x05, 0xa6, 0x19, 0x79, 0x1b, 0x71, 0x1b, 0x7f
};
```

This is the original list. They go in pairs, in hexadecimal: the screen, and the square with Y first and X second. `0x19, 0x79` is screen 25, row 7, column 9. You don't have to do anything with this, but it's nice to be able to read it.

Remember you added a door and not a key. Now maybe the gaem can't be finished. Congratulations, you have created your first design *bug*.

### 4. Your first map

Make a new **3×1** project. Just three screens: in the first you learn to jump, in the second there's something dangerous, and in the third there's the prize. Getting them right is terribly difficult, and once you do you'll have half the gaem designed.

## Summing up

* The map is made in **Aportador**: 16×12 tiles per screen.
* Everything goes in `map/level0.apor`. Save, build, done.
* `CTRL + B` checks the edges. The edges. The edges.
* Where the player starts is in `dev/assets/levelset.h`.

We have a house. In the next chapter we'll deal with the tenants.

[← Chapter 2: Tileset](./tutorial-ch02.md) · [Index](./README.md) · [Chapter 4: Sprites →](./tutorial-ch04.md)
