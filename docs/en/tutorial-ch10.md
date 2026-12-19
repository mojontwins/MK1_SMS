# Chapter 10: More creatures and more stuff

## The zoo

Lala walks around her castle dodging three kinds of creatures that come and go. That's fine to begin with. But the engine carries ice, trampolines, ladders, ghosts, saws, cannons and a few things more inside, and all of it is **off**.

In this chapter we open the door. And as there's no more room in the castle, we'll get a new map: **Lala's amusement park**. It's four screens, with the contraptions in the first two and the creatures in the other two.

![The park](./img/10_parque.png)

## Setting up the park

Make a copy of the template in `games/parque`, as in chapter 1, so as not to spoil your castle. We left the drawings and the map for you in [`docs/es/ejemplos/cap10`](../es/ejemplos/cap10):

| File | Copy it to | What it is |
|---|---|---|
| `ts.png` | `gfx/ts.png` | The tileset with a third row: the frame from chapter 7 and **seven new tiles** |
| `ss.png` | `gfx/ss.png` | The usual sprites, and the new ones below |
| `parque.apor` | `map/level0.apor` | The map |

In `gfx/gfx.spt`, the tileset now has three rows:

```
METATILES ts0, 0, 0, 16, 3
```

And in `dev/assets/levelset.h`, have it start in screen 0 and make 4 lollipops enough:

```c
	const unsigned char l_scr_ini [] = 			{ 0 };
	const unsigned char l_ini_x [] = 			{ 1 };
	const unsigned char l_ini_y [] = 			{ 11 };
```

```c
const unsigned char l_player_max_objects [] =	{ 4 };
```

(The starting position shows up twice in the file. The good one is the second.)

If you build now you'll see the park, but dead: the ice doesn't slide, the ladder doesn't climb, and there isn't a single creature. Let's turn the lights on.

## The contraptions

A contraption is a plain old tile with two things: a **behaviour**, and a **switch** turned on in `config.h`. These are the seven in the example, each with its own:

![The new tiles, with their number and their behaviour](./img/10_tiles.png)

The behaviours are already set in the `.apor`. In your maps, right click on the tile in Aportador's palette, as in chapter 2.

Turn all of this on in section **II**:

```c
#define ENABLE_SLIPPERY
#define ENABLE_CONVEYORS
#define ENABLE_TRAMPOLINES
#define ENABLE_LADDERS
#define ENABLE_BREAKABLE
#define BREAKABLE_BREAKING				3
#define ENABLE_TILE_GET
```

Each one is in its own place, apart from the others. Find them with your editor's search. And now, one at a time.

### Ice

It's slippery. How much is up to `PLAYER_AX_ICE` and `PLAYER_RX_ICE`, which are like the ones in chapter 6 but only count on ice.

### Conveyor belts

40 takes you left and 41 right, at the speed in `PLAYER_VX_CONVEYORS`. The one high up in the first screen wants to throw you off.

### Trampoline

Just step on it and you are launched, and without touching anything you go up **nearly nine tiles**. It's the only way to get the first lollipop: get on the trampoline and pull to the left.

### Ladders

You go up and down with the d-pad. Lala has to be **completely** in front of the ladder, and that's why there are two columns side by side in the park. Just one works too, but then people have to be precise, and players don't find it funny to be precise while something is chasing them.

The last tile of the ladder is also a floor: when you get to the top you stand on it.

### Breakable blocks

They take `BREAKABLE_LIFE` hits. `BREAKABLE_BREAKING` is the tile you see for a moment while they break, and `BREAKABLE_ERASE` the one that's left afterwards. To break them you need something to do it with, and that's coming soon.

### Candy

These are tiles you pick up as you go past, like the coins of old. The advantage over hotspots is that you can have **as many as you like**. The catch is that the engine doesn't count them: it lets you know in `my/on_tile_got.h` and you're on your own.

Let's give a life for every ten. In `extra_vars.h`:

```c
unsigned char candy;
```

In `extra_inits.h`, `candy = 0;`. And in `on_tile_got.h`:

```c
++ candy;
if (candy == 10) {
	candy = 0;
	++ plife;
	sfx_play (SFX_USE, 0);
}
```

If you leave the screen and come back, the candy is there again. To avoid that, turn on `PERSISTENT_TILE_GET`.

### And boxes

There are none in the park, but the engine knows how to move them. Turn on `PLAYER_PUSH_BOXES` and give behaviour **11** to tile **14**. It has to be 14, no two ways about it. That tile can be pushed, and stops if there's something behind it. It doesn't fall: if you take it off the edge it stays there floating, very dignified.

## The creatures

The new drawings are under the usual ones in `ss.png`:

![The new sprites](./img/10_bichos.png)

They have to be cut. In `gfx/gfx.spt`, right **before** the `HUD` part:

```
SPRITES ssfa, 0, 56, 2, 2, 2, 1, 0, 0 FLIPPED
SPRITES ssbi, 32, 56, 2, 2, 6, 1, 0, 0
SPRITES ssca, 0, 72, 2, 2, 5, 1, 0, 0
SPRCHARSET tiros, 0, 88, 2, 1
```

The ghost looks both ways, hence `FLIPPED`. The others don't, as they are symmetrical or don't care, and that saves patterns. `SPRCHARSET` is for the tiny 8×8 drawings: a star and a ball, which will be the bullets.

### The table

Now, in `metasprites.h`, we add them to `spr_enems0`. Remove the end of the table and put this. Mind the comma which appears after the platform:

```c
	ssen_06_a, ssen_07_a, 0, 0, ssen_06_b, ssen_07_b, 0, 0,		// 4 (platform)
	ssfa_00_a, ssfa_01_a, 0, 0, ssfa_00_b, ssfa_01_b, 0, 0,		// 32: ghost
	ssbi_00, ssbi_01, ssbi_03, ssbi_02,							// 40: saw, cauldron, cloud
	ssbi_04, ssbi_04, ssbi_02, 0,								// 44: ball, ball, cloud
	ssca_01, ssca_02, ssca_03, ssca_04,							// 48: cannons
	ssbi_05, ssca_00, 0, 0										// 52: skull
};
```

The numbers in the comments are the important thing. The first four rows are the usual creatures, eight per row: 0 to 31. So the ghost starts at **32**. We call that the **base**, and you have to tell the engine about it:

```c
#define ENABLE_FANTY
#define FANTY_BASE_SPRID				32

#define ENABLE_SAW
#define SAW_BASE_SPRID					40

#define ENABLE_PEZONS
#define PEZONS_BASE_SPRID				52

#define ENABLE_CATACROCKS
#define CATACROCK_BASE_SPRID			44

#define ENABLE_STEADY_SHOOTERS
#define STEADY_SHOOTERS_BASE_SPRID		48
```

Same as before: they are all in the file, in their section, and you just have to remove slashes and change numbers.

If one day you see garbage instead of a creature, you know where to look: **the base doesn't match the table**. It's always that.

Build and take a walk. And now let us introduce them.

### The ghost (type 6)

We call it **fanty**. It flies and comes after you, but with inertia: it overshoots, comes back, and overshoots again. It's impossible to shake off and terribly easy to dodge if you don't stop.

In Aportador, one point is enough: put start and end in the same square. It doesn't use the attribute.

`FANTY_MAXV` is its speed and `FANTY_A` its reflexes. With `FANTY_COLLIDES` on, which is how it comes, it bounces off the walls. If you turn it off it goes through them, like any decent ghost. If all that chasing seems too much, change `ENABLE_FANTY` to `ENABLE_HOMING_FANTY`, and it will only come after you when you get close.

### The saw (type 8)

It comes out of a hiding place, travels its path, hides, goes back underneath, and starts again. **While it's hidden it does nothing.**

The path goes where **the hiding place** goes, and the attribute says which way it peeks out: with **0** upwards (or to the left, if the path is vertical) and with **2** the other way round.

What covers the saw is a drawing that travels with it, cell 42 (`ENEMS_OCCLUDING_CELL`). Normally you'd put a square in the colour of the ground. As we have a witch, we put **a cauldron**. It's a cauldron with a saw inside. Don't ask.

### The skull (type 9)

It jumps from its spot, lands on its spot and waits. Among friends, **pezones** (*nipples*), because of a gaem from long ago. It uses the same cauldron as the saw.

Just one point here too. The attribute is the extra wait, in steps of 8 frames: the 4 in the park is 32 frames, added to the 50 in `PEZON_WAIT`. `PEZON_THRUST` is the strength of the jump.

### The ball (type C)

It falls from the start to the end of its path, breaks, and starts again. The attribute is how long it waits at the top, in steps of 32 frames. With 3, a bit under two seconds.

Put the end **on the ground**. The engine doesn't check for ground: the ball breaks where you tell it to, even in mid-air.

### The cannon (type 5)

It doesn't move: it shoots. Which way is given by the direction of the path, so put the end a couple of squares towards where you want it to shoot. The four cells are left, up, right and down, in that order.

The attribute is the time between shots, in seconds, **plus one**. With a 1, one every two seconds.

The bullets, which are called **cocos** (*coconuts*), use the sprite you tell them to:

```c
#define COCO_PATTERN					(TIROS_FIRST + 1)
```

`TIROS_FIRST` comes from that `SPRCHARSET tiros` (*tiros* is *shots*) in `gfx.spt`, and the `+ 1` is the second drawing, the pink ball. If you don't change this, bullets will show up with whatever drawing happens to be there.

### And the others?

Pursuers, blades, monococos, boioiongs, scripted creatures… They are all in the [table of types in the manual](./config.md#the-types), and they are turned on in exactly the same way: switch, cells in the table, and base.

## Lala hits back

Enough putting up with it. Lala is a witch, so she's going to shoot stars with **button 1**:

```c
#define PLAYER_CAN_FIRE
#define BULLET_PATTERN					TIROS_FIRST
```

And now creatures can die. As we now have a **cloud** in cell 43, which is `ENEMS_EXPLODING_CELL`, we can turn off the flickering and have them explode as they should:

```c
//#define ENEMS_FLICKER
```

![Star, cauldron, cloud](../es/img/10_disparo.png)

Things you can adjust, all in the [manual](./config.md#fists-and-bullets):

* `ENEMS_LIFE_GAUGE`, how many hits they take. If the ghost should be tougher, `FANTY_LIFE_GAUGE`.
* `PLAYER_FIRE_RELOAD`, to have to wait between shots.
* `PERSISTENT_DEATHS`, so that the dead don't come back.

And if shooting seems too cheap, put a limit:

```c
#define MAX_AMMO						20
#define INITIAL_AMMO					5
#define AMMO_REFILL						10
#define HOTSPOT_TYPE_AMMO				4
```

That's 20 stars at most, you start with 5, and there's a type 4 hotspot which gives you 10 more. Remember to give it a drawing in `spr_hs`, as we did with the potion in chapter 9.

## In moderation

Now that the zoo is open, it's tempting to put everything in the first screen. Don't.

* **Introduce them one by one.** The first time a cannon shows up, have it on its own, and let people see it shoot before it can hit them.
* **Then pair them up.** A cannon is boring. A cannon that shoots right where the skull jumps is a problem, and problems are the fun part.
* **Everything takes room.** The park is at 146 background patterns out of 256, and around 170 for sprites. Watch what `smsgfx` tells you when building.
* Sprites can be drawn **eight per line**. If you put three creatures at the same height, with Lala and a couple of bullets, some will flicker. That's not us, that's the Master System.

## Down to business

### 1. An ice screen

Put ice in the castle, somewhere you have to brake in time. The one in chapter 6 was the whole castle polished. This is much worse, because the player gets confident.

### 2. The lift

Make a vertical gap with ladders on one side and balls falling on the other. The player has to choose when to cross.

### 3. Your own creature

Take the skull and paint it as something else: a frog, a little devil, a slice of toast. They all jump just as well. By changing just the drawing and two numbers, you have a creature nobody has ever seen.

### 4. The park, finished

Get all four lollipops. It can be done, we checked. The second takes a ladder and a jump. The fourth takes the ghost looking the other way.

## Summing up

* A contraption is **behaviour** plus **switch**.
* A creature is **switch**, **cells** in `spr_enems0`, and **base**.
* If you see garbage, the base doesn't match.
* The **type** says what it is, the **path** says where, and the **attribute** whatever each one makes of it.
* One by one, then in pairs.

We have a castle and we have a park. What if they were the same gaem?

[← Chapter 9: Hooks](./tutorial-ch09.md) · [Index](./README.md) · [Chapter 11: Several levels →](./tutorial-ch11.md)
