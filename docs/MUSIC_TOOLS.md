# Music tools: DefleMask VGM, FamiTracker → VGM, PAL/NTSC playback

This adds three things to option B of `MUSIC.md` (tracker → VGM → PSGlib):

1. **`vgm2psg`** converts DefleMask `.vgm` exports, and any other SN76489 VGM/VGZ, into PSGlib data. It is a FreeBASIC tool.
2. **`ftxt2vgm`** converts FamiTracker text exports into VGM. These are the same `music.txt` files that AGNES' `text2data`/FamiTone2 workflow uses. It is also a FreeBASIC tool.
3. **A new PSGlib sound adapter for neslib_sms (`neslib_sms/src/snd_psglib*.asm`)** plays each tune at the speed it was written for, on both NTSC and PAL consoles.

The adapter replaces the earlier `snd_psglib.asm` and keeps the same five-symbol adapter interface (`hal_snd_frame`, `music_play`, `music_stop`, `music_pause`, `sfx_play`), so the HAL and the engine are unchanged. Only the data changes: every stream now starts with the rate byte.

```
tools/                     vgm2psg.bas  ftxt2vgm.bas  inflate.bi  build_tools.sh/.bat
scripts/                   music_from_vgm.sh/.bat  music_from_famitracker.sh/.bat
neslib_sms/src/            snd_psglib.asm  snd_psglib_ids.asm   (the PSGlib sound adapter)
neslib_sms/include/        snd_psglib.h
test/music/                psgcheck.py  emucheck.py  run_tool_tests.sh/.bat
test/emu/                  smsrun.cpp  build_smsrun.sh/.bat      (headless Gearsystem)
test/ratetest/             main.c  data.asm  libtest.c  libstub.asm  run_ratetest.sh/.bat
```

## The pipelines

```
DefleMask / Furnace / SnevenTracker ... --(File > Export VGM)--> song.vgm --+
                                                                            +--> vgm2psg --> song.psg --> librarian --> music_play(id)
FamiTracker (the NES songs) --(File > Export text)--> music.txt --> ftxt2vgm --> song.vgm --+
WYZTracker (the CPC/MSX songs) --> song.mus + player (wyz_wrap.asm) --> wyz2vgm --> song.vgm --+
```

Steps:

1. Build the tools with `tools/build_tools.bat` (or `.sh`). Set `FBC` if `fbc` is not on your PATH.
2. Convert the music, with either script:
   - `scripts\music_from_vgm.bat music\` converts every `.vgm`/`.vgz` in a folder.
   - `scripts\music_from_famitracker.bat ogt\music.txt out\` writes one `music_NN.vgm` and one `music_NN.psg` per track.
3. List the `.psg` files in the librarian input. They go to any bank, like any other resource.

The intermediate `.vgm` plays in any VGM player (foobar2000 + vgmstream, VGMPlay, ...). That makes it the quickest way to hear what a conversion sounds like before building a ROM.

## Data format

`.psg` = **1 rate byte** + **standard PSGlib stream** (compressed).

| Rate byte | Meaning |
|---|---|
| `50` | written for PAL: one frame per PAL vblank |
| `60` | written for NTSC: one frame per NTSC vblank |

PSGlib resolves compressed back-references relative to the stream start, so the extra byte in front changes nothing for PSGlib. Use `-raw` if you need stock PSGlib data with no rate byte.

## vgm2psg

```
vgm2psg in.vgm|in.vgz out.psg [-sfx CH] [-rate 50|60] [-raw] [-nocomp] [-compat] [-q]
```

- **Rate:** the rate is taken from the VGM header (DefleMask writes 50 or 60 there). If the header says neither, it assumes 60. `-rate` forces a 50 or 60 Hz frame grid.
- **SFX:** `-sfx 23` keeps only channel 2 and noise, `-sfx 3` only noise, and so on. Same meaning as sverx's third parameter.
- **What it discards (with warnings):** YM2413 FM writes, Game Gear stereo, and Mega Drive commands (YM2612, DAC streams, data blocks). It keeps the PSG part.
- **Timing is drift-free.** Waits are added up in samples and snapped to the frame grid as a running total. sverx's tool rounds each wait on its own, so music with ticks that are not exactly 50/60 Hz drifts or collapses. Example: the sample-accurate `snooz_groove.vgm` comes out with no waits at all from sverx's tool.
- **The loop sounds the same as the first pass.** Right after the loop marker, the whole channel state is written again. sverx's tool skips "unchanged" registers by comparing with the state before the loop, so a volume or note can be wrong after the song loops.
- **`.vgz` is decompressed inside the tool** (`inflate.bi`), so no zlib is needed on Windows.
- **Compression:** the same algorithm as raphnet's `psgcomp_ng`: it tries minimum lengths 4…50 and keeps the best.
- **`-compat`** gives the same output as sverx's `vgm2psg`, byte for byte (no header, no extras). Add `-comp` to compress it as `psgcomp_ng` would.

## ftxt2vgm

```
ftxt2vgm music.txt out.vgm [-t N | -all | -list] [-map ABCD] [-sfx] [-pal|-ntsc]
                           [-trivol N] [-linear] [-periodic]
```

It runs the song through a model of FamiTracker's 2A03 player, tick by tick, and records what it plays as SN76489 writes.

**Default channel mapping:**

| NES channel | SMS channel |
|---|---|
| pulse 1 | tone 0 |
| pulse 2 | tone 1 |
| triangle | tone 2 |
| noise | noise |
| DPCM | dropped |

`-map` changes this, e.g. `-map 2--3` for an SFX that plays pulse 1 on channel 2 and the noise on noise.

**Supported:**

- **Macros:** volume, arpeggio (absolute, fixed and relative), pitch (relative and absolute) and hi-pitch, all with loop and release points.
- **Pattern data:** volume column, note cut `---`, note release `===`.
- **Effects:** `Bxx`, `Cxx`, `Dxx`, `Fxx` (speed and tempo), `0xy`.
- **Timing:** the FamiTracker tempo formula. With `-pal` the song keeps the same BPM at 50 Hz ticks, as FamiTracker does.

Other effects are reported and ignored. The MK1_NES songs only use `B`, `D` and `F`, which is what FamiTone2 supports.

**Loops:** they are detected from `Bxx`, or from the order list wrapping around, and written as the VGM loop point. `-sfx` writes no loop, and the sound stops at the end or at `Cxx`.

**What the SN76489 can't do, and what the tool does instead:**

- **Low notes.** The lowest SN tone is about 109 Hz (A2). The NES triangle plays an octave below the pulses, so most triangle basslines are out of range. Notes that are too low are raised by whole octaves, decided per note so slides stay smooth, and the tool reports how many it raised.
- **Duty cycle.** It is ignored: the SN only has square waves.
- **Noise.** The 16 NES noise pitches become the 3 SN noise rates. `-periodic` maps noise duty 1 to SN periodic noise.
- **Volume.** NES volumes are linear and SN attenuation is in 2 dB steps, so the default table matches loudness in dB. `-linear` uses 15−v instead. `-trivol` sets the triangle level.

## ftsfx2vgm: the NES games' sound effects

AGNES games keep their effects in `sounds.ftm`, and the build uses FamiTone2's export of it, `sounds.s` (made by `nsf2data`). `ftsfx2vgm` reads that file directly, so no FamiTracker text export is needed:

```
ftsfx2vgm sounds.s fx.vgm            every effect: fx_00.vgm, fx_01.vgm...
ftsfx2vgm sounds.s fx.vgm -n 3       effect 3 only
ftsfx2vgm sounds.s -list             list the effects
vgm2psg fx_03.vgm fx_03.psg -sfx 23  then, as for any effect
```

- **What `sounds.s` holds:** each effect is a stream of APU register writes and frame counts (`$80+r, value`, then `$01..$7F` frames, `$00` end). The tool plays it frame by frame from a silent start, as FamiTone2 does.
- **Channels:** PSGlib plays effects on SN tone 2 and noise. Pulse 1, pulse 2 and triangle share tone 2 (the loudest wins, pulse 1 on a tie); noise goes to the noise channel.
- **Conversion:** frequencies, volumes and noise rates are converted as in `ftxt2vgm`.
- **Region:** `-pal` uses the `@sfx_pal_N` streams if the file has them; the default is NTSC (60 Hz).

## ftxt2dmf: FamiTracker → DefleMask (for the musician)

`ftxt2vgm` records what the NES song plays; `ftxt2dmf` translates the song itself into a **DefleMask module for the Sega Master System** (`.dmf`, format 24, opens in DefleMask 1.0/legacy and in Furnace). The musician edits it there, exports VGM, and `vgm2psg` makes the game data (a game build picks it up from `mus/vgm/`, see the game's `HOWTO.md`).

```
ftxt2dmf music.txt song.dmf [-t N]          one track
ftxt2dmf music.txt song.dmf -all            every track: song_00.dmf, song_01.dmf...
ftxt2dmf music.txt -list                    list the tracks
```

The input is FamiTracker's **File > Export text** (the `music.txt` AGNES already uses).

- **Channels:** pulse 1 → Square 1, pulse 2 → Square 2, triangle → Square 3, noise → Noise. DPCM and expansion chips are dropped.
- **Kept:** orders, patterns, rows, speed; tempo becomes DefleMask's clock (Hz = tempo × 2 / 5, tempo 150 = 60 Hz); notes, volume column, instruments (volume macro, arpeggio macro in all three FamiTracker modes, the duty macro of instruments used on the noise channel), note cut and release (as note off).
- **Effects:** 0xy, 1xx, 2xx, 3xx, 4xy, Axy, Bxx, Dxx, Fxx (speed) go across. Qxy/Rxy become E1xy/E2xy, Pxx becomes E5xx, Gxx becomes EDxx, Sxx becomes ECxx, and Vxx on the noise channel becomes 20xy. Others are dropped and counted in the report.
- **SN76489 limits, handled:** notes below A-2 can't sound on the SN (its lowest tone is ~109 Hz): they are raised by octaves (counted in the report; usually the triangle bass). The noise channel has only three rates: FamiTracker noise 0–5 → C (low), 6–A → C#, B–F → D (high). Each song starts its noise channel with `20 01` (white noise, fixed rates).
- **Lost (reported):** pitch and hi-pitch macros (the SMS `.dmf` has none), macro release points.
- **Checked:** the Helmet R1.0 songs convert, load in Furnace (dev260), and Furnace's VGM export of them goes through `vgm2psg`.
- The `.dmf` is written as a zlib stream of stored blocks (no compression library needed). DefleMask and Furnace compress it again when they save.

## wyz2vgm

Converts WYZTracker songs and effects, as the CPC MK1 games play them, to SN76489 VGM. It doesn't reimplement the player: it runs the real CPC WYZ player (`tools/wyz/wyz_player.asm`, proPLAYER 0.47c as embedded in MTE MK1 v5) in a Z80 interpreter (`tools/z80emu.bi`), 50 times a second, and records the AY registers the player writes through the CPC's PPI ports.

```
z88dk-z80asm -b -o=wyz.bin wyz_wrap.asm        (player + the game's instruments and effects)
wyz2vgm wyz.bin song.mus song.vgm [-max seconds]
wyz2vgm wyz.bin -sfx N fx.vgm [-ch C]
vgm2psg song.vgm song.psg                      (music)
vgm2psg fx.vgm fx.psg -sfx 23                  (effects: SN channel 2 + noise)
```

- **The wrapper** (`games/01_sgt_helmet/mus/wyz_wrap.asm` is the example): `ORG $4000`, a jump table (init, load song, ISR, start effect, player off, the `INTERR` address, number of effects), the player, the game's `instrumentos` and `efectos`, and `TABLA_SONG` / `TABLA_EFECTOS`. The `.mus` file is the uncompressed song (the CPC packs it with apultra; use the file from before that).
- **Loops** are found by state: when the player's variables, channel buffers and the AY registers repeat a previous frame exactly, the song loops from there. If the repeated part is silent (a jingle that ends), the VGM ends without a loop. Songs without the loop flag end when the player switches itself off.
- **Channels:** AY A → SN 0, AY C → SN 1, AY B → SN 2. The CPC games play their effects on AY B; PSGlib's SFX take SN 2, so the same voice gives way to the effects. Effects are converted from their own channel (`-ch`, default 1 = B) to SN 2.
- **Tone:** N = P × 1.7898 (AY at 1 MHz on the CPC, SN at 3.579545 MHz). Notes too low for the SN's 10 bits go up an octave.
- **Volume:** the AY's 16 logarithmic levels → the SN's 2 dB steps (level 15 → 0, 13 → 2, 10 → 5, 7 → 9, 4 → 14, 3 or less → off).
- **Envelopes:** an envelope faster than 25 Hz is WYZ's sawtooth bass: it becomes a tone at the envelope's pitch, at level 13. Slow envelopes are followed frame by frame.
- **Noise:** the SN noise channel takes the loudest AY channel with noise on. The AY noise period picks the nearest SN white-noise rate (clock/512, /1024, /2048).

## PAL/NTSC: same tempo on both consoles

The driver measures the display rate once with `snd_init()`, by timing the V-counter. So it is right on any console and in any emulator, whatever the cartridge region says. Then, every vblank:

```
acc += stream_rate
while acc >= display_rate:  acc -= display_rate;  play one PSGlib frame
```

The rates are the real vblank rates, in 1/100 Hz:

| Rate | Value |
|---|---|
| NTSC | 59.92 Hz (3579545 / (228·262)) |
| PAL | 49.70 Hz (3546893 / (228·313)) |

How often each combination plays a frame:

| Tune | NTSC console | PAL console |
|---|---|---|
| 60 | 1 frame per vblank (exact) | about 1.21 frames per vblank: one vblank in five plays two |
| 50 | about 0.83 frames per vblank: one vblank in six plays none | 1 frame per vblank (exact) |

The rates have to be the real ones. With the round numbers 60 and 50, a tune runs 0.6 % faster on PAL, about 0.7 s over a two-minute song, and the emulator test fails.

**Which rate to write in.** This is the musician's choice:

- **Exact on NTSC (write at 60):** a 60 tune on PAL sometimes plays two frames in one vblank. The first frame's registers are overwritten at once, so a 1-frame event (the peak of a hi-hat envelope, one step of a fast arpeggio) can be lost now and then.
- **Exact on PAL (write at 50):** a 50 tune on NTSC sometimes holds a frame for two vblanks. That is usually harder to hear.

**SFX** carry their own rate byte and go through the same logic.

## Driver API

**`snd_psglib.h`, the low level** (data address + bank):

```c
void snd_init(void);                                   // once, at boot
void snd_frame(void);                                  // once per vblank (hal_snd_frame)
void snd_music_start(unsigned char bank, const void *data);
void snd_music_stop(void);
void snd_music_pause(unsigned char paused);
void snd_sfx_start(unsigned char bank, const void *data, unsigned char chans);
void snd_sfx_stop(void);
extern unsigned char snd_display_hz, snd_music_hz, snd_sfx_hz;
extern unsigned int  snd_music_frames;
```

**`neslib_sms.h`, the engine level** (librarian ids through `lib_locate`, in `snd_psglib_ids.asm`):

```c
music_play(id);  music_stop();  music_pause(p);  sfx_play(id, channel);
```

**Display rate:** measured by `snd_init()`, or automatically the first time music or SFX starts.

**Banking:** the music and SFX banks are paged into slot 2 only while PSGlib runs. Afterwards the driver puts back whatever was paged before, which it reads back from the `$FFFF` RAM mirror, so it needs no shadow variable from the game.

**CPU:** one PSGlib frame per vblank, two at most on PAL with a 60 Hz tune. PSGlib measured about 1,100 cycles per frame earlier.

## Verification done

- **`-compat` against sverx's tools:** the output is byte-identical to sverx's `vgm2psg` (music and `-sfx 23`), and `-compat -comp` is byte-identical to raphnet's `psgcomp_ng`.
- **Frame-by-frame check (`test/music/psgcheck.py`):** it decodes the PSG stream as PSGlib does, including compressed blocks and one pass round the loop, and compares the audible register state with the VGM on the same frame grid. All of these match:
  - 50 third-party VGMs: Mega Drive DefleMask exports whose PSG parts were converted, plus a PAL SN76489 VGM with sample-level waits.
  - All 47 tracks from the FamiTracker text exports in MK1_NES (examples 07–12, `src/ogt`, testers, wip).
- **`.vgz`:** gzip-compressed copies of the DefleMask exports give the same output as the uncompressed files.
- **Emulator (`test/ratetest`):** a z88dk sccz80 ROM played Espitene's "Trogloditas" in two versions, written at 60 Hz and at 50 Hz, on an emulated NTSC and an emulated PAL console. The recorded PSG writes were compared with the source over 26 s:
  - All 4 combinations: no sample more than one frame off, and no drift.
  - Control: the same test with the round 60/50 rates fails on PAL (27–44 % of samples more than one frame off).
  - It also confirmed that music started by librarian id and SFX on channels 2+3 work.
- **ROM size:** the whole Espitene soundtrack (7 tracks) comes to 13.7 KB of PSG data, and all 47 MK1_NES tracks to 94 KB.

**Not tested:** an actual DefleMask SMS export, because none was available here. The DefleMask Mega Drive exports use the same VGM writer, and their PSG parts convert correctly. A real SMS file from your musician would be the best next test.

## Running the tests

- **`test\music\run_tool_tests.bat C:\path\to\MK1_NES`** converts and checks every FamiTracker export. Needs Python 3.
- **`test\emu\build_smsrun.bat C:\path\to\Gearsystem`** builds `smsrun.exe` (MinGW g++).
- **`test\ratetest\run_ratetest.bat ...\12_espitene\ogt\music.txt 3`** runs the four PAL/NTSC ROM tests. Needs z88dk (`zcc` on PATH, `ZCCCFG` set) and Python. It also leaves WAV recordings of each run in the folder.
