# Chapter 8: Music and sound effects

## Oompah oompah

A mute gaem is half done. In this chapter we'll see **where the music comes from**, how to change it, how to add your own, and how to play sound effects.

You don't need to know how to compose. Neither do we, and it never stopped us.

## Who's playing

The Master System's sound chip, the **SN76489**, has four voices: **three for tones**, which go *beeeep*, and **one for noise**, which goes *shhhh*. There are no timbres to pick from, nor deep basses. People worked wonders with that in the eighties.

Music and sound effects **share** the four voices. When an effect plays, it takes the third tone voice and the noise. When it ends, the music gets them back and carries on from where it was.

![Which channel goes to each voice](./img/08_canales.png)

Hence the chapter's first piece of advice: **the melody goes in the first two voices**. If you put it in the third, you steal the song every time Lala jumps.

## From FamiTracker to the cartridge

The music in the template is made with [**FamiTracker**](http://famitracker.com), a program to compose for the **NES**. It's free, there are heaps of tutorials, and it's what we already used in **AGNES**. Our tools translate from one chip to the other.

In your gaem's `ogt/` folder there are four files:

| File | What it is |
|---|---|
| `music.ftm` | The songs, to open in FamiTracker |
| `music.txt` | The same, exported as text. **This is what gets built** |
| `sounds.ftm` | The effects, to open in FamiTracker |
| `sounds.s` | The same, converted. **This is what gets built** |

`music.ftm` holds **all** the songs, one after another. Each one's number is its place in the list, starting with 0. When you build, what's in there is written down in `dev/data/music.log`:

```
Track 0 [Ingame]:153.60 s at 60 Hz, loops to order 0 row 0
  Info: 448 notes below the SN76489 range were raised by octaves
Track 1 [Ingame graveyard]:102.40 s at 60 Hz, loops to order 0 row 0
...
```

They are five songs from **Cheril the Writer**. Lala borrowed them.

### What gets lost on the way

The two chips aren't alike, and some vase always breaks when you move house:

* **Low notes.** The lowest note on the Master System is a **110 hertz A**. The NES triangle goes one octave lower, and that's usually where the bass is. Notes that can't make it are **raised by octaves**. That's what the message above is about: 448 notes raised.
* **Timbres.** The NES can change how its pulses sound. Here there's just one.
* **Noise.** We go from 16 noise pitches to 3.
* **Samples.** If you use the DPCM channel, it stays silent.
* **Odd effects.** Arpeggios, volumes, jumps and speed changes are fine. Slides and vibratos in the effects column are ignored, and `music.log` tells you so.

If you compose with this in mind from the start, you won't notice a thing. Basses above that A, and that's it.

## Changing the song

Let's have the castle sound like pirates, which is song 3. A song's journey has four stops:

**1. Convert it.** In `dev/build.bat`, look for the line which converts the music. The numbers of the songs in use are between brackets, with two digits. Add the `03`:

```
for %%n in (00 03 04) do %T%\vgm2psg.exe data\mus_%%n.vgm data\mus_%%n.psg -q || exit /b 1
```

On Linux it's the same line in `build.sh`, which starts with `for n in 00 04`.

**2. Put it in the cartridge.** The list is in `dev/res.lst`:

```
# Music
mus_ingame  data/mus_00.psg
mus_title   data/mus_04.psg
```

The name on the left is the one we'll use. The file on the right, the one that plays. So all you have to do is change `mus_00` to `mus_03` in the first one.

**3. Give it a name.** In `config.h`, section **IV**:

```c
#define MUSIC_INGAME 			LIB_MUS_INGAME
#define MUSIC_TITLE				LIB_MUS_TITLE
```

`LIB_` and the name from `res.lst` in capitals. As the name hasn't changed, neither has this.

**4. Play it.** Each level says which one to play during the gaem, at the end of `levelset.h`:

```c
const unsigned char l_music [] = 				{ MUSIC_INGAME };
```

And you play the rest whenever you like, with `music_play`. You already saw the title's in `pres.h`.

Build and listen. The pirate song also takes half the room. You can see what everything weighs in `dev/assets/res_report.txt`.

### A song for the ending

Now a **new** one: have song 2 play when you win. The same four stops, faster.

In `build.bat`, `(00 02 03 04)`. In `res.lst`, one more line:

```
mus_fin     data/mus_02.psg
```

In `config.h`:

```c
#define MUSIC_FIN				LIB_MUS_FIN
```

And in `pres.h`, in the ending screen:

```c
case PRES_THE_END:
	_x = 9; _y = 11; pr_str ((unsigned char *) "LO LOGRASTE!!!");
	music_play (MUSIC_FIN);
	break;
```

To check it without playing the whole gaem: up + button 1 + button 2.

## With your own songs

### From FamiTracker

1. Open `ogt/music.ftm`, or start a new one, and compose.
2. `File > Export text…`, and save it as `ogt/music.txt`.
3. Build.

Every time you change something you have to export again. If you can't hear the change, you forgot. It's always that.

### From another program

If you'd rather use something that speaks the Master System chip's language **directly**, use [**Furnace**](https://github.com/tildearrow/furnace), which is free, or **DefleMask**. Pick the *Sega Master System* system, compose, and export as **VGM**. Any program that exports VGM for this chip will do.

Save the file in `ogt/`, for instance as `mi_cancion.vgm` (*my song*). In `build.bat`, below the `for` line for the music, add:

```
%T%\vgm2psg.exe ..\ogt\mi_cancion.vgm data\mus_mia.psg -q || exit /b 1
```

And in `res.lst`, `data/mus_mia.psg` wherever you want it to play.

The good thing about this road is that what you hear in the program is **exactly** what plays on the console. Low notes included, or rather, not included.

### 50 or 60?

European consoles run at 50 frames per second, and American and Japanese ones at 60. That has always meant slower music in Europe, and we grew up thinking that Sonic sounded like that.

Not here. Each song has a note saying at which rate it was composed, and the engine plays it **at its own speed** on both.

## Sound effects

Sound effects have numbers. The list is at the very end of `config.h`. These are the ones you hear in Lala:

| Directive | Number | When |
|---|---|---|
| `SFX_JUMP` | 8 | Jumping |
| `SFX_OBJECT` | 2 | Taking a lollipop or a key |
| `SFX_USE` | 3 | Taking a potion |
| `SFX_TILE` | 1 | Opening a lock |
| `SFX_PHIT` | 4 | When you get hit |

The rest are for things Lala doesn't use: shots, blocks that break, springs… They are all in the [manual](./config.md#music-and-sound-effects).

This is a portrait of four of them. Time goes to the right, higher up is higher pitched, and thickness is volume. The noise is in pink:

![Four sound effects](./img/08_efectos.png)

Look at the jump: it's a line that goes up. The ones for picking things up are separate notes, each higher than the last. Breaking things is noise which fades out. It's no accident: **what goes up sounds good and what goes down sounds bad**. You can make up nearly any sound effect with that trick.

### Changing which one plays

They are numbers. If you want Lala to jump with the trampoline's noise, change the number:

```c
#define SFX_JUMP				3
```

Done.

### Playing one yourself

```c
sfx_play (SFX_OBJECT, 0);
```

The second number was the channel on the NES. On the Master System it doesn't matter what you write.

### Making your own

The effects come from `ogt/sounds.ftm`, which is another FamiTracker file, with each effect in a very short song. To use them you have to take a detour: in FamiTracker, `File > Create NSF…`, and then convert it with `nsf2data`, which is among the tools in [**MK1_NES**](https://github.com/mojontwins/MK1_NES/tree/master/src/utils):

```
    > nsf2data.exe sounds.nsf -ca65 -ntsc
```

That gives you `sounds.s`.

If Furnace is your thing, it's shorter. Make the effect with **the third tone voice and the noise**, export it as VGM **without a loop**, and in `build.bat` convert it with `-sfx 23`, which means "I only care about voices 2 and 3", counting from 0. It has to go **after** the `for` line for the effects, so that it overwrites the one that was there:

```
%T%\vgm2psg.exe ..\ogt\salto.vgm data\fx_08.psg -sfx 23 -q || exit /b 1
```

An effect should be short, as the music limps while it plays. Ours go from 2 to 48 frames: under a second for the longest.

## How much fits?

One of our songs is between 3 and 7 KB, and an effect, between 10 and 50 bytes. The only rule is that **a song has to fit in a bank**, which is 16 KB. That's a great many minutes, so don't worry.

The template's cartridge is 128 KB, and we have around 75 to spare. Relax, it all fits.

## Down to business

### 1. Castle music

Use song 1, the graveyard one, in the gaem. There are tombstones everywhere. It suits it.

### 2. Celebrate the ending

Do the `MUSIC_FIN` thing. And while you are at it, add something for the `GAME OVER!` too. Short and sad.

### 3. A five note melody

Open FamiTracker, erase song 4, the title's, and write five notes. Five. Have them repeat. Export, build and turn the console on. It has to sound like **your** gaem. Good title melodies can be whistled, and what can be whistled is short.

## Summing up

* Three tone voices and one for noise. Effects take the last tone and the noise.
* A song goes through `build.bat`, `res.lst`, `config.h`, and finally somebody plays it.
* With FamiTracker you have to **export as text** every time.
* Nothing below A at 110 Hz.
* `sfx_play (SFX_WHATEVER, 0);`

With this you already have a whole gaem, with its cover and its soundtrack, and you've hardly programmed at all. In the next chapter the training wheels come off.

[← Chapter 7: Title, HUD and texts](./tutorial-ch07.md) · [Index](./README.md) · [Chapter 9: Hooks →](./tutorial-ch09.md)
