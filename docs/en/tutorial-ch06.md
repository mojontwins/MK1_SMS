# Chapter 6: `config.h`

## The dashboard

We have graphics, a map and creatures. Now it's the engine's turn. In this chapter we'll open `dev/config.h`, which is where you decide **which parts of the engine go into your gaem and how they behave**.

Open it. It's over seven hundred lines. Easy now: you don't have to fill them in. Most stay as they are, many are things your gaem doesn't use, and the ones you'll really be fiddling with fit on a napkin.

They are all lines like this one:

```c
#define PLAYER_LIFE 			5		// Max life (you start with it, too)
```

We call them **directives**, and there are two kinds:

1. **Those with a value**, like that one. You change the number and that's it.
2. **Switches**, with no value. They are on if the line is there, and off if it has `//` in front:

```c
#define PLAYER_HAS_JUMP				// On: Lala jumps
//#define PLAYER_HAS_JETPAC			// Off: Lala has no jetpac
```

To turn one on, remove the two slashes. To turn it off, put them back. Never delete the line, as you'll miss it tomorrow.

Whatever is off **takes nothing**. No ROM, no RAM, no time. The compiler doesn't even look at it. That's how the engine can do so many things and still fit in a cartridge.

Here we tell you about what Lala uses and what nearly everybody changes. The rest, directive by directive, is in the [**`config.h` manual**](./config.md). It's not to be read in one go, it's to look things up.

## How it's organised

| Section | What's there |
|---|---|
| **I. General** | Map, lives, when you win, hotspot types, map format |
| **II. Engine type** | The big stuff: collisions, special tiles, creatures, bullets, items, and whether you jump, fly or swim |
| **III. Screen** | The HUD and the texts |
| **IV. Movement** | Speeds, jumps, gravity, animation cells, music and sound effects |

If a comment starts with `SMS:`, it's about something which is different on the Master System than on the NES.

## Life

```c
#define PLAYER_LIFE 			5
#define PLAYER_REFILL			1
```

How much life you start with, and how much each potion gives you. And if you added `LIMIT_LIFE` in chapter 5, the life you start with is also the cap.

Here's a detail which people ask about later in forums: the gaem ends when you get hit **while at zero**. So with a 5 you can take five hits and you are killed by the **sixth**. If you want three hits and out, write a 2.

### And what happens when you get hit?

Three switches decide that:

```c
#define DIE_AND_RESPAWN						// If defined, dying = respawn on latest safe.
	//#define DIE_AND_REENTER				//     ... also, reenter screen on death
	//#define DIE_AND_REINIT				//     ... or start the level over!
#define PLAYER_FLICKERS 			100		// If defined, collisions make player flicker for N frames
```

| What you turn on | What happens |
|---|---|
| `DIE_AND_RESPAWN` | Everything stops for a second and Lala goes back to the **last safe place she jumped from**. It's what we have now |
| `DIE_AND_RESPAWN` and `DIE_AND_REENTER` | The screen is entered again too, and creatures start from their places |
| `DIE_AND_RESPAWN` and `DIE_AND_REINIT` | You start **the whole level** again, with whatever life you have left. Old school spite |
| None, and `PLAYER_BOUNCES 16` | You stay put: you take the hit, bounce off, and carry on |

`PLAYER_FLICKERS` is the short while in which Lala flickers and can't be hit again. It's in gaem frames, and there are 50 in a second: 100 is two seconds. **Don't remove it**: without that breather, a single creature can eat three lives without letting go.

## When do you win?

The engine checks these things **in this order**, and goes with the first one which is on:

1. `WIN_LEVEL_CUSTOM`: you win when you say so, by programming it. We'll see it in chapter 9.
2. Scripting, if you use it.
3. `PLAYER_MAX_OBJECTS`: you win when you carry that many items. It's ours.
4. `SCR_END`: you win when you get to a place.

It goes with the first, **it doesn't add them up**. If you want "get 24 lollipops *and* reach the exit", that's a job for the first.

Notice that in `config.h` the winning conditions don't have numbers, but things like `(l_player_max_objects [level])`. That's because each level can ask for its own. The numbers are in `dev/assets/levelset.h`, which you already visited in chapter 5.

## Moving Lala

This is the most rewarding part of the whole file. You change a number and it's a different gaem. Let's go to section **IV**.

Positions and speeds are in **64ths of a pixel**. It sounds odd, but that's how you can move at one pixel and a quarter per frame without using decimals, which give the Z80 a tummy ache. The rule: **64 is one pixel per frame**, and as there are 50 frames per second, **64 is 50 pixels per second**.

### Horizontally

```c
#define PLAYER_VX_MAX			128		// Max. horizontal speed
#define PLAYER_AX				8		// Horizontal acceleration
#define PLAYER_RX				8		// Horizontal friction
```

* `PLAYER_VX_MAX`: top speed. 128 is 100 pixels per second, that is, a bit over 6 tiles.
* `PLAYER_AX`: the speed gained each frame while you press. If it's small, it's hard to get going.
* `PLAYER_RX`: what is lost each frame when you let go. If it's small, you slide.

![Three ways to walk](./img/06_frenada.png)

This is Lala walking for 0.8 seconds and letting go of the d-pad, measured in the emulator with three configurations. With **128 and 128** she starts and stops dead, like a robot. With **2 and 1** it's a skating rink. The stock **8 and 8** has a tiny bit of inertia: she stops in less than a tile.

### Vertically

```c
#define PLAYER_VY_FALLING_MAX	256		// Max. velocity when falling
#define PLAYER_G				16		// Gravity
#define PLAYER_VY_JUMP_INITIAL	64
#define PLAYER_VY_JUMP_MAX		256		// Max. velocity when jumping
#define PLAYER_AY_JUMP 			16		// Jumpin acceleration
```

Jumping works like this: when you press, Lala takes off with `PLAYER_VY_JUMP_INITIAL`, and while you **keep pressing** she gains thrust, for 16 frames at most. That's why a tap is a tiny hop. As soon as you let go or the thrust runs out, gravity rules: `PLAYER_G`.

![Jump heights](./img/06_saltos.png)

This one's measured too. With the stock values, Lala goes up **55 pixels**, which is 3 tiles and a bit. This is what happens if you change **just one thing**:

| Change | Height | In the air |
|---|---|---|
| Stock | 55 pixels | 1 second |
| `PLAYER_G` to 8 | 74 | 1.5 seconds |
| `PLAYER_G` to 24 | 48 | 0.8 seconds |
| `PLAYER_AY_JUMP` to 12 | 38 | 0.8 seconds |
| `PLAYER_VY_FALLING_MAX` to 128 | 55 | 1.2 seconds: she floats down |

See why we told you in chapter 3 to measure the jump **before** making the map? With gravity at 24, Lala has 0 pixels to spare when climbing 3 tiles. She won't make it. And the map is full of 3 tile climbs.

### Another kind of jump

If you turn on `PLAYER_JUMP_TYPE_MK2`, you get the **MK2** jump: it takes off with full strength at once, and slows down if you let go. It's more nervous, and small hops are easier to control. It's the one Espitene uses. It has its own constants, the ones with `MK2` in their names, and the `PLAYER_VY_JUMP_*` above no longer count.

Try both. There's no right answer here: there are different thumbs.

### What if it doesn't jump?

At the end of section **II** you choose the vertical movement engine:

| Directive | What it does |
|---|---|
| `PLAYER_HAS_JUMP` | Jumps with button 2. Lala's |
| `PLAYER_HAS_JETPAC` | Goes up while you press button 2 |
| `PLAYER_AUTO_JUMP` | Jumps by itself, always, each time it touches the ground |
| `PLAYER_SWIMS` | Floats upwards, and sinks with down or button 2 |

You can turn on **several** and switch between them mid-gaem. If there's more than one, it starts with the first one in the table. In chapter 9 we'll have Lala drink something and fly away.

## Handing it out

Lala is no match for the creatures. There are half a dozen ways to fix that in section **II**, and the simplest is this one:

```c
//#define PLAYER_STEPS_ON_ENEMS				// If defined, stepping on enemies kills them
```

Remove the slashes, build, and jump on a spider:

![Lala stepping on a spider](../es/img/06_pisar.png)

The spider flickers for a moment and disappears, and Lala bounces. If you enter the screen again, there it is: for it to stay dead you have to turn on `PERSISTENT_DEATHS` too.

Punches, kicks and bullets are left for chapter 10, as they need new drawings.

## When it won't compile

Some directives depend on others, and sooner or later you'll turn on one which needs something that isn't there. The compiler will complain, and not nicely:

```
fatal error: Unknown symbol: pkilled
```

`Unknown symbol` means "you are talking about something which doesn't exist". Don't mind the file it mentions, which belongs to the engine and is fine. Look **at the name** and think about the last thing you touched. In this case, somebody turned on `KILLED_X`, which counts dead creatures in the HUD, in a gaem where creatures don't die.

These are the most common couples:

| If you turn on… | you also need… |
|---|---|
| `KILLED_X` | A way to kill, for instance `PLAYER_STEPS_ON_ENEMS` |
| `MAX_AMMO` | `PLAYER_CAN_FIRE` and `HOTSPOT_TYPE_AMMO` |
| `ENABLE_TIMER` | `TIMER_START_ON`, or it won't do anything |
| `ENABLE_TEXT_BOX` | The drawings for the frame. Chapter 7 |
| `ENEMS_MOVE_ASM` | `PLAYER_STEPS_ON_ENEMS`, `PLAYER_CAN_FIRE` or some other way to kill |

We tried **all of them**, turning them on one by one, and what each one needs is written down in the [manual](./config.md).

A piece of advice worth the whole chapter: **change one thing, build and test**. Change another, build and test. If you turn on seven at once and it doesn't compile, you had it coming.

## Testing quickly

You don't need to cross the castle to see if screen 19 works. We saw it in chapter 1:

```
    > build.bat -DTEST_SCR_INI=19 -DTEST_INI_X=2 -DTEST_INI_Y=3
```

And there's a house cheat: **up + button 1 + button 2** at the same time, and you skip the level. It's very handy to see the ending. If you don't want anybody to find it in the version you are going to hand out, turn it off before publishing:

```c
//#define ENABLE_CHEAT
```

Or leave it. Finding cheats was also part of the fun.

## Down to business

### 1. Lala on the Moon

```c
#define PLAYER_G				8
#define PLAYER_VY_FALLING_MAX	128
```

Build and take a walk around the castle. You jump 4 and a half tiles and fall like a feather. There are places you couldn't reach before, and there are screens which have become terribly easy. **The map and the jump are the same thing.**

Put it back as it was before going on. Or don't.

### 2. A polished castle

```c
#define PLAYER_AX				2
#define PLAYER_RX				1
```

This is ice everywhere. If you only want it on some tiles, that's what `ENABLE_SLIPPERY` is for, and it's waiting for you in chapter 10.

### 3. Body count

Turn on `PLAYER_STEPS_ON_ENEMS`, and in section **III** remove the slashes from these two:

```c
#define KILLED_X				28		//
#define KILLED_Y				4		// Kills counter character coordinates
```

Build and step on something. The HUD shows the little creature with how many you've got.

### 4. The exit

Let's change the rules: instead of collecting lollipops, you have to **get somewhere**. In screen 5, top right corner of the map, there's a small room behind a lock:

![The exit, behind the lock](../es/img/06_salida.png)

Find this in section **I**. Careful, it's there **twice**. The good one is the second, the one with square brackets, under the `#else`:

```c
	//#define SCR_END				(l_scr_end [level])
	#define PLAYER_END_X			(l_end_x [level])
	#define PLAYER_END_Y			(l_end_y [level])
	#define PLAYER_MAX_OBJECTS		(l_player_max_objects [level])
```

Remove the slashes from `SCR_END` and put them on `PLAYER_MAX_OBJECTS`. If you leave both, lollipops win, because of the order.

The numbers are already in `dev/assets/levelset.h`: screen 5, square 3, 11.

```c
const unsigned char l_scr_end [] = 			{ 5 };
const unsigned char l_end_x [] = 			{ 3 };
const unsigned char l_end_y [] = 			{ 11 };
```

Why 11, if in Aportador it's row 10? Because here Y **starts counting at 1**, just like in the starting position. It's a souvenir from the NES and we all trip on it.

To test it without looking for the key, start inside:

```
    > build.bat -DTEST_SCR_INI=5 -DTEST_INI_X=5 -DTEST_INI_Y=11
```

Walk left, mind the blue thing, and `LO LOGRASTE!!!` (*you made it!*).

## Summing up

* `config.h` says what goes into the gaem. Whatever is off takes no room.
* **64 is one pixel per frame**, and there are 50 frames per second.
* `PLAYER_AX` and `PLAYER_RX` are the personality when walking. `PLAYER_G` and `PLAYER_AY_JUMP`, when jumping.
* You win with the first condition that's on, and they don't add up.
* One thing at a time.

The castle moves the way we want it to. Time to give it a cover.

[← Chapter 5: Placing things](./tutorial-ch05.md) · [Index](./README.md) · [Chapter 7: Title, HUD and texts →](./tutorial-ch07.md)
