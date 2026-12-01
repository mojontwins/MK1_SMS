# AGNES → Sega Master System: study package

> **Note (repository import).** This is the README of the original study ZIP (v5). Its paths refer to the ZIP layout. In this repository: `neslib_sms/` and `sms_runtime/` are at the root; `tools_linux/` → `tools/`; `emu_harness/` → `test/emu/`; `phase0_probe/`, `phase1_probe/` → `test/probes/phase0`, `test/probes/phase1`; `shim/` and the z88dk build scripts → `toolchain/`; `patches/0003` → `toolchain/patches/`; `inventory/`, `logs/`, `upstream/` → `docs/`. Built ROMs, screenshots and the third-party test tune were not imported (the probes now use a converted MK1_NES tune).

This is the companion to the plan document "AGNES → Sega Master System port plan" (claude.ai doc). It holds the detailed findings, every modification made during the study, the scripts that reproduce them, and a working Phase-0 test ROM built only with z88dk's native toolchain.

## Read in this order

1. **`FINDINGS.md`**: everything learned, with measurements. §0 is a one-page summary; Part 2 (§9 onward) covers the 128 KB cartridge, the librarian, the crt0, the sccz80 bug and the HAL.
2. **`HOTPATHS.md`**: how the hot paths were identified, what is already in Z80 with before/after cycle counts, and the order for the rest.
3. **`MUSIC.md`**: the SMS music/SFX options (trackers, drivers, formats).
4. **`MODIFICATIONS.md`**: every change made (all to copies) and why.
5. **`phase1_probe/shots/p1_sheet.png`**: the 128 KB probe ROM running on the new runtime.

## Windows

Every `.sh` has a `.bat` counterpart next to it (`scripts/build_fb_tools.bat`, `scripts/agnes_assets.bat` and `scripts/build_z88dk_windows.bat` are the Windows versions of the `*_linux.sh` / `build_z88dk_minimal.sh` scripts). The `.bat` files are untested (no Windows here); please report anything that breaks.

## Folder map

| Path | Contents |
|---|---|
| `FINDINGS.md` | Detailed findings: codebase analysis, FreeBASIC on Linux, z88dk SMS internals, probe ROM, profiling, sccz80 compile probe, plan corrections |
| `MODIFICATIONS.md` | What was changed, why, and where |
| `neslib_sms/` | **Standalone hardware library** (neslib API in pure Z80 for z88dk): `include/`, `src/`, `lib/` (`neslib_sms.lib` + sound adapters `neslib_sms_psglib.lib` / `neslib_sms_nosound.lib`), `build_lib.sh/.bat`, `examples/stock_crt/` (works with z88dk's stock crt0), its own `README.md` |
| `sms_runtime/` | Engine-side code: `crt0_agnes.asm` (minimal crt0), `printer_sms.asm` and `general_sms.asm` (AGNES engine hot paths in Z80) + `engine_sms.h`, `chrrom_sms.h`, `sccz80_workarounds.h` |
| `phase1_probe/` | 128 KB Sega-mapper probe on the new runtime: `build.sh` (zcc with `-crt0`, then `agnes_lib pack` + `agnes_lib rom`), `probe1.c`, `data/` (resource list, generated banks and index), `probe1_128k.sms`, `shots/` (screens and profiles), `tests/` (asm vs C A/B test) |
| `upstream/` | Ready-to-file z88dk issues: the sccz80 char-promotion bug (with fix) and the classic `clear_vram` 64 KB loop |
| `phase0_probe/` | Test ROM: `probe.c` (AGNES-style C), `hal.asm` (prototype HAL core + vblank ISR + `clear_vram` override), `bank2.c` (`#pragma bank 2`), `build.sh` (SDCC guard), `probe.sms` (built ROM, 48 KB), `probe.map`, `build.log` |
| `phase0_probe/shots/` | Emulator screenshots and cycle profiles (boot, steady state, before/after the `clear_vram` fix) |
| `emu_harness/` | `smsshot.cpp` (headless Gearsystem: screenshots, input, RAM dump, profiler), `build_smsshot.sh`, `symprof.py` |
| `scripts/build_z88dk_minimal.sh` | Builds z88dk's native tools + `+sms` libraries (no zsdcc) |
| `scripts/build_fb_tools_linux.sh` | Builds all AGNES FreeBASIC tools on Linux, applying the fixes |
| `scripts/agnes_assets_linux.sh` | Linux equivalent of the asset steps of `compile.bat` |
| `scripts/inventory.sh` | Regenerates `inventory/` from an MK1_NES checkout |
| `scripts/sccz80_compile_probe.sh` | Compiles any AGNES `dev/` folder with sccz80 to find incompatibilities |
| `scripts/hotpath_static.py` | Per-function size and runtime-helper count of sccz80 output (hot-path survey) |
| `shim/` | `libtinfo.so.5` shim so FreeBASIC 1.10.1's `fbc` runs on current distros |
| `patches/` | `0001` pnginterface libpng16 · `0002` rle44/rle53mapchrrom `platform=sms` · `0003` sccz80 char-promotion fix · `0004` engine CHR-ROM reads → `CHR_*` macros (script) |
| `tools_linux/` | `agnes_lib.bas` (the bank librarian + ROM builder), `fbpng_compat.bi/.bas` (replaces Windows-only `libfbpng.a`), patched and original `pnginterface.bas` |
| `inventory/` | 6502 asm sites, neslib call sites, NES-only constructs, HUD code, RAM vars, source sizes, example divergence |
| `logs/` | FreeBASIC tool build results, asset pipeline run and comparison, sccz80 probe logs for the template and all 12 examples, object sizes, the HAL API union |
| `reference/z88dk/` | Excerpts and headers from z88dk used as evidence (`sms.cfg`, crt0 interrupt/banking sections, `SMSlib.h`, `PSGlib.h`, classic `sms.h`, the slow `clear_vram.asm`, the sccz80 pragma parser). z88dk and SMSlib licences included |

## Versions used

- MK1_NES @ `ec3fbcc` (2019-02-20)
- z88dk @ `4f6eec2` (2026-10-31)
- FreeBASIC 1.10.1 linux-x86_64
- Gearsystem (master, 2026-10-31), used only through `emu_harness`, not redistributed

## Third-party content

- `phase0_probe/my_mission.psg`: Shiru's "My Mission", as shipped in `z88dk/examples/sms`. Used here as a test tune only.
- `reference/z88dk/*`: from z88dk (Clarified Artistic License; see `LICENSE`) and SMSlib (see `SMSlib_LICENSE`).
- Gearsystem (GPL-3.0) is not included. `build_smsshot.sh` compiles the harness against your own checkout.
