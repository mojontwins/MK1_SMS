# Music and SFX on the SMS: the options

**Requirements:**

- A replay engine that does music **and** SFX at the same time.
- A proper tracker to compose in.
- Ideally real music data (patterns, instruments, effects) rather than PSG register dumps.

**Hardware:** SN76489 PSG (3 square channels without duty control + 1 noise channel). Optionally the YM2413 FM chip: built into Japanese Mark III/SMS units, or the FM Sound Unit.

## A. Furnace → Banjo (real music data) — recommended

- **Tracker: Furnace.** Free and open source (GPL), runs on Windows, the main SMS tracker today. It has SN76489 and YM2413 support, its own `.fur` format, and imports DefleMask `.dmf`.
- **Driver: Banjo** (joffb/banjo, MIT licence), a Z80 sound driver for SMS/GG/MSX/SG-1000:
  - **Song data is converted patterns, orders and instruments, not a dump.** "Playback takes more CPU time than VGM but song data uses less ROM space."
  - **Instruments:** volume and arpeggio macros, plus one extra macro per channel (pitch, or noise mode on the SN).
  - **Effects:** arpeggio, pitch slides, portamento, vibrato, speed, pattern jump/break, note cut, note delay. Only one of arpeggio/slide/portamento/vibrato can run on a channel at a time.
  - **Chips:** SN76489, YM2413 FM (incl. drums mode) and AY. It can detect the hardware and pick a matching song version at runtime, so an FM version can play on FM-equipped machines with a PSG fallback.
  - **SFX:** the `banjo_sfx` library plays a one-channel SFX over the music; `banjo_queue` queues music and SFX.
- **Pipeline:** `furnace2json.py` (`.fur` → JSON) → `json2sms.py` (JSON → `.asm`, with a bank option).
- **What it costs us:**
  1. Banjo's driver is written for WLA-DX and SDCC/SDAS, not z88dk. We port it once to z88dk-z80asm syntax (the MIT licence allows it) and add a z80asm output mode to the converter, or rewrite the converter in FreeBASIC to match the rest of our tools.
  2. Its CPU cost per frame has to be measured. Our profiler gives PSGlib ~1,100 cycles/frame for comparison.
  3. SFX use one channel, against PSGlib's two.
  4. The composer has to stay inside the supported effect set.

## B. Any tracker → VGM → PSGlib (register dumps) — implemented, see `MUSIC_TOOLS.md`

- **Trackers:** Furnace, DefleMask, SnevenTracker (a FamiTracker fork for the SN76489), Mod2PSG2, VGM Music Maker. All of them export VGM.
- **Driver:** PSGlib (sverx), already inside z88dk and built for sccz80.
  - Music plus SFX on channels 2 and/or 3, with the music restored automatically after an SFX.
  - Loop, volume attenuation.
  - Cheapest CPU: we measured ~1,100 cycles/frame.
- **What it costs us:**
  - The data is a compressed register dump, not a music file. That means more ROM (our test tune is 6 KB), no transposing or tempo changes at runtime, and SFX are dumps too.
  - It already works end to end in the probe (music from bank 7).
- **Now implemented** (`MUSIC_TOOLS.md`):
  - `vgm2psg` (FreeBASIC) takes DefleMask/Furnace VGM and VGZ exports. Timing is drift-free, the loop sounds the same as the first pass, and compression is built in.
  - `ftxt2vgm` (FamiTracker text export → VGM) turns the existing NES songs into PSGlib data directly.
  - The driver plays every tune at its authored rate on both NTSC and PAL consoles (verified in an emulator).

## C. Mod2PSG2 (+ its PSGMOD-style replayer)

- **Tracker:** a Windows tracker made for the SN76489, with its own module format and instruments.
  - It imports `.MOD`.
  - It imports and exports `.MID` and VGM.
- **Driver:** a Z80 replayer exists.
- **What it costs us:** it is old (2009 era) and unmaintained, and its replayer would also need porting to z80asm. Furnace has largely replaced it.

## D. Our own driver (most work, most control)

- **Option D1: from Furnace.** Read Furnace's `.fur` (or its command-stream export) with a FreeBASIC converter, and write a pure z80asm driver designed for this engine:
  - SFX priorities, 2 SFX channels
  - banked data read from the librarian
  - an FM path later
- **Option D2: keep the FamiTracker workflow.** (`ftxt2vgm` already covers the data side for 2A03 songs: FamiTracker text → VGM → PSGlib.) SnevenTracker is FamiTracker retargeted to the SN76489. If its text export is usable (to be checked), a FamiTone-style converter (`text2data` for SN) plus a small driver gives the team the exact workflow it has on NES: FamiTracker UI, text export, converter.

## What happens to the existing NES songs

Every song has to be re-arranged whatever we pick, because the 2A03 and the SN76489 are different instruments:

- the triangle bass has to move to a square channel
- the pulse duty cycles are gone
- DPCM is gone
- noise works differently

Furnace can import FamiTracker modules, so `.ftm` → Furnace → retarget to SMS is a reasonable starting point for options A, B and D1.

Without re-arranging, `ftxt2vgm` gives a direct automatic conversion. It raises out-of-range triangle bass by octaves, drops duty and DPCM, and maps the noise onto the 3 SN rates. Use it to hear every NES song on the SMS right away, or to fill in until a proper arrangement exists.

FamiTracker files present in MK1_NES:

| Games | Files |
|---|---|
| 07–12 | `ogt/music.ftm` + `ogt/sounds.ftm` (12 also has `music_full.ftm`) |
| 01–04 | `sfx/music.ftm` |
| 05 | `sfx/jill_stage1.ftm` |
| 06 | none |

The SFX of 01–06 only exist as converted FamiTone data (`dev/sounds.s`), not as `.ftm`.
