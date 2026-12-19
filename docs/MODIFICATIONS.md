# Modifications made during the study

Nothing in your MK1_NES repository was changed: every modification was made to *copies*. This file lists each change, why it was needed and where it lives in this package.

## A. FreeBASIC 1.10.1 (the archive you attached)

| # | Change | Why | Where |
|---|---|---|---|
| A1 | Built `libtinfo.so.5` compatibility shim (C, 20 lines) exporting `tgetflag tgetent tputs tgoto tgetstr UP BC PC ospeed` under version `NCURSES_TINFO_5.0.19991023`, forwarding to `libtinfo.so.6` via `dlopen` | `fbc` fails to start on current distros: `libtinfo.so.5: cannot open shared object file`; a plain symlink fails the symbol-version check | `shim/libtinfo5_shim.c`, `shim/libtinfo5.map`, `shim/build_shim.sh` |
| A2 | Symlinks `libXpm.so`, `libXrandr.so`, `libgpm.so` → their `.so.N` in the shim dir, passed with `fbc -p` | fbgfx programs link `-lXpm -lXrandr -lgpm`; unversioned names come only with `-dev` packages | `shim/build_shim.sh` |

FreeBASIC itself was not modified. Run it as `LD_LIBRARY_PATH=<shimdir> fbc -p <shimdir> …`; `scripts/build_fb_tools_linux.sh` does this for you, and only if `fbc` can't start on its own.

## B. AGNES FreeBASIC tools (`src/utils`, copied)

| # | Change | Why | Where |
|---|---|---|---|
| B1 | `pnginterface.bas`: `#define __LIBPNG_VERSION 12` → choose `16` under `__FB_LINUX__`, `12` elsewhere, overridable with `-d __LIBPNG_VERSION=n` | With the 1.2 header, `png_create_read_struct("1.2.53")` fails against libpng 1.6 → every PNG load fails | `patches/0001-pnginterface-libpng16-on-linux.patch`; patched file `tools_linux/pnginterface.bas`; original kept as `tools_linux/pnginterface.ORIGINAL.bas` |
| B2 | New `fbpng_compat.bi/.bas`: `png_load`, `png_save` (libpng writer, BGRA→RGBA), `png_destroy`, `png_dimensions` on top of `pnginterface.bas` | `namgen`, `chrview` and `ponedor` use `fbpng.bi`, which links a Windows-only COFF `libfbpng.a` | `tools_linux/` |
| B3 | In the copied `namgen.bas`, `chrview.bas` and `ponedor.bas`: `#include "fbpng.bi"` → `#include "fbpng_compat.bi"` (done by sed in the build script) | uses B2 | `scripts/build_fb_tools_linux.sh` |
| B4 | Per-tool module lists (`mtparser.bas` for pencompiler, mscmk1, binpaster, rle*mapchrrom, …) | Linking failed with `undefined reference to PARSETOKENIZESTRING` | `scripts/build_fb_tools_linux.sh` |
| B5 | `\` → `/` in `.spt` import scripts (copy only) | Linux paths; `/` also works on Windows | `scripts/agnes_assets_linux.sh` |
| B6 | Linux version of the asset half of `compile.bat` (pals, chr, enems, enembehs, map, script). Music/SFX steps omitted (FamiTone tools, not used on SMS) | Prove the Linux tools reproduce the Windows outputs: they do, byte for byte | `scripts/agnes_assets_linux.sh`, `logs/asset_pipeline_*.txt` |

Not fixed, only reported: `chrview` and `ponedor` also need `gui.bas` (Lothar Schirm's Simple GUI), which isn't in the repo.

## C. z88dk (built from source, copied)

| # | Change | Why | Where |
|---|---|---|---|
| C1 | `src/appmake/ti8xk.c` replaced by a stub (original renamed `ti8xk.c.needs-gmp`) | `libgmp-dev` was not installable here; GMP is used only by the TI-83+/84+ flash-app signer. `+sms` is unaffected | `reference/z88dk/appmake_ti8xk_nogmp_stub.c`; done automatically by `scripts/build_z88dk_minimal.sh` when `gmp.h` is missing |
| C2 | Built only the native binaries + `libsrc TARGETS=sms`. zsdcc deliberately not built | Requirement: z88dk's own compiler/assembler/linker only | `scripts/build_z88dk_minimal.sh` |

z88dk's libraries were not modified. The `clear_vram` slowness (FINDINGS §5.3) is worked around *in the program* by overriding the symbol (D3), and reported here so it can be fixed upstream with one line: `ld hl,$4000` → `ld hl,$0040`.

## D. New code written for the study

| # | What | Where |
|---|---|---|
| D1 | Phase-0 probe ROM: AGNES-style C (`probe.c`), banked data (`bank2.c`, `#pragma bank 2`), PSG music include | `phase0_probe/` |
| D2 | Prototype HAL core in z80asm: vblank ISR (update queue → SAT → CRAM → scroll → frame counter → PSGFrame), `vdp_set_addr/vdp_put/vdp_reg` (fastcall) | `phase0_probe/hal.asm` |
| D3 | `clear_vram` override: 16 KB with `OUT (C),A` × 16 per `DJNZ`, display off (3.5 frames instead of 45) | `phase0_probe/hal.asm` (end of file) |
| D4 | `build.sh` with SDCC guard + list of tools invoked | `phase0_probe/build.sh` |
| D5 | Headless Gearsystem harness: screenshots, scripted input, RAM dump, function-level cycle profiler | `emu_harness/smsshot.cpp`, `build_smsshot.sh` |
| D6 | Profile symboliser against z88dk `.map` files | `emu_harness/symprof.py` |
| D7 | Inventory generator (asm, neslib calls, NES-isms, plain char, HUD, divergence, RAM, sizes) | `scripts/inventory.sh` → `inventory/` |
| D8 | sccz80 compile probe for any AGNES `dev/` folder | `scripts/sccz80_compile_probe.sh` → `logs/sccz80_probe/` |
| D9 | Game-frame A/B test (two builds, same input, all RAM compared every game frame); smsshot `--trace`, `--sync`, `--watch`, `--vwatch`; VRAM dump | `test/emu/ab_test.py`, `test/emu/smsshot.cpp` |
| D10 | Unpacked maps for the data banks (`MAP_FORMAT_RAW_CHRROM`): 192 bytes per screen, any tile 0–255, identical screens stored once; same list file and outputs as `rle44mapchrrom platform=sms` | `tools/rawmapchrrom.bas` |

## E. Plan document corrections (claude.ai doc)

| # | Correction |
|---|---|
| E1 | "~4,900 lines" → "~8,200 lines (~4,900 without the module folders)" |
| E2 | `PSGPause/PSGResume` → `PSGSilenceChannels/PSGRestoreVolumes` (z88dk's PSGlib has no pause API) |
| E3 | `#pragma constseg BANK_0x` → `#pragma bank N` (verified: CODE_N/RODATA_N in BANK_0N at 0x8000) |

# Part 2 (second round)

## F. FreeBASIC tools

| # | Change | Why | Where |
|---|---|---|---|
| F1 | **New tool `agnes_lib`**: bank librarian (`pack`) and ROM builder (`rom`) | 128 KB Sega-mapper target; data in banks 2-7 with an index | `tools_linux/agnes_lib.bas` (built by `scripts/build_fb_tools_linux.sh`) |
| F2 | `rle44mapchrrom` / `rle53mapchrrom`: new `platform=sms` mode: one `.bin` per map, a librarian list fragment, `_CHRROM`/`_BASE` defines mapped to `LIB_*_BANK/_ADDR`. NES mode unchanged (byte-identical output verified) | Maps that were in CHR-ROM go to data banks | `patches/0002-rle44mapchrrom-platform-sms.patch`, `patches/0002-rle53mapchrrom-platform-sms.patch` |
| F-tut1 | `agnes_lib rom` reads zcc's map: it says how full the fixed banks and RAM are, and stops when the code doesn't fit in 32 KB (before, the code ran into bank 2 and the error was about something else) | Found while writing `docs/es/tutorial-cap14.md` | `tools/agnes_lib.bas` |
| F-tut2 | `smsgfx` warns when the sprites (from tile 256) are more than 192 and would be written over the name table | Chapter 15 | `tools/smsgfx.bas` |
| F-tut3 | `pencompiler` brought from MK1_NES (same output for Espitene), with errors for unknown commands, values out of range and bad `RETURN`s | Espitene's `script/enembehs.spt` could not be rebuilt from this repository | `tools/pencompiler.bas` |

## G. z88dk

| # | Change | Why | Where |
|---|---|---|---|
| G1 | sccz80 `plnge2b()`: result of `char ± char/const` retagged as `int` | Integer-promotion bug: shifts, divisions and constant comparisons of such sums used the low byte only | `patches/0003-sccz80-char-arith-integer-promotion.patch`; `PATCH_SCCZ80=1 scripts/build_z88dk_minimal.sh`; issue text in `upstream/` |

## H. New SMS runtime (`sms_runtime/`)

| File | What |
|---|---|
| `crt0_agnes.asm` | Minimal startup (vectors, mapper, VDP, RAM/DATA, fast VRAM clear, PSG silence); replaces z88dk's classic `sms_crt0` via `zcc -crt0=` |
| `hal_sms.asm` + `neslib_sms.h` | The neslib API in pure Z80: IRQ, sprites, palettes/fades, pads, scroll, banks, random, VRAM, RLE, memfill/delay, PSGlib glue with banked music/SFX |
| `fade_tables.inc`, `pad_tables.inc` | Generated tables (brightness 0..8 for 64 colours; SMS pad → NES PAD_* bits, A/B swappable) |
| `printer_sms.asm` | Engine `printer.h` hot paths in Z80: `ul_putc`, `clear_update_list`, `p_t`, `draw_tile`, `update_list_tile`, `map_set`, `get_byte`, `pr_str`, `pr_ul_str`, `cls` |
| `general_sms.asm` | Engine `general.h` hot paths in Z80: `cm_two_points`, `cm_three_points`, `collide`, `collide_in`, `saturate`, `add_sign` |
| `lib_sms.asm` + `lib_sms.h` | Librarian runtime: `lib_map`, `lib_bank`, `lib_addr`, `lib_size`, `lib_vram`, `lib_copy`, `LIB_MAP_CONST` |
| `chrrom_sms.h` | `CHR_SEEK` / `CHR_SKIP_DUMMY` / `CHR_READ`: CHR-ROM data reads become banked pointer reads |

## I. Engine (to be applied in the port; tested by compiling 08 and 12)

| # | Change | Where |
|---|---|---|
| I1 | The 29 CHR-ROM read lines rewritten to the `CHR_*` macros, `gp_chr` added to `ram/zp.h`, `chrrom_sms.h` included from `definitions.h` | `patches/0004-engine-chrrom-macros.py` |

## J. Tests and probes

| What | Where |
|---|---|
| 128 KB probe ROM using everything above (custom crt0, asm HAL, librarian banks 2/5/7, music from a non-mapped bank) | `phase1_probe/` (`build.sh`, `probe1.c`, `data/probe.lst`, `probe1_128k.sms`, `shots/`) |
| Randomized on-target A/B test: `general_sms.asm` vs the original C | `phase1_probe/tests/` and `logs/test_general_*.txt` |
| Static hot-path survey of sccz80 output | `scripts/hotpath_static.py` and `logs/hotpaths/` |
