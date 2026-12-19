# Chapter 1: Introduction

## A Master System? Now?

![Lala Prologue on the Master System](../es/img/01_lala.png)

Now. When else? The Master System is a wonderful console: it has a Z80, which is family, its colours are gorgeous, and there isn't a single tape to fight with. And it fits in your backpack.

If you have made gaems with **MTE MK1** for the Spectrum, plenty of this will ring a bell: tiles, screens, baddies that come and go, a `config.h` the size of a lorry. If you have never made a gaem in your life, even better, as you won't have to unlearn anything. This tutorial starts from scratch and only takes two things for granted: that you can open a command line window, and that you feel like it.

(Yes, *gaem*. In Spanish we write *güego* instead of *juego*, and we have been doing it for so long that it isn't a typo any more, it's heritage.)

Knowing some C helps, but you don't need it to get a gaem up and running. When there's a bit of programming to do we'll warn you, so you can sit down.

## So what is this, exactly?

One thing at a time, for there are many names:

1. **MTE MK1**, also known as **la Churrera** (the churro machine), is our engine for making Spectrum gaems *like churros*: quickly, by the dozen and slightly greasy. It started in 2010 and it's still up and kicking.
2. **AGNES** is **MK1** for the NES.
3. **MK1_SMS** is **AGNES** for the Sega Master System. That's what you are holding.

And **MK1_SMS** is made of:

1. The **engine**, in `agnes/`. It's a huge mess of C and assembly which knows how to move a character around, draw screens, have the baddies hurt you, and all that. You don't touch it: you rule it from a file called `config.h`, where you say which parts you want and how they should behave.
2. The **conversion tools**, in `tools/`. You draw in your favourite program, and put the map together, with its creatures and its things, in **Aportador**, our editor. The tools chew all of it and turn it into something the console can digest.
3. A **template**, in `src/`: a small, complete gaem to copy and start yours from.
4. Three **real gaems**, in `games/`, for you to snoop around.
5. Omelette.

## And what can I make with it?

![Three gaems made with MK1_SMS](../es/img/01_juegos.png)

All three use the very same engine:

* **Sgt. Helmet's Training Day** is shown in genital perspective, that is, seen from above. There are bullets, bombs and hostages.
* **Cheril the Writer** is a flick-screen platformer, with characters who talk, objects to carry from one place to another, and five levels.
* **Espitene** has scrolling, rings, bosses and six worlds. It doesn't resemble any other gaem of the time and we don't know what you are talking about.

Out of the box, with no programming, you can choose from things like these:

* **Side view or genital view**. This is the first thing to decide, as everything else depends on it.
* **How the main character moves**: jumping, jumping all the time, flying with a jetpac, or swimming. And how fast it runs, how much it slides and how much it weighs.
* **Things in the scenery**: spikes, ladders, quicksands, conveyor belts, ice, trampolines, blocks that break, keys and locks.
* **Baddies**: those that come and go, those that fly after you, saws, creatures that jump out of a pit, turrets… Also moving platforms, which for the engine are just another enemy, only one you happen to like.
* **Ways to hand it out**: stomping on heads, shooting, punching.
* **Scrolling**, horizontal or vertical, or single screens like in the good old days. And all of it mixed in the same map if you fancy.

The trick, as usual, is in the mix. And in having some nerve.

## The console in five minutes

You don't have to memorise this, but it explains the reason behind most of the engine's quirks.

* The screen is **256×192 pixels**. Our screens are 16×12 tiles of 16×16 pixels, which, if you do the maths, fill it completely.
* There are **64 colours** to choose from, and you can see **32 at once**: a palette of 16 for the background and another 16 for the sprites. No two-colours-per-character here. Easy, Spectrum folks, you get over it.
* Graphics live in **VRAM**, 16 KB of video memory. It's not much, and in chapter 2 we'll see how it's shared out.
* There can be **64 sprites** of 8×8 at a time, but only **8 on the same line**. The ninth isn't shown. That's why old gaems flicker: it's not a bug, it's taking turns.
* The console **can't flip sprites**. If your character looks left and right, it has to be stored twice. The graphics tool does that for you.
* There's **8 KB of RAM**. Yes, eight. No, there isn't a zero missing.
* The cartridge is split into **16 KB banks**. The first two are always at hand, and that's where the engine and your code go. The rest holds graphics, maps and music, and peeks in when needed. The engine takes care of that.

## Lala Prologue

In this tutorial we'll put together **Lala Prologue**. Lala is a wizard, and **Lala the Magical** was one of the Churrera's first gaems. This prologue was left half done on the NES, in the drawer of gaems with a future, and we felt sorry for it.

![A few screens of Lala Prologue](../es/img/01_salas.png)

Before touching anything you have to decide **what you do in the gaem**. We settled on this:

* It's **side view** and Lala **jumps**.
* The map is **6×5 screens**, a castle with its gardens and its holes.
* You have to collect **24 lollipops**. There are 26 in the map, so you can leave two behind. We are nice people.
* There are **4 locks** and **4 keys**. Each key opens any lock, and then it's gone.
* There are three kinds of creatures that take life away. Lala can't kill them, only dodge them. It's a prologue, she'll learn.
* There are **moving platforms** to get to the high places.

What about the story? Somebody stole Lala's lollipops and hid them in a castle. Who? What would anybody want twenty six lollipops for? Never mind. The story can be written at the end, and in fact that's how it nearly always goes.

Why this gaem and not something more spectacular? Because it uses exactly what you need in order to learn, and because in the template **it's already whole and working**. So this is the plan: in each chapter we take a piece, see how it's made, and change it. You'll have a gaem that boots from day one, and if one day it stops booting you'll know it was the last thing you touched. That, believe me, is worth its weight in gold.

## Face down in the mud

Time to install stuff. It's the most boring part of the whole tutorial, so put some music on.

You need:

| What | What for |
|---|---|
| **MK1_SMS** | This repository. [Download it](https://github.com/mojontwins/mk1_sms) to a folder with **no spaces or accents** in its name |
| **z88dk** | The C compiler and assembler |
| **FreeBASIC** | The tools are written in BASIC, as God intended |
| A **text editor** | Any which colours the code. Not Notepad |
| A **drawing program** | One that saves `png`. Aseprite, Gimp, a Photoshop from the Cretaceous… |
| **Aportador** | Our editor for maps, enemies and items, all in one. We'll use it from chapter 2 on. Its menus are in Spanish, so we'll tell you what each one means |
| A Master System **emulator** | Emulicious and Gearsystem do very well |

There's a detail about **z88dk**. Its C compiler, `sccz80`, has a little problem when adding one-byte numbers: in some cases it drops the high part of the result. The engine adds one-byte numbers all the time, so the compiler has to be installed with a patch of ours which comes in the repository. The steps below include it. **Don't skip it**, because the gaem would compile anyway and then do weird things.

### On Windows

1. Download the latest [z88dk *nightly build*](http://nightly.z88dk.org/z88dk-win32-latest.zip) and unpack it in `C:\z88dk`.

2. Install **git** and a **gcc** for Windows ([w64devkit](https://github.com/skeeto/w64devkit) is the easiest), and make sure both are in the `PATH`. They are needed to apply the patch and to compile one of the tools.

3. Open a command line window in the **MK1_SMS** folder and patch `sccz80`:

```
    > mkdir C:\tmp
    > toolchain\build_z88dk_windows.bat C:\z88dk C:\tmp
```

4. Tell Windows where **z88dk** is. This is good for that window only; if you don't want to repeat it every time, put it in the system's environment variables:

```
    > set PATH=C:\z88dk\bin;%PATH%
    > set ZCCCFG=C:\z88dk\lib\config
```

5. Install [**FreeBASIC**](https://www.freebasic.net) and add its folder to the `PATH`.

6. Copy `libpng.dll.a`, `libpng3.dll` and `zlib1.dll` from `src\utils` in the [**MK1_NES**](https://github.com/mojontwins/MK1_NES) repository to the `tools` folder in **MK1_SMS**. They are there so that the graphics tool can read `png`.

7. Build the tools:

```
    > tools\build_tools.bat
```

8. **Aportador** comes already built: it's `tools\aportador\aportador.exe`. Nothing to install. Make a shortcut, as you'll be opening it a lot.

### On Linux

1. You need `git`, `gcc`, `g++`, `make`, `bison`, `perl` and the development files for `libpng`. They are in your distribution's repositories.

2. Download, patch and build **z88dk**. From the **MK1_SMS** folder:

```
    $ PATCH_SCCZ80=1 toolchain/build_z88dk_minimal.sh ~/z88dk
    $ export PATH=~/z88dk/bin:$PATH ZCCCFG=~/z88dk/lib/config
```

3. Download [**FreeBASIC**](https://www.freebasic.net) for Linux, unpack it, and add its `bin` folder to the `PATH`.

4. Build the tools:

```
    $ tools/build_tools.sh
```

If `fbc` complains that it can't find `libtinfo.so.5`, your distribution is too modern for it. We've got a fix ready:

```
    $ toolchain/shim/build_shim.sh "$PWD/fblibs"
    $ export LD_LIBRARY_PATH="$PWD/fblibs" FBCOPT="-p $PWD/fblibs"
    $ tools/build_tools.sh
```

5. Build **Aportador**, which is in `tools/aportador`. It needs `cmake` and a few X11 headers, listed at the top of `build.sh` itself:

```
    $ tools/aportador/build.sh
```

The first time takes a while, as it downloads and compiles the window library. The program shows up in `tools/aportador/aportador`.

### Did it go well?

On both systems, the last line from `build_tools` has to be a long string that starts with `OK:` and goes on with every tool:

```
OK: apor2sms vgm2psg ftxt2vgm ftsfx2vgm cstr2bin agnes_lib …
```

If you see it, that's that. You won't have to do it again. You may go get your juice.

## Checking that everything works

Let's build the template. Go into `src/dev` and run `build.bat` (Windows) or `./build.sh` (Linux). You'll see this go by:

```
== graphics
smsgfx:  122 bg tiles,  112 sprite tiles; palette 0:  15 colours, palette 1:  14 colours
== map, enemies and hotspots
apor2sms: ../map/level0.apor: 6x5 screens, 70 enemies, 26 objects, 4 keys, 0 refills
MK1_SMS rawmapchrrom ~ data/level0.map (6x5) 30 screens, 5760 bytes
== music and SFX
== librarian
== compile
Notice: Available RAM space is 8177 bytes ignoring the stack
Adding main banks 0x00,0x01 (19124 bytes free)
== ROM
agnes_lib: lala.sms: 128 KB, 6 data banks, 0 code banks, header size code $F, checksum $689B
```

And there you have `lala.sms`! Open it in the emulator. These are the controls:

| Button | What it does |
|---|---|
| D-pad | Move Lala |
| Button 2 | Jump. The longer you press, the higher she jumps |
| Button 1 | Start playing |
| Pause | Pause, what did you expect |
| Up + 1 + 2 | Skip the level. It's a cheat of ours for testing. Don't tell anyone |

The title says `PULSA BOTON 1!`, which is Spanish for *press button 1!* You'll change it in a minute.

Play a bit. We mean it: to understand what's coming, it helps a lot to have sat on those spikes before.

## Starting a new project

1. Copy the `src` folder **inside `games`**, with the name of your gaem:

```
    > xcopy /e /i src games\my_gaem         (Windows)
    $ cp -r src games/my_gaem               (Linux)
```

It has to be inside `games` because the gaem uses the engine and the tools from the repository, and looks for them two or three folders up.

2. Go into `games/my_gaem/dev`, open `build.bat` or `build.sh` and look near the top for:

```
GAME=lala
```

Change `lala` to the name of your gaem, with no spaces. That will be the ROM's name.

3. Run the script. The same gaem should come out, with another name. You are a developer!

From now on, when we talk about `gfx/` or `dev/`, we mean the ones in **your copy**. Leave `src` alone, so you always have a healthy template to compare with.

## What's in each folder

| Folder | What's there | What you edit it with | Chapter |
|---|---|---|---|
| `gfx/` | The graphics, in `png`, and `gfx.spt`, which explains how to convert them | Drawing program | 2 and 4 |
| `map/` | The map, with the enemies, the keys, the lollipops, and how each tile behaves | Aportador | 2, 3 and 5 |
| `ogt/` | Music and sound effects. *Original Gaem Track* | FamiTracker, DefleMask… | 8 |
| `dev/` | The configuration and your code | Text editor | 6 onwards |
| `legacy/` | The same map for our older tools, Mappy and Ponedor. You can [ignore it](./legacy.md) | | |

And inside `dev/`:

* `config.h` is **the important file**. Remember its face.
* `assets/` has tables: which drawings each creature uses, and the data of each level. There are also files written by the script, which you can tell because they say so in their first line.
* `my/` holds the hooks: tiny, nearly empty files which the engine runs at particular moments (on entering a screen, when you get hit…) so that you can add your things without touching the engine.
* `res.lst` is the list of everything that goes to the cartridge banks.
* `data/` is a work folder. The script fills it and you can ignore it.

## What does `build` do?

All the dirty work, in order:

![From png to ROM](./img/01_flujo.png)

In blue, what you do. In yellow, what the tools do. Graphics, map, creatures and music are converted, and `agnes_lib` packs them in banks. Meanwhile, `zcc` compiles the engine with your configuration and your code. In the end it's all put together in a 128 KB ROM.

The good thing is that **you don't need to remember any of this**. You change a drawing, run `build`, and that's it. In each chapter we'll open one of the yellow boxes to see what's inside.

## A trick to avoid dying of old age

When you are fine-tuning the rooftop screen you won't feel like crossing half the castle every time. You can tell the script which screen and which square you want to start in:

```
./build.sh -DTEST_SCR_INI=1 -DTEST_INI_X=2 -DTEST_INI_Y=3
```

* **Screens** are numbered left to right and top to bottom, starting with 0. In a 6×5 map, the first row goes from 0 to 5, the second from 6 to 11, and so on up to 29.
* **X** goes from 0 to 15.
* **Y** goes from **1** to 12, as the engine leaves an invisible row above the screen. 1 is the topmost row.

Remember to build later with nothing after it to go back to the normal start.

## If something goes wrong

* **`zcc: not found`**, or "is not recognized as a command": the `PATH` is missing. Remember you have to set it in every new window, or make it permanent in the system.
* **`MK1_SMS not found`**: you put the gaem in some odd place. It has to be in `games/`.
* **It can't find `smsgfx`**: you haven't built the tools, or one of them failed. Run `build_tools` again and read what it says.
* **It builds but then it goes crazy**: did you patch `sccz80`? Are you sure?

## Homework

1. Finish **Lala Prologue**. Without the cheat. Well, fine, with the cheat.
2. Change the title: open `dev/my/pres.h`, look for `LALA PROLOGUE` and write whatever you like. The font only has capitals, numbers and a few symbols. The `_x` and `_y` next to it are the position, in 8×8 characters, on a 32×24 screen.
3. Make a list of **what you do** in your gaem. Five sentences. If you can't, the gaem is too big. Or too small.

In the next chapter we start painting tiles.

[Index](./README.md) · [Chapter 2: Tileset →](./tutorial-ch02.md)
