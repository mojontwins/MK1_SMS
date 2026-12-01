# MK1_SMS

AGNES (MK1 for NES) on the **Sega Master System**, built with **z88dk's own toolchain only**: sccz80, z88dk-z80asm, appmake. No SDCC.

Target: standard Sega-mapper cartridge, 128 KB. The engine sits in the fixed banks 0–1 (32 KB). Graphics, maps, enemies, text, music and SFX go in banks 2–7, packed by the `agnes_lib` librarian.

This is a separate project from AGNES for NES. It doesn't need to stay compatible with it.

## Layout

| Path | What |
|---|---|
| `neslib_sms/` | Standalone neslib-style hardware library in pure Z80: display, sprites, palettes/fades, pads, scroll, banks, VRAM, resources by id. Sound adapters: PSGlib with PAL/NTSC rate compensation, or none. Has its own README |
| `sms_runtime/` | Engine-side runtime: minimal crt0, engine hot paths in Z80 (`printer_sms.asm`, `general_sms.asm`), headers |
| `tools/` | FreeBASIC tools: `agnes_lib` (bank librarian + ROM builder), `vgm2psg` (VGM/VGZ → PSGlib), `ftxt2vgm` (FamiTracker text → VGM), Linux-compatible PNG helpers, `rle44/53mapchrrom` with `platform=sms` |
| `scripts/` | Asset and music pipelines, analysis scripts |
| `toolchain/` | z88dk build scripts (Linux + Windows) with the sccz80 char-promotion fix (`patches/0003`), the FreeBASIC `libtinfo.so.5` shim |
| `patches/` | Changes to MK1_NES sources/tools used by the study |
| `test/` | Emulator harnesses (headless Gearsystem), the music/rate tests, and the phase-0/1 probe ROMs |
| `docs/` | Study findings, hot-path analysis, modifications, music options and music tools, z88dk issues ready to file |

On Windows, every `.sh` has a `.bat` counterpart.

## Status

- **Toolchain:** z88dk with the sccz80 char-promotion fix, and FreeBASIC tools on Linux and Windows.
- **neslib_sms:** complete and tested.
- **Librarian:** complete and tested.
- **Music pipeline:** DefleMask/Furnace VGM and FamiTracker text → PSGlib. Tunes play at the same tempo on PAL and NTSC.
- **Next:** port *Sgt. Helmet's Training Day* as the pilot game, starting with automatic conversion of its assets. Then Jet Paco, Cheril the Writer and Espitene.

## Start here

- `docs/FINDINGS.md`: what was learned, with measurements.
- `docs/MUSIC_TOOLS.md`: the music pipeline.
- `neslib_sms/README.md`: the hardware library.
