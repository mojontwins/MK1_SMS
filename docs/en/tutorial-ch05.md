# Chapter 5: Placing things

## An empty house

We have a castle with lots of charm and some creatures with lots of character. It's time they met. In this chapter we'll place the **enemies**, the **moving platforms**, the **keys** and the **lollipops** around the map.

We'll do it in **Aportador**, the same place where you made the map.

## Enemies

To the engine, an **enemy** is anything that moves by itself. Moving platforms are enemies too, even if they carry you around. It's an inherited name and nobody dares to change it now.

Each screen can have **three, at most**. Platforms included.

You have to say four things about each enemy:

1. The **type**: what it is and which drawing it uses.
2. The square where it **starts**.
3. The square where its stroll **ends**.
4. The **attribute**, which in normal enemies is the speed.

### Types

For now we'll stick to four. The numbers are the lines in the `spr_enems0` table from the previous chapter:

| Type | In Lala | What it does |
|---|---|---|
| **1** | The pink spider | Comes and goes. If it touches you, you lose a life |
| **2** | The blue thing | Same |
| **3** | The green bat | Same, but green |
| **4** | The platform | Comes and goes. You can ride on top |

1 to 3 behave **exactly the same** and only the drawing changes. There are quite a few more types, which chase, shoot or hide, but they have to be turned on and that's for chapter 10.

### The stroll

Normal enemies go from start to end and back, forever. Like office workers.

![Three kinds of stroll](./img/05_trayectorias.png)

* If start and end are in the same **row**, it moves **horizontally**.
* If they are in the same **column**, **vertically**.
* If they share neither, the creature moves **diagonally and bounces** inside the rectangle made by the two squares. This began as a bug in the engine. It looked so good that we promoted it to a feature.

Here's one of the bouncing ones, at three different moments:

![A blue thing bouncing](../es/img/05_diagonal.png)

Enemies **don't care about the scenery**: they go through walls without ruffling their hair. If you don't want a bat to cross a wall, don't put its end on the other side.

**Platforms**, only horizontally or vertically. We make no promises about diagonals.

### Speed

The attribute is the speed, and it has to be **1, 2 or 4**:

| Value | Pixels per second | What for |
|---|---|---|
| **1** | 25 | Calm creatures, platforms in tricky places |
| **2** | 50 | Normal |
| **4** | 100 | Bad temper |

Lala runs at 100, to give you an idea. It's the same on a European console and on an American one, as the engine takes care of evening out the speeds.

Other numbers, no. The engine knows that the creature has reached the end when it's **exactly on** the square. If it moves in odd hops it may skip it, and then it leaves the screen to see the world. If you get it wrong, `apor2sms` will tell you when you build.

## Hotspots

A **hotspot** is a place with something to pick up. There's **one per screen** at most, and it only has a square and a type:

| Type | What it is |
|---|---|
| **1** | Item. In Lala, lollipops |
| **2** | Key |
| **3** | Life. The potion |

As there's one per screen, you have to do your sums **before** drawing the map. With 30 screens you have 30 hotspots, and not one more. Ours are 26 lollipops and 4 keys. And as you win with **24** lollipops, there are two to spare: the player can leave the ones they like least.

That 24 is in `dev/assets/levelset.h`:

```c
// # of objects to finish the level
const unsigned char l_player_max_objects [] =	{ 24 };
```

If you change the number of lollipops in the map, **check this number**. If you ask for more than there are, the gaem never ends. It's a classic.

If you want people to collect **all** of them, you don't need to count. Write `LEVEL0_OBJECTS` instead of the number:

```c
const unsigned char l_player_max_objects [] =	{ LEVEL0_OBJECTS };
```

## Ponedor mode

Open `map/level0.apor` and press **Ponedor** (*the placer*), at the top left (or **F3**). In this mode you can't paint the map, so there's no danger of ruining it by accident. **F2** takes you back to map mode.

![Screen 24 in Ponedor mode](../es/img/05_apor_ponedor.png)

Everything that has been placed shows on top of the map:

* The **square** is where an enemy starts, and the number is its **type**.
* The **circle** is where it ends, and the number is its **speed**.
* The **little drawing in an orange box** is the hotspot, with its type in the corner.

Look at screen 24, bottom left. There's a spider (1) going up and down, a slow bat (3) going left, a platform (4), and a lollipop on the table. And in 25, as a bonus, a blue thing and another spider.

### Adding an enemy

1. Click with the **left button** on the square where it starts. It asks for the type (*tipo*):

![The type](../es/img/05_apor_tipo.png)

2. Now take the mouse to the square where it ends. A line follows you, so you can see the stroll:

![Choosing the end of the stroll](../es/img/05_apor_trayectoria.png)

3. Click, and it asks for the attributes. `n` is the speed. `s1` and `s2` stay at 0:

![The speed](../es/img/05_apor_vel.png)

If you change your mind halfway, **ESC**. Numbers are in hexadecimal, but up to 9 they are the usual ones.

### Changing it or deleting it

To **move it**, drag its start or its end to another square. To change the rest, click on it:

![Editing an enemy](../es/img/05_apor_editar.png)

The **Borrar** (*delete*) button is there too. And if you delete the wrong one, `CTRL + Z`.

### Adding a hotspot

**Right click** on the square, and type the type:

![Adding a hotspot](../es/img/05_apor_hotspot.png)

If there was one in that screen already, **it moves** to the new square, as there can only be one. You can drag it, too. To remove it, right click on it and type 0.

When you finish, `CTRL + S` and build.

## Roll call

Remember the inventory you get when building?

```
apor2sms: ../map/level0.apor: 6x5 screens, 70 enemies, 26 objects, 4 keys, 0 refills
```

Seventy enemies, twenty six lollipops, four keys and no potions. If you want more detail, there's a count by type in `dev/assets/enems0.h`:

```c
#define MAX_ENEMS_TYPE_1_0 22
#define MAX_ENEMS_TYPE_2_0 18
#define MAX_ENEMS_TYPE_3_0 15
#define MAX_ENEMS_TYPE_4_0 15
```

Do the keys match the locks in your map? And the items, the ones you ask for in order to win?

## How to place enemies without making any

(Among your players, we mean.)

* **Never on top of the way in.** The player can't dodge what they haven't seen yet. Enter from every side of the screen and check that you have a second to look.
* **Make it readable.** A creature that comes and goes along a corridor is understood at a glance. Three of them crossing diagonally, no.
* **The prize, where there's something to think about.** A lollipop in the middle of the road is paperwork. A lollipop on a table, with a spider coming down next to it, is a decision.
* **Platforms, with patience.** Check that you can reach them with the jump you have (3 tiles!) and that missing isn't the end of the world.
* **Don't fill every screen.** One without creatures now and then is a gift.
* **Keys, far from their door**, but not so far that people forget about the door.

And then have **somebody else** play, while you stay quiet behind them. It hurts, but that's how you learn the most.

## Down to business

### 1. A blue one that bounces

In screen 24, delete the spider that goes up and down, and put a blue thing in its place: type **2**, from square (1, 1) to (5, 6), with speed **2**. It's the one in the screenshots above, and you've already seen the result: it's the one in the diagonal pictures.

See the difference? A creature moving vertically is a door that opens and shuts. One that bounces is an annoying neighbour.

### 2. Lives for everybody

We said there were two lollipops to spare. Let's swap one for a potion. Go to screen 28 and, with the right button on square (10, 3), put a hotspot of type **3**:

![A potion in screen 28](../es/img/05_pocima.png)

Now there are 25 lollipops and a potion, and you still win with 24. When you take it, the heart goes up by one.

One detail: in the template **there's no cap on lives**. You start with 5, take the potion and have 6. If you'd rather have 5 as the maximum, add this line to `dev/config.h`, under the `PLAYER_REFILL` one:

```c
#define LIMIT_LIFE
```

Look! Your first bit of configuration. There are a few more in the next chapter.

### 3. Populate your map

Did you make the three screen map from chapter 3? Then put:

* In the first, **nothing**. Let people learn to jump in peace.
* In the second, **one** enemy.
* In the third, one enemy, one platform and the prize.

And in `levelset.h`, set how many items are needed to win. Build and play. If you did everything right, you've just made a gaem. A small one, yes, but **with a beginning and an end**, which is more than many people can say.

## Summing up

* Things are placed in **Aportador**, in Ponedor mode (**F3**).
* Up to **3 enemies** (or platforms) and **1 hotspot** per screen.
* Speeds **1, 2 or 4**. Not 3, not 5, not "let's see what happens".
* If start and end aren't aligned, it bounces.
* Look at the inventory when building. Keys, locks and lollipops should add up.

In chapter 6 we finally get into `config.h`. Bring a sandwich.

[← Chapter 4: Sprites](./tutorial-ch04.md) · [Index](./README.md) · [Chapter 6: `config.h` →](./tutorial-ch06.md)
