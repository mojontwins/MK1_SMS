# neslib_sms

A neslib-style hardware library for the **Sega Master System**, in pure Z80, for **z88dk**: sccz80 C plus the z88dk-z80asm assembler/linker, with no SDCC involved.

It is standalone. It doesn't depend on AGNES, on a particular crt0, or on a particular sound driver.

## What's in it

| Library | Modules | What |
|---|---|---|
| `lib/neslib_sms.lib` | `hal_core.asm`, `res_lib.asm`, `fast_clear_vram.asm` | Core: interrupt work, display, sprites, palettes/fades, pads, scroll, ROM banks, random, VRAM, RLE, memfill/delay; resource access by id; a fixed `clear_vram` for the stock crt0 |
| `lib/neslib_sms_psglib.lib` | `snd_psglib.asm`, `snd_psglib_ids.asm` | Sound adapter: PSGlib (sverx, shipped with z88dk), with PAL/NTSC rate compensation |
| `lib/neslib_sms_nosound.lib` | `snd_null.asm` | Sound adapter: none. Also the template for other drivers |

Link **one** sound adapter **before** the core: `-lneslib_sms_psglib -lneslib_sms`.

Build with `build_lib.sh` / `build_lib.bat`. Assembly-time options are passed through:

- `-DHAL_SWAP_AB`: PAD_A = button 1 instead of button 2.
- `-DHAL_SAT_PAGE=0xNN`: RAM page used for the sprite-table shadow.

The C API is in `include/neslib_sms.h`.

## Requirements (the whole list)

1. **One RAM page** (256 bytes, page-aligned) for the sprite-table shadow. The default is `$C000–$C0FF`.
2. **The VDP layout** set by `hal_init()`: name table `$3800`, SAT `$3F00`, sprite tiles at `$2000` (tiles 256–511), 192 lines.
3. **Interrupts routed to the library**: the frame IRQ and the Pause NMI.
4. **A `lib_index` / `lib_sizes` table**, only if you use the resource calls or the PSGlib adapter (song/SFX ids). `agnes_lib pack` generates it; it can also be written by hand (below).

## Using it with z88dk's stock sms crt0

```
zcc +sms -pragma-define:CRT_ORG_BSS=0xC100 -I<neslib_sms>/include game.c res.asm \
    -L<neslib_sms>/lib -lneslib_sms_psglib -lneslib_sms -o game -create-app
```

```c
hal_init ();
add_raster_int (hal_vblank);      // frame work as a hook of the stock dispatcher
add_pause_int (hal_pause_hook);   // Pause button -> PAD_START
ppu_off (); ... ppu_on_all ();
```

The stock crt0's `clear_vram` resolves to this library's fast version: 3.5 frames instead of ~45 (see `upstream/`). There is a tested example in `examples/stock_crt/`.

## Using it with a minimal crt0 (recommended for games)

`crt0_agnes.asm` (in `sms_runtime/`):

- points `$0038` at `_hal_irq` and `$0066` at `hal_nmi`
- reserves `$C000–$C0FF` by starting C variables at `$C100`
- sets the same VDP registers itself

It is built with `zcc +sms -crt0=crt0_agnes.asm`.

## Writing a resource table by hand

```
        SECTION rodata_user
        PUBLIC  lib_index, lib_sizes
lib_index:              ; 4 bytes per id: bank, address (LE), 0
        defb 2
        defw _music
        defb 0
lib_sizes:
        defw 5975
```

## Code in switchable banks

sccz80 compiles a call to a function declared `__banked` as `call banked_call` followed by the function's 24-bit address. `src/banked.asm` provides `banked_call` for the SMS:
- **Calling:** it maps the function's bank in slot 2 through `_hal_slot2`, so the frame interrupt keeps it mapped, and calls it with the parameters where a normal call has them.
- **Returning:** it maps the caller's bank back and keeps the return value. Banked functions can call each other, up to 8 deep.
- **Fastcall:** a banked function can't be `__z88dk_fastcall`.

Put the code in the bank with `#pragma codeseg BANK_02` ... `#pragma codeseg code_compiler`. The crt0 must declare the sections (`SECTION BANK_02` / `org $028000`, as `sms_runtime/crt0_agnes.asm` does).

Code running in slot 2 can't read other banks directly. These routines map the bank they need and then map back the one that was in slot 2, so they are safe to call from it:
- `lib_vram`, `lib_copy`, `lib_unrle_vram (id, vram)`;
- `bank_copy (bank, src, dst, len)`, which copies from any bank to RAM;
- the sound driver.

`bankswitch` and `lib_map` leave their bank mapped, on purpose.

## Sprites: automatic rotation

Like the NES, the SMS shows at most 8 sprites on a line; the 9th and later (in sprite-table order) are not drawn. The library rotates the order automatically. Every frame the IRQ sends the sprites in use starting at a different entry, advancing by a prime step (`HAL_ROT_STEP`, 29 by default) modulo the sprite count, and wrapping round. A crowded line then flickers between different sets of sprites instead of always losing the same ones.

- It needs `oam_hide_rest (sprid)` (or `oam_clear ()`) every frame. AGNES already does this. It tells the library how many sprites are in use, and only those are sent, so the upload is also shorter than sending all 64.
- `oam_rotate (0)` turns rotation off; `oam_rotate (1)` turns it back on. It is on after reset.
- `oam_fix (sprid)` keeps the sprites before `sprid` (byte offset, as `oam_spr` returns) out of the rotation: they are sent first, in order, every frame, so they always have priority and never flicker. AGNES calls it right after drawing the player. `oam_clear ()` resets it to 0.
- Side effect: overlapping sprites swap which one is in front from frame to frame.

## Scrolling helpers, border, split

- `hal_spr_dx`: added to the X of every sprite `oam_spr` / `oam_meta_spr` draw (a scroller sets it per object); pieces that end up outside 0..255 are left out.
- `hal_left_mask (on)`: the leftmost 8 pixels in the border colour (VDP register 0 bit 5), to hide the column a horizontal scroller draws.
- `hal_backdrop (c)`: the border colour is sprite palette entry `c` (VDP register 7). Entry 0 is transparent for sprites, so its colour is free for the border.
- `hal_split (line, x)`: from screen line `line` down, the picture scrolls horizontally to `x` (NES direction, as `scroll`), with a line interrupt: the SMS form of the NES sprite-0 split. `line` 0 turns it off; `ppu_off` turns it off too. While a split is set, the main code must not write the VDP with interrupts on (the interrupt writes the H scroll register).

## Music and SFX data (PSGlib adapter)

Each song or SFX is a PSGlib stream with a **1-byte rate header** (50 or 60) in front, as written by `tools/vgm2psg` (see `docs/MUSIC_TOOLS.md`). The adapter plays each stream at its authored rate on both NTSC and PAL consoles. It measures the display rate the first time music or SFX starts; call `snd_init()` at boot to do it up front.

Stock PSGlib data without the header will not play correctly: convert it again with `vgm2psg`. Extra calls for data addressed by bank + pointer instead of id are in `include/snd_psglib.h`.

## Writing another sound adapter (Banjo, own driver, ...)

Implement these five symbols (see `src/snd_null.asm`):

- `hal_snd_frame`: called every vblank; BC/DE/HL are saved by the core. Map your own banks; the core restores slot 2 afterwards.
- `_music_play` (fastcall `L` = id), `_music_stop`, `_music_pause` (fastcall `L` = 1/0).
- `_sfx_play` (callee: id, channel).
