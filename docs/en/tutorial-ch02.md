# Chapter 2: Tileset

## A til… what?

A *tile* is just that, a tile, like the ones in your bathroom. A little bit of drawing, square, the same size as all the other little bits. With a few different tiles you can cover a whole bathroom, and with a few tiles you can cover a castle.

Why do it like this? Because storing the whole picture of a Master System screen would take around 24 KB. **Lala Prologue** has thirty screens, so that would be over 700 KB in a 128 KB cartridge. It won't fit even if you push. If instead we store sixteen little drawings and a list which says which one goes in each square, each screen is 192 numbers and Bob's your uncle.

![The first screen, by numbers](../es/img/02_pantalla_tiles.png)

This is the screen where Lala starts, as the engine sees it: 16 squares wide by 12 high, each with a tile number. The zeros are empty, the ones are brick, and the thirteens are the ground with its pink hairs.

The whole collection of tiles in a gaem (or in a level) is the **tileset**. This is the one in **Lala Prologue**:

![Lala's tileset, numbered](./img/02_tileset_lala.png)

Notice two things. One: **we start counting at 0**, like decent people do. And two: each tile has a yellow number underneath. That's its **behaviour**, and it's the other half of the matter.

## Behaviours

The engine doesn't see bricks or spikes. It has no clue about what you've drawn. The only thing it knows is that each tile has a number which says what happens when the character touches it.

![What the engine sees](./img/02_comportamientos.png)

On the left, a hall in the castle: red is what stops you, and green is the little line you can stand on. On the right, another room with the spikes in yellow. Such is the sad life of a gaem engine.

The behaviours Lala uses are the basic ones:

| Value | Name | What happens |
|---|---|---|
| **0** | Walkable | Nothing. It's air, sky, a background wall or a portrait of uncle Narciso |
| **1** | Kills | You go through it, but it takes a life. Spikes, lava, radioactive puke |
| **4** | Platform | You land on it if you fall from above, but you can jump through it from below |
| **8** | Obstacle | No way through from any side. Stone. Hard. Clonk |
| **10** | Lock | An obstacle that opens if you carry a key |

Look at the tileset again. The brick (1) is an 8. The little table (11) and the pot (12) are platforms: you can jump from below and get on top. The spikes (7) are a 1. And the dark brick wall (3) is a 0, because it's in the background. It's no accident that it's drawn darker: **the player must tell at a glance what is ground and what is decoration**. Get that right and you have half a tileset done.

### Behaviours with extra sauce

There are more. These have to be turned on in `config.h`, which is a matter for chapter 6, but it's good to know they exist while you are drawing:

| Value | What it is | Turned on with |
|---|---|---|
| **2** | Quicksand | `ENABLE_QUICKSANDS` |
| **9** | Unsafe obstacle: if you die, you don't come back there | (always) |
| **11** | Box you can push | `PLAYER_PUSH_BOXES` |
| **24** (8+16) | Obstacle that breaks | `ENABLE_BREAKABLE` |
| **32** | Ladder | `ENABLE_LADDERS` |
| **34** | Tile you pick up, like the rings in **Espitene** | `ENABLE_TILE_GET` |
| **40** (8+32) | Conveyor belt to the left | `ENABLE_CONVEYORS` |
| **41** (8+32+1) | Conveyor belt to the right | `ENABLE_CONVEYORS` |
| **68** (4+64) | Ice platform | `ENABLE_SLIPPERY` |
| **72** (8+64) | Ice obstacle | `ENABLE_SLIPPERY` |
| **74** | Trampoline | `ENABLE_TRAMPOLINES` |

See those odd numbers? They aren't there at random: normal ones are **added up**. 8 is an obstacle, 16 is "it breaks", and 24 is an obstacle that breaks. 10, 11, 32, 34 and 74 are special cases and go as they are.

### Where you write them down

In **Aportador**, which is where we'll make the map too. Open it and load `map/level0.apor` (`Archivo > Abrir`, that is, *File > Open*). The palette with the tiles is on the right. **Right click** on any of them:

![The pot's behaviour](../es/img/02_apor_behs.png)

This is the pot's. You tick whatever you want and the program does the sum for you. Locks, which are a 10, are made by ticking 8 and 2. The ones with no name (32, 64) are for the saucy ones: a conveyor to the right is 8, 32 and 1.

What each box says: *mata* is "kills", *plataforma* is "platform", *obstáculo* is "obstacle".

If you press **B**, you'll see each tile's behaviour on top of the map, with a colour for each thing. It's the best way to hunt for slips:

![The map, with its behaviours](../es/img/02_apor_vista.png)

Save with `CTRL + S`. When you build, behaviours are taken from the project and end up in `dev/assets/behs.h`. You can look at it, but **don't edit it**, as the script will overwrite it.

### Tiles with tenure

Nearly all the tiles can be whatever you like, but three of them have a job:

* **Tile 0** is empty space. When a lock is opened, the engine puts a 0 in its place, and when you push a box, too. So tile 0 has to look good anywhere. Lala's black sky is perfect.
* **Tile 14** is the **box** if you turn on boxes that can be pushed. When it moves, the engine draws a 14 in the new square.
* **Tile 15** is the **lock**. This one isn't mandatory: the number is set in the script that builds the gaem. But we've been putting it in 15 since 2010 and we aren't going to change now.

There are no boxes in Lala, so tile 14 is a stone with a very cute drawing.

## How it's drawn

Open `gfx/ts.png`. It's a picture of **256×32 pixels**, that is, two rows of sixteen 16×16 tiles:

![The tileset png, with a grid](../es/img/02_ts_rejilla.png)

We added the grid so you can see it. **Don't draw the grid**, we know you: turn it on in your program, at 16×16 with two subdivisions.

And while you are setting things up:

* Draw with the **pencil**, with no smoothing. An antialiased brush will fill your drawing with lots of little colours you didn't ask for.
* If you resize something, do it **without interpolation** ("nearest neighbour").
* Save as `png`, with no transparency.

In the second row there's the potion, the lollipop and the key. The gaem **doesn't use them**, as items are sprites and go in another file. They are there for **Aportador**, which draws the items on the map with tiles **16**, **17** and **18**. That way you see a lollipop and not a little square with a number.

When you change `ts.png`, tell Aportador to read it again with `Archivo > Reimportar el tileset actual` (*reimport the current tileset*). The gaem always uses the `png` in `gfx/`, but the editor keeps its own copy inside the project. If you forget, we'll remind you when you build.

### What if I want more tiles?

You can have **up to 48**, which is three rows. Two things to change:

1. `ts.png` should be **256×48**.
2. In `gfx/gfx.spt`, change `METATILES ts0, 0, 0, 16, 2` to `METATILES ts0, 0, 0, 16, 3`. Those last two numbers are columns and rows.

And reimport the tileset in Aportador, so the new ones show up in the palette.

If you come from the Spectrum you'll be wondering what the punishment is for using 48 instead of 16. There's none: maps take the same. Here each square is a whole byte and there's cartridge to spare.

## The colours

The Master System has 64 colours. Each one is a mix of red, green and blue, and you can pour none, a bit, quite a bit or a lot of each. That is, **0, 85, 170 or 255**:

![The 64 colours](../es/img/02_paleta.png)

Here you have [the same 64 colours in a tiny png](../es/img/paleta_sms.png), to open in your drawing program and poke with the eyedropper.

What if you use a colour that isn't there? Nothing blows up: the converter swaps it for the closest of the 64. In fact Lala's graphics were drawn with the NES colours, which is why that dark blue in the background looks a little bit greener on the console. It doesn't matter to begin with. For a gaem of your own, draw straight with these colours and you'll save yourself some surprises.

### Sixteen and not one more

The background has **one palette of 16 colours for the whole screen**. Not per tile nor per character: 16 in total, counting the tileset and the font.

Lala uses 15. Remember what came out when building?

```
smsgfx:  122 bg tiles,  112 sprite tiles; palette 0:  15 colours, palette 1:  14 colours
```

`palette 0` is the background's, and `palette 1` is the sprites'. So we have room for one more colour. What happens if we go over? We tried: we painted a rainbow on an unused tile, and `smsgfx` said this:

```
Warning: background palette full: (170,0,255) ( 32 px) -> (255,85,170)
Warning: background palette full: (255,170,0) ( 32 px) -> (170,85,0)
Warning: background palette full: (0,255,0) ( 32 px) -> (0,170,0)
…
```

It's quite clear: that purple, which showed in 32 pixels, didn't fit, so it was swapped for a pink. **It always sacrifices the least used colours**. If you see these warnings the gaem works, but some drawing won't have the colours you painted. Find those pixels and fix them yourself, with more love than the machine.

There's a little gift. If **all** the colours in an 8×8 bit of background are also in the sprite palette, `smsgfx` uses that one and spends no room in the background's. It does it on its own. Meaning that if you repeat colours between scenery and creatures, they go further.

## What goes on underneath

You don't need this in order to draw, but it will explain what `122 bg tiles` means.

16×16 tiles are too big for the console: it works with little **8×8** squares, which we'll call **patterns**. So each of our tiles is cut in four:

![A tile is four patterns](./img/02_patrones.png)

Patterns go to **VRAM**, where 448 of them fit, and background and sprites have to live together. The template shares it out like this:

![Lala's VRAM](./img/02_vram.png)

Do the maths: 32 tiles times 4 is 128 patterns. But Lala's tileset only takes 58! That's because `smsgfx` **stores repeated patterns just once**, and as the console can flip the background (not the sprites, but the background yes), it also makes use of those which are the same when **mirrored**, sideways or upside down.

What does this mean for you?

* Empty tiles cost nothing.
* A symmetrical block is cheaper than one which isn't. Tile 5, for instance.
* Don't obsess over it. You have 256 patterns for the background, minus 64 for the letters: 48 tiles fit even if nothing is repeated.

If one day you go over, `smsgfx` will put its foot down and let you know.

## `gfx.spt`: assembly instructions

And how does `smsgfx` know that the tiles are in `ts.png` and are 16×16? Because we tell it in `gfx/gfx.spt`. This is the background part:

```
# The font: 64 characters (ASCII 32..95), tiles 0..63
OPEN font.png
CHARSET font, 0, 0, 32, 2

# The tileset: 16 x 2 metatiles of 16x16 pixels. Tiles 16, 17 and 18 are only
# for Aportador: it draws the refills, objects and keys with them
OPEN ts.png
METATILES ts0, 0, 0, 16, 2
```

It nearly reads like a recipe:

* `OPEN` opens a picture. Everything that comes next is taken from it.
* `CHARSET` cuts 8×8 characters: from pixel (0, 0), 32 columns and 2 rows. It's the font.
* `METATILES` cuts 16×16 tiles: from pixel (0, 0), 16 columns and 2 rows. `ts0` is the name it will have later in the code. Here 16×16 tiles are called *metatiles*, so as not to mix them up with the small ones.
* Lines starting with `#` are comments.

The rest of the file is about sprites, and we'll leave it for chapter 4. You can run the converter by hand, without building the gaem, to see quickly how you are doing with colours and room. From your `gfx` folder:

```
    > ..\..\..\tools\smsgfx.exe gfx.spt      (Windows)
    $ ../../../tools/smsgfx gfx.spt          (Linux)
```

## Down to business: getting your hands dirty

Enough theory. Three little things, from less to more.

### 1. Painting the castle green

Open `gfx/ts.png` and, **only in tiles 1 and 2** (the light bricks), change these two colours:

| Before | After |
|---|---|
| 0, 235, 219 | 170, 255, 0 |
| 0, 139, 139 | 0, 170, 0 |

Save, go to `dev`, run `build` and look:

![Lala in a green castle](../es/img/02_verde.png)

The whole castle, on every screen, by changing two tiles. This is why tiles are cool. And notice that we used a lime and a green that were already in the weeds, so we are still at 15 colours.

### 2. Cursed pots

Now we don't touch the drawing, only the behaviour. In Aportador, right click on the pot (tile 12), untick `4: plataforma` and tick `1: mata`. Save the project.

Build and throw yourself onto a pot:

![Lala and the cursed pot](../es/img/02_vasija.png)

On the left, Lala about to touch it with 5 lives. On the right, 4, and back in the last safe place. The drawing is the same, the map is the same, and the gaem is another one. It's also a dirty trick, as the pot looks so kind. Don't do this in your gaems. Or warn people.

Put it back to platform when you get tired.

### 3. Your own tileset

Take `ts.png` and paint over it. But use your head: if you keep each thing in its place (ground where there's ground, spikes where there are spikes) **the map will still work**, and you'll see your tileset on thirty screens without having drawn a map. Change a couple of tiles, build, look, and carry on. Don't paint all sixteen in one go.

If you can't draw, there are heaps of our tilesets in `games/` and in the examples of [**MK1_NES**](https://github.com/mojontwins/MK1_NES). Cut and paste. That's what they are for.

## How the others do it

![Tilesets from the example gaems](./img/02_tilesets_juegos.png)

* **Sgt. Helmet** is seen from above, so the first thing there is several kinds of floor. Rocks, fences and walls are obstacles. It spends tiles on one-off things, like the computer you have to blow up, and the motorbike. With 48, it can afford to!
* **Cheril the Writer** uses the second row for **variants** of the first: the same floor with a snail, with a pebble… Sprinkle a few and the scenery stops looking like wallpaper. The lava in the middle of the first row is really quicksand, and it changes colour by itself. We'll get there.
* **Espitene** is proof that with two reds and a checkerboard you have a world with personality. And that cloud takes two tiles.

## Grandpa's advice

* **Start with the essentials**: empty, ground, wall and spikes. With four tiles you can already make a map.
* **Make the background stand apart**. Darker, with less contrast, with less detail. We said it before, but it's the most important thing.
* **Try them together**. A tile can be lovely on its own and horrible when repeated twenty times. Paste a 4×4 patch of it in your program and see if it makes strange patterns.
* **Save a couple of colours** for later. You always need them.

## Summing up

* The tileset is in `gfx/ts.png`: 16×16 tiles, 16 per row, up to 3 rows.
* Behaviours are set in **Aportador**: right click on the palette.
* There are 16 colours for the whole background, letters included, out of the console's 64.
* `smsgfx` converts, saves room and complains. Read what it says.

In the next chapter we'll put the tiles on the wall.

[← Chapter 1: Introduction](./tutorial-ch01.md) · [Index](./README.md) · [Chapter 3: Maps →](./tutorial-ch03.md)
