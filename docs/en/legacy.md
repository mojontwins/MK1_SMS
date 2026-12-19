# Mappy and Ponedor, the old faithfuls

This document is for those who want (or need) to keep using our older tools. If you are just starting, close this and go to [chapter 3](./tutorial-ch03.md), as everything is easier with **Aportador**.

## When would I want this?

* When your gaem is already made with them and you don't feel like moving it.
* When map and enemies **aren't a couple**. An `.apor` has a map with its creatures. If your gaem uses the same map in three levels with different enemies, you may be better off with one `.map` and three loose `.ene`.
* When you are fond of Mappy. We don't judge.

## Turning it on in the template

Lala's same map is in `legacy/`, in the old formats:

| File | What it is | What you edit it with |
|---|---|---|
| `level0.fmp` | The map project | Mappy |
| `level0.map` | The exported map, which is what gets built | Mappy |
| `level0.ene` | Enemies and hotspots | Ponedor |
| `behs.txt` | The behaviours, separated by commas | Text editor |

To have the gaem use these instead of the `.apor`, uncomment one line. In `dev/build.sh`:

```
APOR=data/legacy.apor; "$T/apor2sms/apor2sms" --new $APOR --map-in ../legacy/level0.map --ene-in ../legacy/level0.ene --behs-in ../legacy/behs.txt
```

In `dev/build.bat` there are two, and you have to remove the `rem` at their start:

```
set APOR=data\legacy.apor
%T%\apor2sms\apor2sms.exe --new %APOR% --map-in ..\legacy\level0.map --ene-in ..\legacy\level0.ene --behs-in ..\legacy\behs.txt || exit /b 1
```

What it does is put together a temporary `.apor` from the three files and carry on as usual. The map size is taken from the `.ene`.

## Moving to Aportador

That same command is good for **converting an old project** once and for all. From your gaem's folder:

```
    > ..\..\tools\apor2sms\apor2sms.exe --new map\level0.apor --map-in legacy\level0.map --ene-in legacy\level0.ene --behs-in legacy\behs.txt --tileset-in gfx\ts.png
```

If Mappy added a black tile of its own at the beginning, add `--fixmappy`. You can also do it with the mouse, from Aportador's `Archivo > Importar` (*File > Import*) menu. And in the other direction, the `Exportar` button makes the `.map` and the `.ene`.

## One map, several sets of enemies

It can be done with Aportador too: make one project per set of enemies, all with the same map. That's how **Sgt. Helmet** does it, and it's explained in its [`HOWTO.md`](../../games/01_sgt_helmet/HOWTO.md). The catch is that when you change the map you have to update it in all of them.

With loose files there's only one `.map`. In the build script, `rawmapchrrom` runs once and `eneexp3` once per `.ene`. Then, in `levelset.h`, you say which map and which enemies each level has. Having several levels is in chapter 11.

## Mappy

**Mappy** is old, it's ugly, and for fifteen years we found nothing we liked better. You need the **mojon version**, which has a couple of fixes of ours: it's in the [**MK1**](https://github.com/mojontwins/MK1) repository, in `env/mappy-mojon.zip`. Unpack it wherever you like.

**Mappy** deals with two types of file:

* **`level0.fmp`** is the complete project, with the tile drawings and all. It's the one you **open** to work.
* **`level0.map`** is a string of numbers, one per square, and nothing else. It's the one **the gaem reads**.

You have to save **both**, always. You do it with `File → Save As`, typing the whole name with its extension, first `level0.map` and then `level0.fmp`. Shabby, but effective. If you only save the `.fmp`, the gaem won't notice the changes and you'll go mad. If you only save the `.map`, next time you'll open an old version and lose work. In Mojonia there's a monkey whose only job is to remind us. You'd better get a post-it.

### Opening Lala's

1. Open `legacy/level0.fmp` with `File → Open`.
2. Go to `MapTools → Dividers`, tick `Enable Dividers` and set **256** in `Pixel gap x` and **192** in `Pixel gap y`. That's the size of a screen in pixels. Some blue lines will show up, separating the screens.

On the right you have the tile palette. Click one to pick it, and click on the map to place it. And that's it, you know how to use **Mappy**.

### Starting one from scratch

When it's time to make yours:

1. `File → New Map`. You get a dialogue like this:

![Mappy: new map](../es/img/03_mappy_nuevo.png)

   The 90×50 in the picture is from a Spectrum gaem. Here tiles are 16×16, and the map measures *screens wide* × 16 by *screens high* × 12. For 6×5 screens that's **96×60**.

2. `File → Import` and pick your `gfx/ts.png`. Your tiles will show up in the palette on the right.

3. Set the dividers, as before.

4. Save `level0.fmp` in the `legacy/` folder. Now. Not when you finish.

### Mappy and the black tile

**Mappy** insists that tile 0 must be **completely black**. Lala's is, so there's no problem. But if your tile 0 is a blue sky, **Mappy** puts a black tile of its own in front, and all of yours shift by one: 0 becomes 1, 1 becomes 2…

Don't fight it, it's very old. Let it be, and then tell `apor2sms` by adding `--fixmappy` to the command above. That subtracts one from everything and nothing ever happened.

## Ponedor

### Installing it

Copy `ponedor.exe` and `zlib1.dll` from `src/utils` in the [**MK1**](https://github.com/mojontwins/MK1) repository to the `tools` folder in **MK1_SMS**. It's a Windows program. If you already copied `zlib1.dll` in chapter 1, that one will do.

### Opening Lala's

There's a `ponedor.bat` in `legacy/`. Double click it. At the bottom, in the `Open existing` box, type `level0.ene` and press `Load Existing`:

![Opening a file in Ponedor](../es/img/05_ponedor_abrir.png)

The picture says `enems.ene` because it's from a Spectrum gaem. The pictures in this document come from there, from the Spectrum version of Lala, hence those oh so familiar bricks in those colours of theirs.

The `Size` button makes it bigger. I always press it.

The `.ene` file remembers where the map and the tileset are: it looks for `level0.map` next to it and for the tileset in `gfx/`. If you change the map with **Mappy**, Ponedor will see the new version. If it's already open, press `Reload`.

### What am I looking at

This is screen 24, with the contents of `level0.ene` drawn on top:

![Screen 24 with its things](../es/img/05_sala24.png)

It's a diagram of ours (Ponedor doesn't draw the creatures), but the symbols are the same:

* The **yellow square** is where an enemy starts, and the number is its **type**.
* The **circle** is where it ends, and the number is its **speed**.
* The **orange square** is the hotspot, with its type.

So here there's a spider (01) going up and down, a slow bat (03) going left, a platform (04) and a lollipop (01) on the table.

More examples, so you see how we roll:

![Four more screens](./img/05_salas.png)

In 7 there's a spider moving diagonally. In 21, two moving platforms at different heights.

### Moving around

* The **arrow keys** change screen.
* The top left corner says which screen you are in. `NP` is the number, but **in hexadecimal**: 24 shows as `18`.
* At the top right, the mouse's square.
* **G** shows and hides the grid.
* **S** saves. Press S a lot.
* **ESC** quits, after asking.

### Adding an enemy

1. Click with the **left button** on the square where it starts.
2. It asks for the type. Type it and press `OK`.
3. Click on the square where it ends.
4. It asks for the attributes. `Attr` is the speed. `s1` and `s2` stay as they are:

![The attribute is the speed](../es/img/05_ponedor_attr.png)

The cancel button says `Mal` (*wrong*). That's how we are.

### Changing it or deleting it

Left click on the square where it **starts**:

![Editing an enemy](../es/img/05_ponedor_editar.png)

There you can change its type and its speed. The **X** deletes it. The stroll can't be changed: if you don't like it, delete it and add it again.

### Adding a hotspot

**Right click** on the square and type the type:

![Adding a hotspot](../es/img/05_ponedor_hotspot.png)

If there was one in that screen already, **it moves** to the new square, as there can only be one. To remove it, right click on it and type 0.

### Starting from scratch

For a new map, in the top box (`Create New`) fill in:

| Field | What goes there |
|---|---|
| `Map W`, `Map H` | The map size, in screens |
| `Scr W`, `Scr H` | **16** and **12**. It comes with the Spectrum's, 15 and 10. Change them |
| `Nenems` | 3 |
| `Adjust` | 0. Or a **1** if **Mappy** added its black tile and you use `--fixmappy` |
| `TS` | `..\gfx\ts.png` |
| `Map` | `level0.map` |
| `Output` | `level0.ene` |

And press `Create New`.

[Index](./README.md)
