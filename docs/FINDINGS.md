# AGNES → Sega Master System: detailed findings

Study date: 2026-10-31 (two rounds; Part 2 at the end covers the 128 KB cartridge, librarian, crt0 and Z80 hot paths).

**Sources examined:**

| Source | Revision |
|---|---|
| MK1_NES (AGNES) | `mojontwins/MK1_NES` @ `ec3fbcc` (2019-02-20) |
| z88dk | `z88dk/z88dk` @ `4f6eec2` (2026-10-31, nightly source) |
| FreeBASIC | 1.10.1 linux-x86_64 (the archive you attached) |
| Gearsystem | `drhelius/Gearsystem` (emulator core, used headless for testing) |

The plan document (claude.ai doc "AGNES → Sega Master System port plan") has the strategy. This file gives the evidence behind it. Section 7 lists what the hands-on tests changed in that plan.

Every number below was measured or grepped, not estimated, unless it says otherwise. The raw outputs are in `inventory/`, `logs/` and `phase0_probe/shots/`.

---

## 0. Headline results

1. **The native z88dk toolchain works for SMS today, and it was verified end to end.**
   - z88dk was built from source: sccz80, z80asm, appmake and the `+sms` libraries, with no SDCC anywhere.
   - A 48 KB test ROM (`phase0_probe/`) was built with `zcc +sms` using only `z88dk-sccz80`, `z88dk-z80asm`, `z88dk-copt`, `z88dk-ucpp`, `z88dk-zpragma` and `z88dk-appmake`. The build log is checked automatically.
   - The ROM was run in an emulator and exercises:
     - an AGNES-style update list
     - a 2-digit printer
     - a metatile renderer with H/V-flipped tiles
     - runtime `map_set`
     - metasprites from a separate sprite pattern bank
     - **assets in ROM bank 2 via sccz80's `#pragma bank 2`**
     - PSGlib music from the vblank ISR
     - the console Pause button (NMI)
2. **All of AGNES's C compiles under sccz80, with 4 mechanical edits.** That covers the `src/dev` template and all 12 examples (0 errors each). Only harmless pointer-sign warnings remain.
   - The edits: remove the cc65 ZEROPAGE pragmas, remove `#pragma zpsym`, drop `__fastcall__`, and neutralise the 6502 inline asm.
   - The resulting objects leave exactly **32 functions** unresolved. That list *is* the HAL the port has to write (§3.4).
3. **The FreeBASIC tool chain runs natively on Linux and produces output identical to the Windows build.**
   - 12 of 14 tools build. The other 2 need a GUI library that isn't in the repo.
   - Running the template's asset pipeline on Linux reproduces the committed `tileset.chr`, `tiledata.h`, `spritedata.h`, `enems0.h`, `compiled_enems.h`, `map0.h`, `mscnes.h` and `palettes.h` **byte for byte**, apart from path strings in comments.
4. **sccz80 code size fits.** The largest example (12 Espitene) compiles to 19.5 KB code + 7.2 KB const data, which fits the fixed 32 KB area. Engine RAM is 0.8–1.4 KB out of the SMS's 8 KB.
5. **sccz80 speed: workable, but hot paths must be assembly.**
   - Measured in C, the metasprite writer costs ~720 cycles per hardware sprite, and the 2-digit printer ~2,400 cycles per call (`/10` division alone is ~890).
   - neslib does these in 6502 asm today, so the HAL will too (§5.4).
6. **A z88dk library inefficiency was found and worked around.** The classic `clear_vram` writes VRAM 4× over: 65,344 bytes instead of 16,384, about 45 frames at boot. Overriding it in the HAL cut the probe's time-to-first-picture from ~62 frames to ~20 (§5.3). This is worth reporting upstream.

---

## 1. The AGNES codebase (MK1_NES)

### 1.1 Layout and size

- `src/dev` is the engine *template*. Every `examples/NN/dev` is a full copy of the engine, tuned per game. How far each has diverged from the template (`inventory/examples_divergence.txt`, counted per file) runs from 10 files (09 Cadàveriön) to 110 files (02 Jet Paco): 01–06 are older engine generations (94–110 files differ), 07–12 are close to the template (10–50).
  - So "port the engine" really means: port the template, then re-apply each game's changes. 07, 09, 10 and 11 are the cheapest to re-sync.
- The template is **8,221 lines of C** across 88 files, including `engine/enemmods`, `engine/mapmods` and `engine/playermods` (1,786 lines). See `inventory/source_sizes.txt`.
- **The 6502 runtime to replace** is `neslib.s` (998 lines, Shiru's neslib + AGNES additions) plus `crt0.s` (265 lines), plus FamiTone2 (`famitone2.s`) and the music/SFX data in `.s` files.

### 1.2 6502 inline assembly: 161 lines, 4 files, 9 sites

Full list in `inventory/asm_6502.txt`.

| File | Function | Lines | What it does | C equivalent available? |
|---|---|---|---|---|
| `definitions.h` | `SET_FROM_PTR(v,p)` macro | 1 | `v = *p` (cc65 generated worse code) | trivial: `v = *p;` |
| `engine/printer.h` | `ul_putc` | 15 | append (MSB, LSB, value) to update list, `gp_addr++` | yes, in comment |
| `engine/printer.h` | `p_t` | 9 | 0–99 → two digits (Bregalad's subtract-10 loop) | write it; on Z80 use the same subtract loop in asm, **not** `/10` (§5.4) |
| `engine/printer.h` | `upd_attr_table` | 44 | NES attribute-table maintenance | **deleted on SMS**: palette bits live in each name-table word |
| `engine/printer.h` | `map_set` | 19 | `map_buff`/`map_attr` update + `update_list_tile` | yes, in comment |
| `engine/enengine.h` | persistence copy (top of file) | 10 | `ep_* [gpjt] = en_* [gpit]` | trivial loops |
| `engine/enengine.h` | `enems_update_unsigned_char_arrays` | 27 | write back `_en_*` temporaries into arrays | trivial |
| `engine/enengine.h` | `enems_move` (load part) | 27 | load arrays into `_en_*` temporaries | trivial |
| `engine/tile_chac_chac.h` | `chac_chacs_add` | 9 | 4 array stores | trivial |

The "temporaries" pattern (`_en_x = en_x [gpit]`, then work on scalars, then write back) was designed for cc65. It is also the right pattern for sccz80, because scalar globals are `ld a,(nn)` while indexed arrays cost an index computation. Keep it.

### 1.3 neslib API surface

Full call sites in `inventory/neslib_calls.txt`.

**Counts in the template** (call sites, excluding the prototypes in `neslib.h`; the round-1 figures counted those too, so each was 1 higher):

- `sfx_play` 38, `rand8` 13, `oam_meta_spr` 11, `vram_adr` 11, `ppu_waitnmi` 9, `vram_put` 9
- `pal_bright` 5, `ppu_off` 5, `oam_spr` 4, `pad_read` 4, `delay` 4, `pal_bg` 4, `music_stop` 4
- `memfill`, `oam_hide_rest`, `vram_write`, `music_pause`, `scroll`, `pal_spr`, `ppu_on_all`: 3 each
- `pad_poll`, `vram_fill`, `bank_bg`, `music_play`, `set_vram_update`, `oam_clear`: 2 each
- `bank_spr`, `ppu_system`: 1 each

**Unresolved after compiling *all* projects with sccz80** (`logs/sccz80_probe/HAL_API_UNION.txt`; the number is how many of the 13 projects need it):

- **Needed by all 13:** `vram_write vram_put vram_fill vram_adr sfx_play set_vram_update scroll ppu_waitnmi ppu_on_all ppu_off pal_spr pal_bright pal_bg pad_poll oam_meta_spr oam_clear music_stop music_play music_pause delay bank_spr bank_bg`
- **Needed by some:** `rand8`(11) `oam_spr`(9) `oam_hide_rest`(9) `unrle_vram`(7) `ppu_system`(7) `memfill`(7) `set_rand`(6) `bankswitch`(5) `pal_col`(3) `vram_read`(2) `split`(1) `ppu_mask`(1)
- **Data symbols:** songs (`m_title`, `m_ingame`, `m_gover`, `m_cuts`, …) and, in 01 Sgt. Helmet, `e_scripts`/`f_scripts` from asm files.

### 1.4 NES-only constructs

Grep counts in the template; full list in `inventory/nes_isms.txt`.

| Construct | Hits | SMS decision |
|---|---|---|
| `SCROLL_Y` / `SPRITE_ADJUST` / `TOP_ADJUST` | 30 | SMS branch in `autodefs.h`: TOP_ADJUST 0, SCROLL_Y 0, sprite Y −1 |
| `VRAM_READ` (`*(0x2007)`) | 25 | Used by "data in CHR-ROM" modes (below) and persistence. On SMS, read data from a mapped ROM bank instead |
| `attr_table` / `upd_attr_table` | 14 / 7 | Deleted |
| literal `0x2000` (name table) | 11 | `NT_ADR(x,y)` macro = `0x3800 + ((y<<5)+x)*2` (proven in the probe) |
| `GAME_AREA_*` | 8 | Single layout on SMS |
| `ptr1` (cc65 zero-page pointer, inside asm) | 6 | Disappears with the asm |
| `ppu_system` / `ntsc` | 5 | VDP line count, or region from the TV-type check |
| `MAP_CLEAR_LIST_ADDRESS` (+`0x2c40`) | 4 (+1) | RAM array (SMS has 8 KB) |
| `0x23c0` (attribute table address) | 3 | Deleted |
| `bank_bg` / `bank_spr` | 3 | No-op, or VRAM tileset upload |
| `ZEROPAGE` / `zpsym` | 3 | Removed (the probe proves sccz80 needs nothing in their place) |
| `PAD_SELECT` / `PAD_START` | 3 | Start = Pause NMI latch, Select = configurable combo |
| `split` | 1 | Line interrupt or drop |
| plain `char` declarations | **0** | Good news: the engine always writes `unsigned char`/`signed char`. The probe shows sccz80's plain `char` **is signed** ("C S" on screen), so this matters for any new code |

**Data in CHR-ROM.** `ENEMS_IN_CHRROM`, `MAP_FORMAT_RLE53_CHRROM` and `MAP_FORMAT_RLE44_CHRROM` are enabled in 08 Cheril the Writer and 12 Espitene. They store maps and enemies *in CHR-ROM* and read them through the PPU (`bankswitch` + `vram_adr` + `VRAM_READ` with a dummy read).

On SMS the same data simply goes into a 16 KB ROM bank. The readers become pointer reads after `MAPPER_SLOT2 = bank` (the probe does exactly this), and the `rle*mapchrrom` tools emit a banked C/asm array instead of a CHR blob. The `#ifdef`s are already there, so this is a clean substitution.

### 1.5 HUD

The full grep is in `inventory/hud.txt`.

- `hud_update()` in `engine/frame.h` redraws a counter only when it changes (`o* != p*`). It prints with `p_t()` at `*_X/*_Y` char coordinates through the update list.
- The only sprite in the HUD is the inventory metasprite (`HS_INV_X/Y`).
- Game-specific additions go through `my/extra_hud_update.h` and `my/game_frame.h`.

This is already the isolation you described. On SMS the `p_t()` calls can either:

- target BG cells (224-line mode or a HUD inside the play area), or
- be redirected to a sprite printer that writes reserved SAT slots: same change-detection logic, different sink.

### 1.6 RAM

Measured from the sccz80 objects (`logs/sccz80_probe/OBJECT_SIZES.txt`, `bss_compiler`):

- the template uses 791 bytes
- examples range from 798 (02 Jet Paco) to 1,357 bytes (08 Cheril the Writer)

The SMS has 8,177 bytes free after the crt (appmake's notice). Room is ample for the SAT shadow (192 B), a 4-byte-record update list, map persistence in RAM, and the stack.

---

## 2. FreeBASIC conversion tools on Linux

### 2.1 What happened, step by step

1. **`fbc` does not start on a current distro.** The error is `error while loading shared libraries: libtinfo.so.5`.
   - The prebuilt 1.10.1 Linux binary was linked against ncurses 5. It needs only `tgetflag`, `tgetent`, `tputs`, `tgoto`, `tgetstr` and the globals `UP`, `BC`, `PC`, `ospeed`, versioned `NCURSES_TINFO_5.0.19991023`.
   - Symlinking `libtinfo.so.6` fails the version check.
   - **Fix:** a 20-line shim (`shim/`) that exports those symbols under the old version tag and forwards to `libtinfo.so.6`. Alternatively, install `libtinfo5` if your distro still has it.
2. **fbgfx programs fail to link** (`-lXpm -lXrandr -lgpm` not found) when the `-dev` packages are absent. The runtime `.so.N` files exist, so `shim/build_shim.sh` symlinks unversioned names into the shim directory, which is passed with `fbc -p`.
3. **Some tools need extra modules on the command line.**
   - `pencompiler`, `mscmk1`, `binpaster`, `rle53mapchrrom` and `rle44mapchrrom` fail with `undefined reference to PARSETOKENIZESTRING`. They need `mtparser.bas` too. The Windows `.bat` files presumably passed it.
   - The module list per tool is encoded in `scripts/build_fb_tools_linux.sh`.
4. **`mkts` builds but every PNG load fails at runtime** with `png_create_read_struct() failed`.
   - Cause: `pnginterface.bas` starts with `#define __LIBPNG_VERSION 12`, so FB's `png.bi` selects `png12.bi`. That passes the version string `"1.2.53"` to `png_create_read_struct`. libpng 1.6 rejects mismatched major/minor versions and prints `Application built with libpng-1.2.53 but running with 1.6.43`.
   - **Fix** (`patches/0001-pnginterface-libpng16-on-linux.patch`): choose `__LIBPNG_VERSION 16` when `__FB_LINUX__`, keep 12 elsewhere, and allow `-d __LIBPNG_VERSION=…` to override. FB 1.10.1 ships `png16.bi`, and `pnginterface.bas` compiles unchanged against it.
   - A first quick hack (passing `"1.6.43"` literally) also worked, but the header switch is the correct fix.
5. **`namgen`, `chrview` and `ponedor` include `fbpng.bi`,** which links the bundled `libfbpng.a`. That file is a Windows COFF archive (`file` reports "Intel 80386 COFF").
   - **Fix:** `tools_linux/fbpng_compat.bi/.bas`. It implements the subset those tools call (`png_load`, `png_save`, `png_destroy`, `png_dimensions`) on top of `pnginterface.bas`, plus a libpng writer for `png_save`. With it, `namgen` builds.
6. **`chrview` and `ponedor` also need `gui.bas`:** Lothar Schirm's "Simple GUI", whose header `gui.bi` is in the repo but whose implementation isn't (`OpenWindow`, `Button_New`, `Label_New`, `Window_Event_Close` are undefined). The build script reports them as SKIP. Add `gui.bas` from its author to build them.
7. **Paths.** `.spt` scripts and `compile.bat` use `..\dev\...`. `scripts/agnes_assets_linux.sh` converts `\` to `/` in a *copy* of the project (forward slashes also work on Windows, so this could be changed upstream).
8. **Stray message.** `mkts mode=pals` prints `could not open image file` with an empty name before doing its job correctly. It is harmless: an attempt to open the unset `in=` file.

**Build result** (`logs/tool_build_summary.txt`):

- **OK:** binpaster, eneexp3, fillto, mapcnvnes2, mkts, mscmk1, namgen, pencompiler, rle44mapMK1, rle44mapchrrom, rle53mapMK1, rle53mapchrrom
- **SKIP** (needs `gui.bas`): chrview, ponedor
- **Not FreeBASIC:** `text2data.cpp` and `nsf2data.cpp` are GPL C++ from clbr/nes. They aren't needed for SMS.

### 2.2 Equivalence check

`scripts/agnes_assets_linux.sh` re-implements the asset half of `compile.bat`: palettes, CHR, enemies, enemy behaviours, map and script. It was run on a copy of `src/` and every output compared with the committed file (`logs/asset_pipeline_compare.txt`). All are identical after normalising CRLF and the `\`/`/` in header comments.

`palettes.h` initially differed only in order. `copy /b work\*.h` concatenates alphabetically (`palss0` before `palts0`); the script now does the same.

### 2.3 What `mkts` already has for SMS

`mkts.bas` (4,283 lines) has a `platform=` switch (`nes`, `gb`, `sms`, `sg1000`).

- For `sms`, only `vFlip` (64-hex-char 4bpp patterns) is implemented. The other paths are NES or SG-1000.
- `doScripted` explicitly refuses SG-1000.

So the SMS back end is new work: 4bpp planar tiles, 6-bit colours, 16-bit name-table words with flip-dedupe, pre-flipped sprite tiles and the palette remap. It sits behind an existing switch.

---

## 3. z88dk for SMS: what is really there (from source)

### 3.1 Target configuration (`reference/z88dk/sms.cfg`)

- Default: `CRT0 = lib/target/sms/classic/sms_crt0`, `OPTIONS -O2 -SO2 ... -clib=default -subtype=default`, `CLIB default -lsms_clib -lndos`. This is the **classic library with sccz80**.
- Other CLIB flavours exist (`new`, `sdcc_ix`, `sdcc_iy`), and `-compiler=sdcc` is what the SDCC flavours add. **The port uses none of them.**
- Aliases: `--smslib` (= `-pragma-define:CLIB_SMSLIB=1`) and `--smslib-md`.
- Subtypes: `default` (appmake `-Cz+sms`) and `gamegear` (`.gg`, `__GAMEGEAR__`).

### 3.2 crt0 (`reference/z88dk/sms_crt0_*.asm`)

- **Vblank/line IRQ at `0x38`.**
  1. It reads the VDP status and saves it in `__tms9918_status_register`.
  2. If CLIB_SMSLIB is set, it calls SMSlib's handler.
  3. It increments `_timer`.
  4. It walks `raster_procs`, the hook list that `add_raster_int(fn)` appends to.
  5. Non-vblank interrupts go to `__SMSlib_theLineInterruptHandler`.
  6. The dispatcher saves AF, HL, BC and DE only. **A hook that uses IX/IY must save them** (the probe's `hal_isr` does).
- **NMI at `0x66`** (Pause) toggles `_pause_flag` and calls `pause_procs` (`add_pause_int`). Enabled by default (`TAR__crt_enable_nmi = 1`).
- **`RST 08h` / `RST 18h`** are fast "set VDP address" / "write word with VRAM-safe timing" helpers used by SMSlib.
- **Default VDP init:**
  - name table `0x3800`, SAT `0x3F00`
  - sprite patterns at `0x0000` (classic) or `0x2000` (SMSlib)
  - display off
- **Banking.**
  - `banked_call` with its own bank stack and `__current_bank`, writing `0xFFFF`.
  - Sections `BANK_02 … BANK_1F`, each `org $nn0000 + 0x8000`, containing `CODE_n` and `RODATA_n`.
  - So up to 512 KB of ROM, mapped one 16 KB bank at a time into slot 2.

### 3.3 sccz80 features that matter

- `#pragma bank N` sets the code section to `CODE_N` and the rodata section to `RODATA_N` for the rest of the file (`reference/z88dk/sccz80_stmt_c_dopragma_excerpt.c`). **Proven in the probe:** appmake reports "Adding bank 0x02", and the data reads back correctly after `*(0xFFFF)=2`.
- `#pragma codeseg / constseg / dataseg / bssseg / initseg NAME` (and `--constseg=` etc. on the command line) give finer control. These names match cc65's pragma *names*, but not the cc65 `(push,"…")` syntax.
- `-unsigned` makes every type unsigned by default. It is not needed (the engine has no plain `char`), but it is available.
- `__z88dk_fastcall` (1 argument in HL) and `__z88dk_callee` (callee pops) both work. Used in the probe's HAL.
- Inline asm: `__asm__("…")` with one string, or `#asm … #endasm` blocks. cc65's `__asm__("lda %v", var)` form, with an operand list, is a syntax error. That is why the probe swallows it.
- C globals are visible to asm as `_name`, and asm `PUBLIC _name` is visible to C as `name`.

### 3.4 Libraries usable from sccz80 (`reference/z88dk/SMSlib.h`, `PSGlib.h`, `arch_sms.h`)

- **SMSlib** (devkitSMS port, synced 2017-10-12 per its README). Available:
  - VDP features, scroll, sprite mode, palettes (incl. half-brightness)
  - `SMS_loadTiles`, tile maps, PSGaiden/STM decompression
  - sprite list (`SMS_initSprites`/`addSprite`/`finalizeSprites`/`copySpritestoSAT`)
  - clipping, keys, `SMS_mapROMBank`, SRAM
  - the line-interrupt handler, `SMS_VRAMmemcpy*`
  - The README lists the missing pieces: the 1bpp text renderer and `putchar`.
- **PSGlib:**
  - music: `PSGPlay`, `PSGPlayNoRepeat`, `PSGStop`, `PSGCancelLoop`, `PSGGetStatus`, `PSGSetMusicVolumeAttenuation`
  - SFX: `PSGSFXPlay(sfx, channels)`, `PSGSFXPlayLoop`, `PSGSFXCancelLoop`, `PSGSFXStop`, `PSGSFXGetStatus`
  - other: `PSGSilenceChannels`, `PSGRestoreVolumes`, `PSGFrame`, `PSGSFXFrame`
  - **There is no `PSGPause`/`PSGResume`** (the plan doc has been corrected). `music_pause(1/0)` maps to `PSGSilenceChannels()`/`PSGRestoreVolumes()` plus not calling `PSGFrame` while paused.
- **Classic `sms.h`:**
  - `load_tiles(data, index, count, bpp)` (1bpp→4bpp expansion, used for the font in the probe)
  - `load_palette`, `set_bkg_map`, `scroll_bkg`, `set_sprite`, `read_joypad1/2`
  - `add_raster_int`, `add_pause_int`, `pause_flag`, `vdp_set_reg`, `set_sound_freq/volume`
  - `standard_font` (FONT8.BIN, 256 × 8 bytes)

---

## 4. Phase-0 probe ROM (`phase0_probe/`)

### 4.1 What it is

| File | Role |
|---|---|
| `probe.c` | Written in AGNES style: parameters in globals `_x _y _n _t gp_addr gp_tmap rda rdb`, `void f(void)` functions, NES-named API (`ppu_waitnmi`, `ul_putc`, `p_t`, `pr_ul_str`, `draw_tile`, `map_set`, `oam_meta_spr`, `oam_hide_rest`) |
| `hal.asm` | z80asm. The vblank ISR in HAL order: update queue → SAT → CRAM-if-dirty → scroll regs → frame counter → `PSGFrame`. Also `vdp_set_addr`/`vdp_put`/`vdp_reg` and the `clear_vram` override |
| `bank2.c` | `#pragma bank 2`: a 16×12 metatile screen + a 4-byte signature |
| `music.asm` | z88dk's sample PSG tune (Shiru's "My Mission", as shipped in `z88dk/examples/sms`) |
| `build.sh` | `zcc +sms -v -O3 -m probe.c bank2.c hal.asm music.asm -o probe -create-app`. Refuses to run if an SDCC option appears, and prints which tools ran |

### 4.2 Build evidence (`phase0_probe/build.log`)

```
tools invoked: z88dk-appmake(1) z88dk-copt(8) z88dk-sccz80(2) z88dk-ucpp(2) z88dk-z80asm(6) z88dk-zpragma(2)
OK: no SDCC in the build log
Notice: Available RAM space is 8177 bytes ignoring the stack
Adding main banks 0x00,0x01 (21342 bytes free)
Adding bank 0x02 (16188 bytes free)
→ probe.sms, 49,152 bytes, valid "TMR SEGA" header (Gearsystem: "ROM is Valid. Header found at: 7FF0")
```

### 4.3 Runtime evidence

`phase0_probe/shots/probe_sheet.png` shows frames 20, 64, 100 and 200. Input: right held 30–80, down held 40–60, Pause pressed 150–152.

- **`B OK`.** Bank 2 was mapped and its signature matched, and the screen layout came from the banked array.
- **`C S`.** sccz80 plain `char` is signed: `(char)200 < 0`.
- **`T nn` / `X nn`.** `p_t()` → update list → ISR flush works every frame.
- **Ball sprites.** Metasprites in `(dx,dy,tile)…0x80` format, with tiles taken from `0x2000` (VDP reg 6 = `0xFF`), so BG and sprites each get a 256-tile bank. The sprite moved with the pad.
- **Centre block.** It is metatile 3, drawn with per-tile H/V flips (an SMS-only capability). Every 32 frames `map_set` swaps it to metatile 2 and back, through the update list. This was verified frame by frame.
- **`P`.** After the Pause press, `pause_flag` (set by the crt's NMI handler) is shown.
- **Sound.** `audio_energy 1.4e10` (non-zero) from the emulator's audio buffer: PSGlib was playing.

### 4.4 Emulator harness

`emu_harness/smsshot.cpp` builds against Gearsystem's core (`build_smsshot.sh <Gearsystem dir>`). It:

- runs a ROM headless for N frames
- presses keys on given frames
- writes PPM screenshots and a C000–DFFF RAM dump
- with `--profile a-b out.txt`, uses Gearsystem's built-in **function-level cycle profiler**

`symprof.py` resolves the profile against the z88dk `.map` file. This is the measuring tool for Phase 4.

---

## 5. Performance measurements (Gearsystem profiler, NTSC, 59,736 cycles/frame)

### 5.1 Steady state (`shots/profile_steady_60frames_named.txt`, frames 101–160)

Per frame, averaged over 60 frames:

| Item | Cycles/frame | % of frame | Notes |
|---|---|---|---|
| vblank ISR total (`int_RASTER`) | 7,822 | 13 % | HAL flush + 192-byte SAT `outi` + scroll + PSG |
| └ HAL body (`hal_isr` exclusive) | 6,347 | 10.6 % | of which the SAT upload is ~3,100 |
| └ `PSGFrame` | 1,125 | 1.9 % | |
| `oam_meta_spr` (C), 2 calls × 4 sprites | 5,788 | 9.7 % | **≈ 723 cycles per hardware sprite** |
| `p_t` (C), 2 calls | 4,767 | 8 % | **≈ 2,384 per call**, of which `l_div_u` (`/10`) ≈ 885 |
| `ul_putc` (C), ~5 calls | 2,510 | 4.2 % | **≈ 489 per call** |
| main-loop work total | ≈ 21,100 | ≈ 35 % | everything except halt and ISR |
| idle (halt) | ≈ 30,800 | ≈ 52 % | |

### 5.2 Boot (`shots/profile_boot_fixed_named.txt`, frames 1–61)

| Item | Cycles | Frames |
|---|---|---|
| `clear_vram` (HAL override) | 210,052 | 3.5 |
| `load_tiles` (96 font chars, 1bpp→4bpp, classic lib) | 208,079 | 3.5 |
| `draw_tile` × 192 (full screen render, C) | 314,688 | 5.3 → **1,639 cycles per metatile** |
| 6 × `l_gint*` per metatile | ~61,000 total | sccz80 helper calls for `unsigned int` array reads |

### 5.3 The `clear_vram` finding

`reference/z88dk/clear_vram.asm`:

```
ld hl,$4000      ; "Counter for 16KB"
...
dec h / jp nz    ; inner: 64 iterations (H=$40)
dec l / jp nz    ; L starts at 0 → wraps to $FF → 255 more outer passes of 256
```

The loop writes 64 + 255 × 256 = **65,344 bytes**. The result is correct (VRAM is cleared 4×) but slow. Measured cost: **2,683,002 cycles ≈ 44.9 frames** (`shots/profile_boot_with_library_clear_vram_NOTE.txt`).

The crt calls it before `main`, so every classic-lib SMS program pays ~0.75 s at boot. The probe overrides the symbol: the linker takes the user's `clear_vram` and never pulls the library one. The override uses 16 × `OUT (C),A` per `DJNZ` with the display off, for 210 K cycles. The first visible frame moved from ~62 to ~20.

**Upstream fix:** `ld hl,$4000` → `ld hl,$0040` (L=$40 outer, H=$00 → 256 inner). Worth a PR to z88dk.

### 5.4 What the numbers mean for the port

**Hot paths must be asm in the HAL,** as they are in neslib:

- **`oam_meta_spr`.** An asm loop is ~60–80 cycles per sprite versus 723 in C. With 3 enemies, the player, bullets and a sprite HUD (~25–35 hardware sprites), C would cost about 25 K cycles per frame. That is too much.
- **`p_t`.** Use the subtract-10 loop in asm (≤ ~150 cycles), never `/10` in C.
- **`ul_putc`, `draw_tile`, the update-list writers.** Asm, with byte-sized metatile tables. sccz80's `unsigned int` array element reads go through `l_gint*` helpers, ~40–55 cycles each. Have `mkts` emit metatiles as byte pairs, or as two parallel byte arrays (lo/hi).

**The engine logic itself stays in C.** The probe's whole C main loop (input, 2 HUD numbers, 1 string, 2 metasprites, `map_set`) used ~35 % of a frame *with* the slow C helpers.

The real engine does much more: player physics, collision and 3 enemies. Phase 4 must profile the template game; that is exactly what `smsshot --profile` + `symprof.py` provide. The Z80's 2× clock over the NES does not offset sccz80 being a simpler compiler than cc65's optimiser on every pattern. Expect to move collision (`cm_two_points`-style code) and the enemy update loop to asm if the template exceeds ~70 % of the frame.

**VRAM write timing.** In active display, Mode-4 VRAM writes need ≥ 26 cycles between `OUT`s. The probe's `vdp_put` is a function call (≥ 27 cycles round trip), so it is always safe. Inside the ISR (vblank), `outi` back to back (16 cycles) is fine, and so is `OUT (C),A` × 16 with the display off. The HAL must keep those three regimes separate.

---

## 6. sccz80 compile probe of the real engine

### 6.1 Method

`scripts/sccz80_compile_probe.sh` copies a `dev/` folder, applies the 4 mechanical edits and runs `zcc +sms -D__fastcall__= -S game.c`. A second pass (`-c`) produces objects so `z88dk-z80nm` can list section sizes and unresolved symbols. The edits:

1. Comment out `#pragma bssseg/dataseg (push,…)`.
2. Comment out `#pragma zpsym`.
3. Inject `#define __asm__(...)` at the top of `game.c`.
4. Pass `-D__fastcall__=`.

The 6502 asm is swallowed, so the code isn't functionally correct. The point is to prove the *C* is acceptable to sccz80 and to size it.

### 6.2 Results (`logs/sccz80_probe/SUMMARY.txt`, `OBJECT_SIZES.txt`)

| Project | Errors | Warnings | code B | rodata B | bss B |
|---|---|---|---|---|---|
| src/dev template | 0 | 4 | 6,558 | 1,283 | 791 |
| 01 Sgt Helmet | 0 | 21 | 12,914 | 7,131 | 1,035 |
| 02 Jet Paco | 0 | 20 | 8,855 | 14,386 | 798 |
| 03 Cheril of the Bosque | 0 | 10 | 9,759 | 5,087 | 829 |
| 04 D'Veel'Ng | 0 | 16 | 15,574 | 6,754 | 1,038 |
| 05 Cheril the Goddess | 0 | 15 | 14,187 | 12,451 | 909 |
| 06 Lala Prologue | 0 | 11 | 9,504 | 4,037 | 818 |
| 07 Cheril Perils Classic | 0 | 8 | 11,950 | 9,449 | 1,254 |
| 08 Cheril the Writer | 0 | 5 | 16,647 | 9,453 | 1,357 |
| 09 Cadàveriön | 0 | 8 | 9,356 | 5,055 | 847 |
| 10 Che-Man | 0 | 17 | 11,057 | 8,100 | 940 |
| 11 Bootèe | 0 | 11 | 10,531 | 10,472 | 1,211 |
| 12 Espitene | 0 | 10 | 19,483 | 7,245 | 1,269 |

The rodata sizes include maps and other in-code assets. Those move to banks on SMS.

**Warning classes** (all benign, but worth cleaning):

- 132 × `Converting type: char * to unsigned char *`. String literals passed to `pr_str(unsigned char *)`. Fix the prototype to `const char *`, or cast.
- 14 × `unsigned char * c_pal_bg/fg to const char *`. The neslib `pal_bg(const char*)` prototype. Gone once the HAL prototypes use `const unsigned char *`.
- 6 × "Value is out of range for assignment" in 06 Lala Prologue (`plife = COMM_POOL [5]` etc.). Check what `COMM_POOL` is defined as for the SMS memory map.
- 1 × "expression is always false" (`_en_t >= PLAYER_STEPS_MIN_KILLABLE` in some configs: a constant-range comparison).
- 2 × preprocessor "identifier not followed by whitespace in #define" (generated `cuts0_rle.h`/`ending_rle.h`), and 1 × "trailing garbage in #ifdef" (`ram/zp.h:75` in one example).

**Code size.** Even the largest game (Espitene) compiles to under 20 KB of code. With the HAL (estimated 2–3 KB), the crt and the classic/PSGlib library code (a few KB), and data moved to banks, everything fits in the fixed 32 KB of banks 0–1. The rodata column shows which games need their level data banked.

---

## 7. What the hands-on tests changed in the plan

| Plan said | Now known |
|---|---|
| Phase 0: "build z88dk and prove the toolchain" | **Done** (`scripts/build_z88dk_minimal.sh`, `phase0_probe/`). Still to do: hardware/flash-cart test and a second emulator (Emulicious/MEKA) |
| Verify the sccz80 banking pragma | `#pragma bank N` → `CODE_N`/`RODATA_N` → `BANK_0N` @ 0x8000. Verified |
| `music_pause` → `PSGPause/PSGResume` | Those don't exist in z88dk's PSGlib. Use `PSGSilenceChannels`/`PSGRestoreVolumes` (doc corrected) |
| "Audit plain `char`" | Engine has none. sccz80's plain `char` is signed (measured). Keep the rule for new code |
| `pnginterface` fix: pass runtime version | Better fix: select `png16.bi` on Linux (patch included, outputs verified identical) |
| "Move namgen/chrview/ponedor to pnginterface" | Done for namgen via `fbpng_compat`. chrview/ponedor are also blocked by the missing `gui.bas` |
| HAL hot paths in asm "later" | Measured: C metasprite writer ≈ 723 cycles/sprite, C `p_t` ≈ 2.4 K. Make `oam_meta_spr`, `p_t`, `ul_putc` and `draw_tile` asm **from the start** |
| Metatile data as `unsigned int` words | Avoid: sccz80 `l_gint` helper cost. Emit byte arrays |
| Boot time not considered | Override `clear_vram` (and report the bug upstream) |
| Data in CHR-ROM modes not mentioned | `ENEMS_IN_CHRROM` / `*_CHRROM` maps (08, 12) become banked ROM arrays; `rle*mapchrrom` gets an SMS output mode |
| Engine size "~4,900 lines" | 8,221 lines incl. module folders (doc corrected) |

---

## 8. Reproducing everything

All the steps are scripted (see README.md for the folder map):

```sh
# 1. FreeBASIC tools on Linux
scripts/build_fb_tools_linux.sh <FreeBASIC-1.10.1-linux-x86_64> <MK1_NES>/src/utils ~/agnes-tools
cp -r <MK1_NES>/src /tmp/proj && scripts/agnes_assets_linux.sh /tmp/proj ~/agnes-tools

# 2. Inventories
scripts/inventory.sh <MK1_NES> inventory/

# 3. z88dk (native toolchain only)
scripts/build_z88dk_minimal.sh ~/z88dk
export PATH=~/z88dk/bin:$PATH ZCCCFG=~/z88dk/lib/config

# 4. sccz80 compile probe of the engine
scripts/sccz80_compile_probe.sh <MK1_NES>/src/dev /tmp/probe.log

# 5. Phase-0 ROM + headless run + profile
phase0_probe/build.sh
emu_harness/build_smsshot.sh <Gearsystem checkout> .
./smsshot phase0_probe/probe.sms 200 shots/p 20 64 100 200 --hold right@30-80 --hold pause@150-152
./smsshot phase0_probe/probe.sms 170 /tmp/x --profile 101-160 prof.txt
python3 emu_harness/symprof.py prof.txt phase0_probe/probe.map
```

---

# Part 2 (second round): 128 KB mapper cartridge, librarian, minimal crt0, Z80 hot paths

This round adds four things: the target cartridge (a standard Sega mapper, 1 Mbit / 128 KB), a bank librarian, a crt0 rewritten from scratch, and the hot paths in pure Z80. All of it was built and run, and the results are in `phase1_probe/` and `phase1_probe/tests/`.

## 9. Cartridge layout and the AGNES librarian (`tools_linux/agnes_lib.bas`)

**Layout.**

| Bank | Slot | Contents |
|---|---|---|
| 0 | 0 (`0000–3FFF`) | crt0, HAL, engine (fixed) |
| 1 | 1 (`4000–7FFF`) | engine (fixed) |
| 2–7 | 2 (`8000–BFFF`), one at a time | data: graphics, maps, enemies, text, music, SFX |

zcc/appmake builds only the fixed 32 KB. The librarian owns banks 2–7 completely: the linker never places anything there, so the two can't collide.

**`agnes_lib pack <list> <prefix>`.** The list file holds one resource per line, `name path [bank=N] [group=G] [align=A]`, plus settings: `@rom 128`, `@firstbank 2`, `@fill 255`, `@include other.lst [group=G]`.

- **Packing:** pinned resources first, then groups and single resources, largest first, each into the first bank where it fits (first-fit decreasing). A group always lands in a single bank, e.g. one level's map + enemies + tileset, or all the SFX.
- **Errors:** a resource over 16 KB, or a full ROM, is an error with a clear message. Empty files are allowed as 0-byte resources (some AGNES maps export to 0 bytes).
- **Outputs:**
  - `<prefix>_BANK_NN.bin`: the bank images themselves, 16 KB each (also appmake's naming).
  - `<prefix>.h`: `LIB_<NAME>` id plus compile-time `_BANK`, `_ADDR`, `_SIZE`.
  - `<prefix>_index.asm`: runtime index, 4 bytes per resource, in the fixed banks.
  - `<prefix>_report.txt`: bank usage map.

**`agnes_lib rom <main.sms> <prefix> <out.sms> [kb=128] [hdr=full|32k] [region=4]`** builds the final cartridge image: fixed part + banks, padded, with a correct header. Size code $F for 128 KB, and the checksum covers $0000–$7FEF + $8000–$1FFFF, the range the BIOS uses for $F (confirmed against Sega Retro's header table and the crater emulator's checksum code).

**Retrieval** (`sms_runtime/lib_sms.asm` + `lib_sms.h`):

| Call | What it does | Cost |
|---|---|---|
| `lib_map (id)` | maps the bank, returns the pointer | ~95 cycles to locate |
| `lib_bank (id)`, `lib_addr (id)`, `lib_size (id)` | lookups | |
| `lib_vram (id, vram_adr)` | whole resource → VRAM | |
| `lib_copy (id, dst)` | whole resource → RAM | |
| `LIB_MAP_CONST (NAME)` | maps a compile-time-known resource and yields its pointer | zero lookup cost |

All bank switching goes through the HAL's shadow `hal_slot2`, so the IRQ can play music and SFX from *other* banks and then restore what the main code had mapped.

**Tested on real data.** Espitene's 18 enemy sets, its maps and its main tileset (37 resources) were packed into a 128 KB layout. Every resource was then checked byte for byte inside the bank images: 37/37 identical.

The probe ROM (`phase1_probe/`) loads its font, tiles, sprites and room from banks 2 and 5 and plays music from bank 7 while bank 2 stays mapped for the main code. The HUD's "B 01" shows the main code still sees its own bank after every IRQ.

**Speed note.** The librarian's index lookup is a few dozen cycles, so it is fine at level/screen start. For per-frame access, keep the pointer, or use `LIB_MAP_CONST`.

## 10. sccz80 bug found: `char + char` is not promoted to int (correctness!)

**How it was found.** The randomized A/B test of `cm_three_points` (asm vs the original C) found 202 mismatches out of 3,000. They were all the **C reference being wrong**: sccz80 compiles

```c
cy3 = (pry + 15) >> 4;
```

as a correct 16-bit add followed by a shift of **only the low byte**. With `pry = 251` the result is 0 instead of 16.

**Reduced repro** (`upstream/z88dk_issue_sccz80_char_promotion.md`). The same happens for:

- `/` (`(p + 15) / 2`)
- comparisons with constants (`(p + 15) > 200` compares L only)
- `char + char`
- `char - const` (no sign: `(p - 4) >> 4` gives 15 instead of 255)
- results stored into an `int`
- every optimisation level (it is in the compiler, not the peephole optimiser)

**Root cause.** `plnge2b()` (`src/sccz80/plunge.c`) keeps `KIND_CHAR` as the type of a char ± char/const result.

**Impact on AGNES.** 74 source sites in the template match the pattern. Recompiling with and without the fix changes the code of 5 functions (template) to 10 functions (Cheril the Writer, Espitene): `player_move`, `enems_move`, `player_render`, `hotspots_paint`, `cocos_do`, … (`logs/sccz80_probe/PROMOTION_BUG_IMPACT.txt`). In-game symptom: collision probes near the bottom and right edges read row/column 0, which is exactly where flick-screen transitions happen.

**Fix (`patches/0003-sccz80-char-arith-integer-promotion.patch`).** A 10-line change that retags the zadd/zsub result as `int`. With it:

- the repro is correct
- all 13 projects compile with 0 errors, and are 15–87 bytes **smaller**
- the A/B test shows 0 mismatches

`scripts/build_z88dk_minimal.sh` applies it with `PATCH_SCCZ80=1`. The issue text is ready to file upstream; it should go to z88dk, since the project depends on sccz80 being right.

The asm rewrites follow C semantics regardless.

## 11. Minimal crt0 (`sms_runtime/crt0_agnes.asm`)

**What it is.** Used with `zcc +sms -crt0=crt0_agnes.asm`. Its first 257 bytes hold ~170 bytes of actual code and data:

- **Vectors:**
  - `$0000`: `di / im 1 / ld sp,$DFF0 / jp init`
  - `$0038`: `jp _hal_irq`. The HAL owns the status read and register saving; there is no dispatcher table.
  - `$0066`: Pause NMI latches `_pause_req` (no toggling).
- **init:**
  1. Mapper registers: control 0, banks 0/1/2.
  2. VDP registers via one `OTIR` (display off; name table $3800, SAT $3F00, sprite patterns $2000).
  3. Clear all RAM with one `LDIR`.
  4. Copy the DATA section, guarded against BC = 0. The stock `crt_copy_data_section.inc` would `LDIR` 64 KB when DATA is empty.
  5. Clear VRAM in 3.5 frames (16 × `OUT (C),A` per `DJNZ`).
  6. Silence the PSG.
  7. `call _main`, with interrupts still disabled until the HAL starts them.
- **Layout:** it still includes z88dk's standard section map (`crt_section.inc`), so sccz80 output, PSGlib and the `l_*` runtime link unchanged. C variables start at $C100; $C000–$C0FF is the page-aligned SAT shadow.
- **Removed** compared with the classic `sms_crt0`:
  - the raster/pause dispatcher chains and `_timer`
  - SMSlib hooks and the RST 08/18 helpers
  - stdio/atexit/exit, Game Gear paths
  - banked-call trampolines (the engine stays in the fixed banks; data banks don't need them)
  - console defaults

**Stock library methods** that were rewritten or avoided:

- `clear_vram`: §5.3
- `add_raster_int`/dispatcher: a direct `jp`
- classic `read_joypad`: the HAL pad code with a NES-bits lookup table
- classic `load_tiles`: `lib_vram`
- `set_sprite`/SMSlib sprites: the HAL SAT shadow

What still comes from z88dk: PSGlib (devkitSMS's, already asm), `memcpy`/`memset`, and the sccz80 runtime helpers. The compiler emits those itself; the way to avoid them is to keep hot code out of C.

## 12. The HAL (`sms_runtime/hal_sms.asm`, `neslib_sms.h`)

This is the complete neslib API the engine uses: the 32 functions found by the compile probe, all in pure Z80.

**IRQ, in order:**

1. SAT upload (192 bytes, `OUTI` × 8 unrolled)
2. CRAM upload, if dirty
3. update-list flush
4. scroll registers
5. Pause latch → one-frame `PAD_START`
6. music with its bank mapped, then SFX with its bank mapped
7. restore the main code's slot-2 bank

**Main pieces:**

- **Sprites:** NES-style `sprid` byte offsets are kept, so `oam_index = oam_meta_spr (...)` and `oam_index = 4` work unchanged.
- **Palettes:** fades through generated per-level tables for the 64 SMS colours (`fade_tables.inc`).
- **Pads:** a 64-entry lookup table (`pad_tables.inc`). PAD_A = button 2, PAD_B = button 1; `-Ca-DHAL_SWAP_AB` swaps them.
- **Random numbers:** xorshift16.
- **VRAM:** the block ops are safe against the IRQ (DI around the address set-up).
- **`ppu_system`:** NTSC/PAL detection by timing a frame.
- **Sound:** `music_play`, `music_pause`, `sfx_play` take librarian ids.

**Engine-side changes this implies** (documented in `neslib_sms.h`):

- name table addressing goes through `NT_ADR`
- `set_vram_update (&update_index, update_list)` with 4-byte records
- metasprites in `{dx,dy,tile}` format

**Bug found in testing and fixed.** The first version consumed the Pause latch inside `pad_poll`. The IRQ now converts it into a one-frame `PAD_START`, so AGNES' `pad_read` edge detection (`(old ^ new) & new`) sees it, and multiple reads in the same frame agree.

## 13. CHR-ROM data features → data banks

AGNES' CNROM features are `MAP_FORMAT_RLE53_CHRROM`, `MAP_FORMAT_RLE44_CHRROM` and `ENEMS_IN_CHRROM`; 08 and 12 use them. They all read data with the same pattern: `bankswitch (b); vram_adr (a); dummy VRAM_READ; VRAM_READ...`.

On SMS:

- `bankswitch` maps a data bank in slot 2 (the HAL already does that).
- The reads become pointer reads through three macros (`sms_runtime/chrrom_sms.h`: `CHR_SEEK`, `CHR_SKIP_DUMMY`, `CHR_READ`).
- `patches/0004-engine-chrrom-macros.py` rewrites the 29 read lines in `map_renderer_complex.h`, `enengine.h` and `hotspots.h`. The NES build expands the macros back to the original code.
- 08 and 12 compile cleanly after the rewrite, with no `0x2007` reads left.

**On the tools side:**

- `rle44mapchrrom` / `rle53mapchrrom` gain `platform=sms` (`patches/0002-*`). They write one `.bin` per map plus a librarian list fragment, and the header maps `MAP_xx_CHRROM`/`MAP_xx_BASE` to `LIB_MAP_xx_BANK`/`LIB_MAP_xx_ADDR`. Engine code that reads those defines is unchanged. NES-mode output is byte-identical to the original tool (verified).
- The librarian replaces Espitene's `binpaster` + `fillto` + `copy /b` CHR assembly step.

## 14. Things I'd like in the GitHub repo

1. **`gui.bas`** (Simple GUI), when you add it, for `chrview` and `ponedor`.
2. ~~The music sources~~ (correction: they are in MK1_NES already — `ogt/music.ftm` + `ogt/sounds.ftm` for 07–12, `sfx/music.ftm` for 01–05; only 06 has none, and the 01–06 SFX exist only as FamiTone `.s`). Still needed: a decision on the SMS music path, see `MUSIC.md`.
3. **A real-hardware test result** of `phase1_probe/probe1_128k.sms` on an SMS1 and an SMS2 (or a flash cart), and on Emulicious with its VRAM-timing warnings on.
4. **Which games to port first**, so the per-type enemy modules get converted in that order.
5. ~~Whether to carry `patches/0003`~~ Decided: the sccz80 fix stays in the repo's toolchain (`scripts/build_z88dk_windows.bat` / `build_z88dk_minimal.sh`).

## 15. Project direction (decided after round 2)

- **A separate project.** The SMS engine will grow apart from AGNES for NES, so there is no coexistence requirement. The `#ifdef`-style compatibility in the patches (the `CHR_*` macros with NES fallbacks, `platform=sms` modes alongside NES output) becomes optional: in the new repository the SMS code paths can simply replace the NES ones.
- **Windows first.** The group develops on Windows. Every `.sh` has a `.bat` counterpart, and the analysis scripts are single Python implementations with `.sh`/`.bat` wrappers. The `.bat` files were written to mirror the tested `.sh` scripts but could not be run here (no Windows in this environment). The one-command sccz80 Windows build recipe in `build_z88dk_windows.bat` *was* validated (same gcc invocation on Linux).
- **The sccz80 fix (patch 0003) is part of the project toolchain.**
- **Music:** options in `MUSIC.md`; decision pending.

## 16. neslib_sms is now a standalone library

The HAL was refactored so it can be reused outside this engine (`neslib_sms/`, with its own README).

**What it used to depend on, and what replaced each dependency:**

| Dependency | Replaced by |
|---|---|
| crt0_agnes's Pause latch | The library owns `_pause_req`. It offers `hal_nmi` (a full NMI handler) and `hal_pause_hook` (for the stock crt0's `add_pause_int`). |
| The IRQ vector | `_hal_irq` (full handler) plus `hal_vblank` (subroutine for the stock crt0's `add_raster_int`). |
| VDP registers set by crt0 | `hal_init()` sets them. |
| PSGlib, hard-wired | A five-symbol sound-adapter interface, with the PSGlib adapter and a no-sound adapter as separate `.lib` files. Banjo or our own driver become further adapters. |
| The librarian | Resource access is a module that needs only a `lib_index` table: generated by agnes_lib, or hand-written. |
| The fixed `$C000` page | `HAL_SAT_PAGE`, settable at assembly time. On the stock crt0, `-pragma-define:CRT_ORG_BSS=0xC100` reserves the default page. |

**Tested three ways:**

1. The 128 KB probe re-linked against the libraries, with the custom crt0: same screens and sound as before.
2. The asm-vs-C test linked against the core + no-sound adapter: 3,000 cases × 6 functions, 0 mismatches.
3. `neslib_sms/examples/stock_crt`, built with z88dk's **stock** sms crt0 and the classic library: sprites, text, pad and music all work.

On the stock crt0, the linker picks the library's fast `clear_vram` over the classic one: 210,040 cycles at boot, instead of 2.68 M.

The engine-specific asm (printer, collision helpers) stays outside the library, in `sms_runtime/`, because it works on the engine's own globals.

## 17. Two more bugs, found by the `enems_move` A/B test

Both were found by playing the C build and the asm build of Sgt. Helmet side by side (`test/emu/ab_test.py`, §18). In both cases the asm did what the C source says, and the C build did not.

**sccz80: a comparison used as an array index.** sccz80 compiles

```c
rdb = en_bank_room [gpit >= 3];
```

by computing `gpit >= 3` into the carry flag (`sub 3` / `ccf`) and then indexing the array with `gpit` itself. `==` and `!=` are wrong the same way, at every optimisation level. `!x` is right (it goes through `l_lneg`). `cond ? 1 : 0` is right.

Impact: that one line is the only occurrence in the engine and in Helmet. It is in the scroller's enemy loop: slots 1 and 2 used the other room's context (collision map, screen offset), and slots 3–5 read past the array, so some enemies were never updated. It is fixed in `engine/enengine.h` with `gpit < 3 ? 0 : 1`. To file upstream with the promotion bug (§10).

**HAL: `rand8 ()` returned garbage in H.** `rand8` is declared `unsigned char`, and sccz80 promotes the result by using HL as is. `_rand8` shared its code with `_rand16` and returned the whole seed. So `1 << (rand8 () % 5)` (pursuer speed) was a signed 16-bit division of the seed: negative half of the time, and the shift then gave 0. Those pursuers spawned with speed 0 and never moved. `_rand8` now calls `_rand16` and clears H. The other `unsigned char` HAL functions (`pad_*`, `oam_*`, `ppu_system`) were checked: they clear H.

## 18. Game-frame A/B testing (`test/emu`)

`smsshot` has two new options:

- `--trace A-B file`: writes RAM A..B (hex) every frame.
- `--sync PC`: a "frame" becomes a game frame, counted each time the CPU reaches PC (`_pad_poll`). Holds, pokes, shots and the trace then use game frames, so a faster build that lags less still gets the same input on the same game frame. `--watch PC A-B file` logs RAM each time the CPU reaches another address (that is how the index bug above was found).

`ab_test.py` plays two builds with the same random input on every level, then a "gallery" where enemies are put on the player's row while he fires. It compares all game RAM on every game frame. What is not compared: pointers into ROM, the sound driver and the HAL vblank counters (they run in the interrupt), and `collide_in` scratch.

Comparing at vblank (without `--sync`) does not work for this: on heavy frames the game is in the middle of its logic when vblank comes, and a build that lags on different frames than the other gets its input on different game frames.

## 19. Three engine bugs found while moving Helmet to unpacked maps

**Walking off the map (flick screen, top-down).** `flickscreen.h` had map-edge checks only for platformers. In a top-down game the player could walk off the top or bottom of the map (Helmet level 3 starts in room 23, the last one), and `n_pant` went out of range. With RLE44 the renderer then decoded the bytes after the screen-offset table, and a run could overshoot `map_buff` by up to 15 bytes, overwriting `level`, `first_game` and nearby variables. The player now stops at the edges of the map (all four).

**A black band in the scroller.** `prepare_scr` clears the script text line (`LINE_OF_TEXT`, character row 26) at every screen. In the scroller the name table is a ring of map rows, so that cleared one character row of the map: a black band that moved with the scenery. It isn't done in the scroller any more, and scripts with `LINE_OF_TEXT` stop the build there (`autodefs.h`). Found with `smsshot --vwatch` (VRAM changes, with the PC that made them).

**Scroller fill with interrupts on.** `scroll_nt_fill` set the VDP address without `di` (the HAL's own routines use it). It turned out not to be the cause of the band, but it's needed anyway: the frame interrupt reads the VDP status port, which resets the address latch.

## 20. Enemy fields as one record per slot

The per-enemy fields that `enems_move` works on (`en_t` … `en_state`, `enf_*`) used to be one array per field. They're now one 21-byte record per slot (`en_rec`, `ram/bss.h`), in the same order as the `_en_*` working variables, which are declared in inline asm (`ram/zp.h`) so their order is guaranteed. Loading or storing an enemy is one `ldir` (~566 cycles with the call, from ~855 with C-era asm copies and ~773 with IX copies). C reaches a field with `EN_X (gpit)` and the like. Checked against the previous layout by comparing RAM symbol by symbol, with the old arrays regrouped into records: 48 runs identical.

## 21. Scroller: bullets, enemies and enemy shots across the room boundary

Bullets keep their room (`broom`) and cross into the other room on screen; walls, fences and enemies are tested in the bullet's room (`scroll_room_ctx`). Enemies in the other room see the player's real position when it fits in 8 bits (near the boundary), can be shot, can touch the player and can shoot; enemy shots live in the player's room with a 16-bit y. Checked with scripted scenes in the emulator (level 8, rooms 5 → 4: a bullet crossing the boundary hits and kills an enemy in room 4; a fence in room 4 breaks and stays broken) and with the random A/B runs (55 of 298 enemy shots came from the other room). C and asm `enems_move` still match on every game frame (48 runs); the flick-screen build is unchanged (24 runs identical to the previous build).

`smsshot` in game-frame mode (`--sync`) now writes a screenshot at the vblank after the game frame, when the frame is complete; before, sprites could be missing from it.

## 22. bullets_move in Z80; messages as a modal text box

`bullets_move` is Z80 (`engine/playermods/bullets_move_asm.h`, `BULLETS_MOVE_ASM`), with the C next to each piece as a comment; the C stays in `bullets.h` as the reference. Checked with `ab_test.py`: 48 runs identical on every game frame (1,358 bullets fired in the scroller runs, 16 room crossings, 13 fences broken). It reproduces the flick-screen C exactly, including a bullet near the top of the screen reading the attribute at `cy1 = 255` (`(by - 12) >> 4` is -1 as an int).

Helmet's in-game messages are a modal text box instead of a timed bar (`my/extra_modules.h`): in the scroller a bar anchored to the screen edge could not line up (the ring moves by pixels), and with the game stopped a few pixels off centre do not show.

## 23. Cheril the Writer: the second game, and what it needed

The engine moved to `agnes/` (shared by every game; Helmet's ROMs were byte-identical after the move). Cheril (`games/02_cheril_the_writer`) is a side-view game that uses much more of the engine than Helmet. All five levels play in flick-screen mode. What the port needed:

**Sprite tiles.** The NES flips sprites in hardware and switches its sprite CHR bank per level. The SMS has neither, and at most 256 sprite tiles (with the background moved up to tiles 256..447: `spr_tiles_at (0)`). Cheril's art, both facings, is about 400 tiles.
- **Sprite sets:** smsgfx now makes the common sprites plus one set per level group (`SPRSET`). Labels shared through `spr_hs` get the same tiles in each set.
- **Streamed cells (`STREAM`):** used for Cheril, whose 22 frames would take 132 tiles. A label keeps one slot in VRAM. Its cells live in a data bank, and each metasprite ends `0x81, slot, tiles, offset`. `spr_stream ()` (`agnes/engine/spr_stream.h`) copies the cell to a RAM buffer, and the HAL's new `vram_job` uploads it in vblank at the safe pace (26 cycles a byte; 192 bytes for Cheril). `oam_meta_spr` treats `0x81` as the end too.
- **Not streamed:** the two big ghosts of level 5 share one label, so one slot would thrash between their frames. They are ordinary sprites in level 5's set (82 + 167 = 249 tiles).

**Fixed-bank space.** The first build left 2,147 bytes free. Moving data out brought it to 6,760, with no new code mechanism:
- **Texts:** `tools/cstr2bin` moves the strings of `custom_texts.h` to a data bank; the text box maps it.
- **Level graphics data:** each tileset's metatiles (smsgfx `TMAPSOUT`) and the level backgrounds are copied to RAM at the level start.

The biggest C functions are `enems_move` (3.5 KB), `player_move` (2.7 KB), the game loop (1.9 KB), `enems_load` (1.0 KB) and `draw_scr` (0.9 KB).

**Data-bank space.** The 128 KB ROM filled up once the title and cutscene pictures were added. Two changes made room:
- **One font:** `BGPAL` keeps the font colours in the same palette entries in every tileset, so the font is converted once and `BGSKIP` leaves it out of each tileset. That saved 6 KB.
- **Pictures:** they share one tile set (305 tiles, using the sprite area while they show), and their name tables are RLE'd for `unrle_vram` (about 170 bytes each instead of 1,536).

5.3 KB of the data banks is left.

**NES-isms found in engine paths Helmet doesn't use.**
- **Name table addresses:** the text box and the propellers wrote NES addresses (`0x2000 + x + (y << 5)`); they now use `NT_ADDR (x, y)`.
- **Clearing the screen:** `cls` writes the font's space (tile 0 + `ul_attr`) instead of tile 0.
- **Metatile behaviours:** Cheril's level 1 uses tiles 41..44, past the end of its 32-entry `behs1`. On the NES the values came from the next array; `behs1` now has them.

**Sprites blinked every 6th frame on NTSC (engine bug, also in the NES template).** The game logic skips one frame in six to run at PAL speed. On that frame only the HUD was drawn, and `oam_hide_rest` hid every other sprite. The frame after a skipped one now keeps the previous sprites (`frame_skipped`). In the scroller the camera must stay still on that frame too: otherwise the background moves (up to 3 px) while the sprites keep their old place, and every sprite jitters ten times a second while scrolling.

**Sound.** `tools/ftsfx2vgm` converts FamiTone2's `sounds.s` (the effects as APU register writes per frame) to VGM, one per effect. So any AGNES game's effects convert without a FamiTracker text export. Pulse 1, pulse 2 and triangle share SN tone 2 (the loudest wins), and noise goes to the noise channel. The volume table and noise rates are the same as in `ftxt2vgm`.

**Tests.**
- **`smsshot --pcs file`:** writes PC and SP every frame. It found the one crash of the port: an inline-asm `ret` in a fastcall C function, where sccz80 had saved the parameter on the stack. The function now ends through the compiler.
- **`ab_test.py`:** compares RAM symbol by symbol (a variable added to the test build doesn't shift the rest), and ignores the sprite table shadow and the HUD counters.
- **Helmet:** same game state as before on every game frame (flick screen: levels 1, 3, 6, 8; scroller: 3, 8).

## 24. Code in a switchable bank

The code that runs only when a level starts or a room is entered now lives in ROM bank 2 when a game defines `CODE_BANK`:
- level start (`game_init`) and room entry (`prepare_scr`);
- room drawing (`draw_scr`);
- the enemy, hotspot and interactive loaders;
- the text box and the title and cutscene screens.

The game loop and everything that runs every frame stay in the fixed banks.

- **Calls:** sccz80's `__banked` calls go through `banked_call` (`neslib_sms/src/banked.asm`, new). It maps the bank through `_hal_slot2` so the frame interrupt keeps it mapped, and keeps a small stack of the callers' banks.
- **Placing the code:** `#pragma codeseg BANK_02` switches sections in the middle of `game.c`. `agnes/engine/bank_code.h` and `bank_fixed.h` wrap the functions; `BANKED` (`engine/banked.h`) goes after the parameter list. `crt0_agnes.asm` declares `SECTION BANK_02..07` at `$NN8000`.
- **Data reads from the code bank:** code in slot 2 can't page a data bank in, so it reads through fixed-bank routines that map the code bank back afterwards:
  - `CHR_READ` is now a call (`chr_read`: map `chr_bank`, read, map back; `CHR_BANK (b)` replaces the `bankswitch` before `CHR_SEEK`);
  - a room is one `bank_copy`;
  - `lib_vram` and `lib_copy` map back the bank they found;
  - texts are copied to RAM before printing;
  - pictures use `lib_unrle_vram`.
- **Librarian:** `@codebank 2 4864` reserves the start of bank 2 for the code and packs data after it. `agnes_lib rom` takes the bank from the `.sms` zcc writes, checks that the code fits the reservation, and puts the data after it.

**Cheril:** 4,655 bytes moved. The fixed banks went from 6,760 to 11,291 bytes free. The cost is ROM: the data banks now have 510 bytes free.

**Helmet:** it doesn't define `CODE_BANK`, so all its code stays in the fixed banks. It still plays the same as before: A/B, flick levels 1, 3, 6, 8 and scroller levels 3, 8, identical on every game frame. `ab_test.py` now also matches variables whose names start with `__` (the C `_x` is `__x`), and ignores `_hal_slot2`.

**Sprite transparency (Cheril).** The NES sprite sheet is drawn on black (NES colour 0), not magenta, so the first conversion showed black boxes around the sprites. Black is now the transparent colour. The 4 magenta corner marks of the occlusion cell are removed in `gfx/ss.png`, a copy of the NES sheet.

**Scroller: enemies of the other room showed up in the wrong place (`scr_y`).** `scr_y` decides whether a sprite is on screen from the 16-bit screen Y. When the high byte was not 0 (far above or below the screen), it stored that high byte as `scr_vis` (`xor a / or h / jr nz`), so "off screen" read as visible. The low byte was then drawn: an enemy 140 px above the screen appeared 116 px down, often inside a wall, and it vanished when the window slid. It showed when the camera stood near a room boundary with an enemy high in the room above (or low in the room below). Fixed: `scr_vis` is 0 whenever the high byte is not.

**Code bank: a file-level `#asm` block landed in the code bank (`en_rec_hl`).** `#pragma codeseg` only moves C functions: sccz80 writes the `SECTION` line when the next function starts. In `enengine.h` the `en_rec_hl` helper sits in an `#asm` block right after `bank_fixed.h` and before the next C function, so it stayed in `BANK_02`. `enems_load_vars` (fixed bank) called it with a data bank in slot 2 and ran whatever was there; in Cheril's room 2 that ended in a call to `sfx_play` every frame and a dead platform. Fix: `bank_fixed.h` and `bank_code.h` also write the `SECTION` line in an `#asm` block. Check with the map: no non-C label should be in `BANK_02`.

## 25. Scroll sections (Cheril) and horizontal scrolling

The vertical scroller is now `MAP_SCROLL`, with sections (`docs/SCROLLER.md`): each map is cut into rows and columns of rooms in `sections.txt`, and the scroller runs along either axis. Cheril builds with `build.bat scroll`.

- **A fastcall C function with an asm body must not leave with `jp`.** sccz80 keeps the parameter on the stack for the body and pops it after; `scroll_scr_room` ended in `jp _scroll_scr_d` and returned with the stack off by two. Use `call` and fall through to the end.
- **`scroll_unrle` left a data bank in slot 2.** In Cheril the room drawing runs in the code bank (bank 2); the unpacker mapped the map's data bank and didn't map the code bank back, so level 3 reset on the first room decode. It now saves `_hal_slot2` and restores it.
- **Name clash.** The scroller's shot offsets were `coco_dx` / `coco_dy`, which are already the cocos' precalculated speed arrays. They are `cs_dx` / `cs_dy` now.
- **Code bank full.** The text box's scroll code went to the fixed bank (`scroll_textbox_frame`, `scroll_textbox_text`), called from the banked text box.
- **Cost.** Two rooms of enemies run every frame. In Cheril's C `enems_move` the slot loop computed `EN_T (gpit)` and `rdb * 3` with sccz80's 16-bit multiply (`l_small_muls_16_16x16`, ~450 cycles each, 8 a frame); `en_t_gpit ()` reads through `en_rec_hl`. `scroll_en_ctx` is Z80 (A/B identical to the C). The `hal_spr_dx` path of `oam_meta_spr` did a 16-bit add with pushes per piece; it now works out the range of dx that lands in 0..255 once and tests each piece with a subtract and a compare (sprite lists identical to the old code on every frame). Levels 2 and 4 still lag now and then on PAL and often on NTSC: `docs/SCROLLER.md`.
- **A/B against the old scroller (Helmet).** 22 of 24 runs identical. The two differences are intended: a shooter in the room past the camera no longer shoots from the player's room frame (the old code put the shot at its room-local place, where it died the next frame), and at the bottom of the last room the player's speed is cleared by the section-end clamp.

## 26. Cheril's enemies in Z80; scroll fixes from the first play test

- **`ENEMS_MOVE_ASM` for platformers.** `enems_move_asm.h` now also does the not-top-down parts (moving platforms, stepping on enemies), resonators, linear enemies without wall checks, steady shooters, saws and compiled enemies (choosing the next command stays in C: `enems_compiled_choose ()`, `enem_compiled_choose.h`, shared with the C version). Cheril uses it. A/B against the C: every game frame identical, flick and scroll, all 5 levels. `ab_test.py` ignores the banked-call stack (`bc_stack`: return addresses).
- **`oam_spr` wrote every sprite to slot 0.** The `hal_spr_dx` code left A = 0 where the slot number was computed from it. Sprites drawn with `oam_spr` (the resonator countdown, the HUD digits) overwrote the first sprite. Found in both builds.
- **Sprites wiggled against the background when scrolling.** The camera moved at the top of the loop, after every sprite of the frame had been drawn with the old one. `scroll_camera ()` now runs before anything is drawn.
- **The HUD's carried-object box scrolled.** The HUD is drawn last; `hal_spr_dx` was the last room's. It is set to 0 there.
- **Text boxes: garbage, and traces left.** `scroll_screen_tile` (the frame) used `gp_gen`, which `textbox_dialogue_do` holds the text pointer in, so the text was copied from the tile maps. It keeps `gp_gen` now.
- **`map_set` in a horizontal section** wrote a metatile in column 31 with `update_list_tile`, so its right half went to the start of the next row. It uses `update_list_tile_h` (wraps round).
- **Stepping on an enemy in the other room, far away.** For an enemy in the other room with the player out of reach (`en_far` 1) the player's coordinate there is clamped to 0 / 255, so an enemy at the room's edge (x 240) still passed the `pregotten` test, and the player bounced off it from up to a screen away. `pregotten` is 0 then (C and Z80; A/B still identical).
- **A ghost of the room's objects for one frame (horizontal sections).** `player_move` moves the player into the next room at once (`scroll_player_hwrap`), but the room was entered (`scroll_enter_room`: hotspot, interactives, enemy shots) only at the top of the next loop. Everything of "his room" drawn after `player_move` that frame used the old room's objects with the new room's offset: an NPC showed up a room-width away for one frame. The room is entered right after `player_move` now.

## 27. Shaving cycles: enemy shots, enemy records, interactives

Measured on Cheril level 4 (PAL, random walk), per game frame:
- `cocos_do` in Z80 (`COCOS_DO_ASM`, `engine/cocos_do_asm.h`; the player-hit hook stays in C, `cocos_hit_player ()`): 5,100 -> 1,200 cycles. In the flick build `map_attr` is an array, not a pointer: the asm uses its address there.
- Enemy records: copied in and out with 13 unrolled LDIs, plus 8 more only for the types with fixed point (fanties, pezons, catacrocks, boioiongs; every type if enemies recoil): 4,000 -> 2,100. The other types no longer get the last fixed-point enemy's values written into their unused bytes; A/B checked with those bytes masked.
- The other room's interactives: looked up in the level list once, when that room changes (`io_*`), not every frame: 1,800 -> 960.
- `scroll_en_player_ctx` in Z80: 750 -> 460.
Frames that ran long in level 4: PAL 14 -> 2, NTSC 409 -> 84. A/B against the previous build: identical game RAM and sprite lists, Cheril and Helmet, flick and scroll. `ab_test.py` also ignores `bk_ret` (a return address) and the HAL's sprite-rotation segments (`hal_seg_*`, vblank timing).

## 28. Fanties without fixed point (FANTY_PRECALC)

GoddessR (NES) moves its fanties with a table of increments per speed (`enem_fanty_precalc.h` there): positions are bytes, speeds an index, and the steps come from `fanty_incs []`, close to but not the same as the fixed-point motion. Here the same idea is done without the approximation: speeds stay in 1/64 px per frame, now signed chars (`_en_mx`, `_en_my`), and the 6 bits below the pixel live in a byte per axis (`_en_x2`, `_en_y2`, unused by fanties). Each frame: `t = rest + v; rest = t & 63; pos += t >> 6`, all 8-bit. With the sub-pixel rest also used when the player and the fanty are on the same pixel, the motion is exactly that of the 10.6 version (checked in a simulation against the old code; in the game, identical up to the A/B test's position pokes, which the fixed-point version undoes).
- No fanty uses fixed point now, so `ENEMS_NEED_FP` is off when only fanties would need it: records are 13 bytes, not 21.
- Wall checks run only when the fanty moved a pixel (most frames at low speed it does not); the "killed by tile" check too.
- C (`enem_fanty_precalc.h`) and Z80 (`enems_move_asm.h`) versions, A/B identical in Cheril and Helmet, flick and scroll.
- Found on the way: the Z80 fanty block tested `IF EM_FANTY_COLLIDES`, a symbol that did not exist (z80asm took it as 0), so the new wall checks were left out until it was defined.
Cheril, level 4, the fanty code: ~1,700 -> ~1,100 cycles a frame, records 1,900 -> 1,750. Long frames, NTSC: level 4 84 -> 38, level 2 92 -> 64.

## 29. Collision lookup and scroller hot paths

Scroll builds are the main versions from now on; flick builds are not checked unless asked.
Cheril level 4 (PAL, random walk): idle time per frame 20,345 -> 22,414 cycles (~2,070 saved, 3% of a frame). Long frames, NTSC: level 4 38 -> 14, level 2 64 -> 33.
- `cm_two_points` (scroll): one test of the axis, then both points inline (vertical: `map_attr - 16 + cy * 16 + cx`; horizontal: the flick rows, `p_seam` past column 15, out of line). `attr_at` (used by `cm_three_points`) no longer touches the stack. ~1,750 -> ~1,330.
- `scroll_en_ctx`: the offsets of a room (`map_attr`, `en_dx`/`en_dy`, `scr_*`, `cs_*`) are the same for its three slots; they are worked out for the first and copied for the others (`sxc_room`, reset in `enems_move`). `px = prx << 6` unrolled.
- `scr_y`: no stack, one add fewer (~25 cycles a call, 15-20 calls a frame).
- `spr_stream`: the cell already in its slot (almost always) is found by its pointer before scanning the metasprite for the stream marker.
- `scroll_col_build` unrolled (12 metatile rows, no calls); the HAL's vblank column copy unrolled for 24 rows. OUTI changes the carry flag (undocumented): the row address carry is tested before it.
- Found on the way: resetting `sxc_room` after `xor a` in `enems_move` changed A, which the next lines store as 0 (`en_far`, `gpit`): the game never left its first frame. `ab_test.py` also ignores more pointers into ROM / RAM that move when code or variables are added (`_c_behs`, `_c_map`, `_c_pal_*`, `_spr_enems`, `ss_dst`, `ss_entry_p`).
A/B: identical game RAM and sprite sets, Cheril and Helmet (scroll); name table checks clean but for the incoming column at the screen edge (snapshot timing).

## 30. Espitene: the third game, 256 KB

`games/03_espitene`: 18 levels (6 worlds × 2 acts + a boss), 256 KB ROM, scroll build only (`dev/build.sh` / `.bat`, sections from `sections.txt`).
- Graphics: `gfx/nes/nes2sms.py` (one-off) draws each NES tileset from the CHR, the metatile maps and the level's palette, so the SMS pictures look as the game did (ts5 was drawn in an import palette). The NES palette variants (`palts2a`, `3a`, `4a`, `5a`, `5c`, `palss0a`, `1`, `2`) become colour remaps (`PALVARIANT`); where one colour went to two different ones in a variant it is split into two SMS colours first. The colours that cycle (worlds 2 and 4, the final boss) get entries of their own, found by colour at the level start.
- Sprites: one set per world group and the bosses (`SPRSET`), labels per set; Espinete is streamed. Common 79 tiles, sets 40..87.
- Pictures: each has its own tiles, palette and font (the NES font drawn in the palette it was shown in); text screens use the NES game font at tile 256 so the sprite tiles stay.
- Rings: `tg_all` (24 bytes a room in RAM) already keeps what was collected in every room; no copy of the map in RAM is needed (it would not fit: 5,760 bytes).
- Fixed ROM: the C enemies did not fit; the game's own routines went to the code bank (`my/espi_routines.h`, ring, bridges, Somari). With the asm enemies and player there are ~2.6 KB free.
- The asm `enems_move` gained timed fanties (8-bit `FANTY_PRECALC` motion with the timer), pezons, monococos, catacrocks, boioiongs, simple warpers, enemy invincibility, spins. Pezons need fixed point: `ENEMS_NEED_FP` did not list them.
- sccz80 miscompiles a signed int comparison with a negative constant used as a value: `PEZONS_BASE_SPRID + (_enf_vy >= -64)` gave +16. Written as an `if`.
- `PLAYER_MOVE_ASM`: gravity, vertical and horizontal moves and collisions in Z80 (`playermods/player_*_asm.h`), for side view with the MK2 jump.
- Room decorations (`my/map_renderer_customization.h`) in Z80: the scroller decodes rooms during play. Same random numbers (`hal_seed` is public now).
- HAL: `hal_split (line, x)` (line interrupt, the NES sprite-0 split: the water strip of Broken Fridge), `hal_backdrop (c)` (border colour; Espitene puts each level's NES backdrop colour in sprite entry 0).
- `rawmapchrrom` created an empty file for a map it could not open (the list said `level00.map`, the file is `level00.MAP`: Linux is case sensitive). It stops now, and `build.sh` finds each file's real case.
- `ab_test.py`: compares the game's whole BSS (it stopped at $CE0A), ignores `en_behptr` (pointers into ROM).
A/B identical: C vs Z80 enemies, player and room decorations, on every level, flick and with test sections (every row a section).
- Monococos: the NES engine made them touchable only when `_en_mx` was 2 (a leftover from when the state was kept there), so in practice almost never. Now it tests `_en_state`: they hurt (and can be killed) while they are out (state 2), C and Z80.

## 31. Lost jumps on NTSC

On NTSC the engine skips one game frame in six (so the game runs at PAL speed). `a_button` / `b_button` are the presses of the frame the pad was read in; on the skipped frame nothing uses them, and the next frame overwrites them: a jump pressed on that frame did nothing (one tap in six, at random for the player). The NES engine does the same. Now the presses of a skipped frame are kept for the next one (`mainloop.h`). Tested: 44 taps standing still, 37 jumps before, 44 after. PAL is not affected.

## 32. Compiled enemies: the SPEED command

`_en_x1 = 0x3f - rda` (the NES code) takes the whole command byte: for `0xbf` it gives `0x80`, not 0. The speed is a shift count (`endx [n] << _en_x1`, `(rdt << 4) >> _en_x1`): cc65 cuts the count down, sccz80 shifts 128 times, so speed and time were 0 and the bosses never moved (they changed frames, as their scripts went on). Now `0x3f - rdb` (`rda & 0x3f`), as the comment meant.

## 33. Vertical sections: platforms on row 1 of the next room, the map-top ceiling

- A player falls from room A into room B (below it) when py reaches 208: until then he is in A with his feet up to 16 px into B. `cm_two_points` read V-section rows only up to cy 13 (B's row 0), so for a frame or two B's row 1 read as empty, and when he changed room he was already past the top of a platform there (they are only solid from above): he fell through (Espitene, Bosque de Badajoz act 1: the pillar left of room 18; the level could not be finished). Now cy 0..15 (the window has the next room and 4 rows under it).
- A vertical section (or a flick room, a section of one room) whose first room is on the top row of the map has walls above it. A player who jumped above the top of the screen in a horizontal section (open: it reads row 0 again) and flicked into such a room was inside that ceiling and was pushed out sideways (Espitene, Benny Hill boss: he came out at x 248). Now the row above such a room is a copy of its row 0, as horizontal sections read it (`scroll_top_margin`).

## 34. A BANKED definition with a plain prototype

Espitene's `do_extern_action` (the bosses' EXTERN: world 2's boss drops its bouncing bombs with it) was defined `BANKED` to save fixed ROM, but `engine/prototypes.h` declares it as a plain function, and the engine code that calls it is compiled before the definition: a plain `call` into slot 2 without mapping the code bank. sccz80 does not complain. It is in the fixed ROM again. A function the engine declares (`prototypes.h`) must not be made `BANKED` in a game's `my/` code; functions only the game's own code calls are fine if they are defined before they are called.

## 35. Sprites on screens outside the main loop need oam_hide_rest

The SMS HAL sends the sprite table only up to the count given by the last
`oam_hide_rest` (`oam_clear` sets it to 0). The main loop calls it every
frame, but custom screens that draw sprites (Espitene: the zone select
cursor and the emeralds on the zone banner) must call it themselves, or
their sprites are written to the shadow table and never shown. On the NES
nothing like this is needed.

## 36. Room decorations burnt into the maps; palette effects by entry

Espitene's NES code decorated every room as it drew it (random clouds and
sparkles seeded per room, joined pieces, the Ola K Ase background). With
`MAP_FORMAT_RAW_CHRROM` a map cell can hold any metatile, so the decorations
went into the maps: a test build ran every room of every level through the
real `draw_scr` and smsshot dumped `map_buff` after it (`--watch` at an empty
function called after each room, `--sync` at the same address so the run
ends). The dumps became the `.MAP` files, and `map/fmp_update.py` wrote them
and the SMS tilesets into the Mappy `.fmp` files. Only state that changes
while playing (the toggle switch) is left in `my/map_renderer_customization.h`.
Screenshots of all 18 levels match the old build; the only differences are
random (rooms no longer reseed the generator).

Palette effects that found their entries by colour now use fixed entries:
smsgfx `BGEFFECT` puts the colours it lists right after `BGPAL`'s, maps the
pictures' pixels of those colours to them (not the charsets': a tileset can
cycle white without the font's white cycling) and keeps their tiles off the
sprite palette.

smsgfx also stops now if background tiles would go past 447 (the name table).
