# Chapter 12: Scrolling

## Let it move

**MK1** gaems have always gone screen by screen. You leave by the right, blackout, new screen. It has its charm, and on the Spectrum there was no other way.

But the Master System can move the background on its own. It's one of the things it does best. So **MK1_SMS** can stick screens together and have the camera follow Lala.

How much programming does it take? None. Build like this:

```
    > build.bat scroll
```

On Linux, `./build.sh scroll`. You get another ROM, `lala_scroll.sms`. Open it and take a walk.

![Scrolling](./img/12_scroll.png)

It's the same map, the same creatures and the same code. Seriously.

## Sections

The castle has 6×5 screens, and the Master System isn't too fond of moving the background in both directions at once. So we split the map in **sections**. A section is a group of screens in a straight line:

* **in a row**, and then it scrolls horizontally;
* **in a column**, and it's vertical;
* or **a screen on its own**, which stays still, as always.

Inside a section, the camera follows you. Going from one to another there's a fade, as before.

Sections are drawn with letters in `sections.txt`, in your gaem's folder. One block per map, one letter per screen, and **the same letter is the same section**:

```
map level0.map
AAFGHI
BBFGJJ
CCFGKK
DDFGLL
EEFGMM
```

And this is what it means, on top of the castle:

![The castle's sections](../es/img/12_secciones.png)

Five floors in the left wing, from `A` to `E`. Two towers, `F` and `G`, which run from top to bottom. Four floors in the right wing. And two separate rooms, `H` and `I`, which are the attics.

It's not random. A castle has corridors and it has towers, and sections **tell the shape of the place**. You walk along a corridor, and you climb a tower.

### The rules

* A section is **a straight line**, with no gaps. If you make an L, the converter refuses.
* A letter that shows up only once is a still screen. You can also use a dot, `.`
* It can be as long as you like.
* In the map's name, write the `.map`, even if you use the `.apor`. It's the one `apor2sms` makes.

When you change the map size in Aportador, remember to change this drawing too. If they don't match, you'll be told when you build.

### With several levels

There are two maps in the gaem from chapter 11, so you need two blocks. The park is four screens in a row:

```
map level1.map
AAAA
```

Letters start again in each map. And in `levelset.h`, the second column for the two section lists:

```c
	const unsigned char * const l_sec_room [] = { MAP_00_sec_room, MAP_01_sec_room };
	const unsigned char * const l_sec_info [] = { MAP_00_sec_info, MAP_01_sec_info };
```

## The camera

The camera isn't glued to Lala. There's an area in the middle where you can move without anything moving, and only when you leave it does the camera come after you:

![The dead zone](./img/12_camara.png)

It's called the **dead zone**, and it's there because a camera that moves with every little step makes you dizzy. Especially when jumping: if the background went up and down with every jump, we'd have to hand out paper bags.

If you want it different, add these to `config.h`. They are screen pixels:

```c
#define SCROLL_ZONE_LEFT		96		// In horizontal ones
#define SCROLL_ZONE_RIGHT		144
#define SCROLL_ZONE_TOP			64		// In vertical ones
#define SCROLL_ZONE_BOTTOM		104
#define SCROLL_MAX_SPEED		3		// Pixels per frame, at most
```

Those are the values used if you write nothing. If Lala is rushing to the right, the player wants to see what's coming from the right: lower the first two and there will be more room ahead, even if it's lost on the way back.

`SCROLL_MAX_SPEED` has to be greater than the fastest Lala moves. It's 2 pixels per frame when walking and 4 at full fall, and that's why the camera lags a tiny bit on long falls. If it bothers you, lower `PLAYER_VY_FALLING_MAX`.

## Designing for scrolling

Here comes the good bit. The fact that it builds first time doesn't mean it **works** first time.

### You can see next door

Screen by screen, each one is a closed room and each change is a surprise. With scrolling, you see things coming. It's fairer and plays faster, but the surprises are gone.

And the other way round: a creature that was placed to catch you on the way in can now be seen from afar, strolling for nobody. Go over them.

### The seams

Before, there was a fade between one screen and the next, and it didn't matter if they didn't quite go together. Now you see them **side by side**. If the floor is brick in one and stone in the other, the seam shows.

Run `Mapa > Comprobar bordes de pantalla` (*check screen edges*) in Aportador, and look at the map from afar, at the lowest zoom. If it looks like a place, you're doing well. If it looks like thirty postcards, there's work to do.

### Six creatures

The engine handles the enemies in **both** visible screens at once. Six instead of three. It's still a machine from 1985: if both are packed with ghosts, it may drop a frame or two. In the castle, with the creatures it has, it's smooth.

### The left edge

In horizontal sections there's a strip of 8 pixels on the left which you can't see. It's the curtain behind which the console draws the column that's about to show. Nearly all Master System gaems do it. Look for it and you won't be able to unsee it.

## What changes inside

If you wrote hooks, nearly all of them will keep working. `n_pant` is the screen Lala is in, `prx` and `pry` her place inside it, and coordinates are still **that screen's**, as always. The engine takes care of putting everything where it belongs.

Four things to know:

* `on_entering_screen.h` runs when going from one screen to another, even if there's no fade.
* `map_renderer_customization.h` runs for each screen that **comes into the window**, before Lala gets there. In it, `n_pant` is the screen being put together.
* If you draw a sprite of your own, its Y has to go through `scr_y ()`, which turns it into the one on screen. Whatever is fixed, like the clock from chapter 9, is drawn as is.
* In horizontal sections, Lala's stars disappear when they get to the edge of her screen. In vertical ones they go on to the next.

And there are a couple of things scrolling can't do, like the blades from the map (`CHAC_CHAC_FROM_MAP`). If you turn one of them on, the compiler will tell you.

## What if I only want scrolling?

The template makes both versions so you can compare them. When you decide on scrolling, set the mode for good. In `build.bat`, change

```
set VARIANT=
```

to

```
set VARIANT=-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL
```

In `build.sh` it's `VARIANT="-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL"`. And you don't need to type `scroll` any more.

If your map is **just one screen wide** and you want all of it to be vertical, there's a simpler mode, with no sections: `MAP_SCROLL_VERTICAL`. It's Sgt. Helmet's, and we'll see it in the next chapter.

## Down to business

### 1. Draw your sections

Take the castle and split it another way. All in rows, for instance:

```
AAAAAA
BBBBBB
CCCCCC
DDDDDD
EEEEEE
```

Build and play. It's a different gaem: the towers turn into a pile of floors, and climbing them is one fade after another. Better? Worse? You now have what it takes to decide.

### 2. The tower

Make a 1×6 map, all of it a single section, and go up. With a trampoline here and there and balls falling. That's a whole level already.

### 3. Breathe

Put a screen on its own between two long sections, with a potion and no creatures. The fade, which used to be a nuisance, is now good for something: it says "rest, you've made it".

## Summing up

* `build.bat scroll` and `sections.txt`. That's all.
* One letter, one section. In a straight line.
* Row, horizontal. Column, vertical. On its own, still.
* Sections tell the shape of the place.
* Go over creatures and seams, as everything shows now.

With this, Lala Prologue is finished: cover, music, its own rules, two levels and scrolling. Congratulations. From now on it's odd things, and the first is to look at our characters from above.

[← Chapter 11: Several levels](./tutorial-ch11.md) · [Index](./README.md) · [Chapter 13: Genital view →](./tutorial-ch13.md)
