; ============================================================================
; hal.asm - Phase-0 prototype of the AGNES "neslib_sms" HAL core (z80asm syntax)
; Assembled by z88dk-z80asm through zcc. No SDCC/sdas involved.
;
; Exercises the mechanisms the real HAL needs:
;   * VRAM update queue (NES "update_list" equivalent) flushed during vblank
;   * SAT shadow buffer (64 Y + 128 X/tile) uploaded during vblank, 0xD0 end mark
;   * CRAM upload on demand (palette / fades)
;   * frame counter for ppu_waitnmi()
;   * hooked into the z88dk crt's vblank chain with add_raster_int()
; Calling convention: C globals are _name; entry points are void(void) or
; __z88dk_fastcall (argument in HL), matching sccz80.
; ============================================================================

        SECTION code_user

        PUBLIC  _hal_isr
        PUBLIC  _vdp_set_addr          ; void vdp_set_addr(unsigned int a) __z88dk_fastcall
        PUBLIC  _vdp_put               ; void vdp_put(unsigned char v) __z88dk_fastcall
        PUBLIC  _vdp_reg               ; void vdp_reg(unsigned int regval) __z88dk_fastcall  (H=reg|0x80, L=value)

        EXTERN  _ul_buf, _ul_count, _sat_y, _sat_xt, _pal_buf, _pal_dirty, _frame_ct
        EXTERN  _scroll_x, _scroll_y
        EXTERN  _PSGFrame

VDP_DATA  equ $BE
VDP_CTRL  equ $BF

_vdp_set_addr:                       ; HL = VRAM address (write)
        ld      a, l
        out     (VDP_CTRL), a
        ld      a, h
        or      $40
        out     (VDP_CTRL), a
        ret

_vdp_put:                            ; L = byte. Safe for active display (>= 26 cycles apart via call overhead)
        ld      a, l
        out     (VDP_DATA), a
        ret

_vdp_reg:                            ; L = value, H = register number
        ld      a, l
        out     (VDP_CTRL), a
        ld      a, h
        or      $80
        out     (VDP_CTRL), a
        ret

; ---------------------------------------------------------------------------
; Called from the crt vblank chain (af, hl, bc, de already saved by the crt).
; Order matters: VRAM/SAT/CRAM first (vblank time), sound last.
; ---------------------------------------------------------------------------
_hal_isr:
        push    ix
        push    iy

        ; 1. VRAM update queue: records of 4 bytes {addrL, addrH, tileL, tileH}
        ld      a, (_ul_count)
        or      a
        jr      z, ul_done
        ld      b, a
        ld      hl, _ul_buf
ul_loop:
        ld      a, (hl)
        inc     hl
        out     (VDP_CTRL), a
        ld      a, (hl)
        inc     hl
        or      $40
        out     (VDP_CTRL), a
        ld      a, (hl)
        inc     hl
        out     (VDP_DATA), a
        ld      a, (hl)
        inc     hl
        out     (VDP_DATA), a
        djnz    ul_loop
        xor     a
        ld      (_ul_count), a
ul_done:

        ; 2. SAT: Y table (64 bytes) at $3F00, X/tile table (128 bytes) at $3F80
        ld      a, $00
        out     (VDP_CTRL), a
        ld      a, $3F | $40
        out     (VDP_CTRL), a
        ld      hl, _sat_y
        ld      c, VDP_DATA
        ld      b, 64
sat_y:  outi                            ; 16 cycles per OUTI: fine in vblank
        jr      nz, sat_y
        ld      a, $80
        out     (VDP_CTRL), a
        ld      a, $3F | $40
        out     (VDP_CTRL), a
        ld      hl, _sat_xt
        ld      b, 128
sat_xt: outi
        jr      nz, sat_xt

        ; 3. CRAM (32 bytes) when dirty
        ld      a, (_pal_dirty)
        or      a
        jr      z, pal_done
        xor     a
        ld      (_pal_dirty), a
        out     (VDP_CTRL), a
        ld      a, $C0
        out     (VDP_CTRL), a
        ld      hl, _pal_buf
        ld      b, 32
pal_lp: outi
        jr      nz, pal_lp
pal_done:

        ; 4. scroll registers (reg 8 = X, reg 9 = Y)
        ld      a, (_scroll_x)
        out     (VDP_CTRL), a
        ld      a, $88
        out     (VDP_CTRL), a
        ld      a, (_scroll_y)
        out     (VDP_CTRL), a
        ld      a, $89
        out     (VDP_CTRL), a

        ; 5. frame counter (ppu_waitnmi waits on this)
        ld      hl, _frame_ct
        inc     (hl)

        ; 6. music
        call    _PSGFrame

        pop     iy
        pop     ix
        ret

; ---------------------------------------------------------------------------
; clear_vram override.
; The z88dk classic library version (libsrc/target/sms/classic/clear_vram.asm)
; loads HL=$4000 and counts H down then L down; since L starts at 0, it wraps
; and writes 65,344 bytes (4 x 16 KB) instead of 16,384, costing ~2.68M cycles
; (~45 NTSC frames) at boot (measured with the Gearsystem profiler).
; Defining the symbol here makes the linker use this one instead of the
; library's for the crt's "call clear_vram". The display is off at that point,
; so no inter-write delay is needed... but we keep it VRAM-safe anyway.
; ---------------------------------------------------------------------------
        PUBLIC  clear_vram
        PUBLIC  _clear_vram
clear_vram:
_clear_vram:
        ; Only called by the crt with the display OFF (reg 1 = $80), so the VDP
        ; accepts back-to-back writes: 16 x OUT (C),A per DJNZ = ~12.8 cycles/byte.
        ; Do NOT call this with the display on (writes would be dropped).
        di
        xor     a
        out     (VDP_CTRL), a
        ld      a, $40
        out     (VDP_CTRL), a
        ld      c, VDP_DATA
        xor     a
        ld      d, 4                    ; 4 x 256 x 16 = 16384
cv_outer:
        ld      b, 0                    ; 256 iterations
cv_lp:  out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        out     (c), a
        djnz    cv_lp
        dec     d
        jr      nz, cv_outer
        ret                             ; the crt does "im 1 / ei" itself afterwards
