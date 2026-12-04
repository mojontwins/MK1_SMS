; ============================================================================
; hal_core.asm - neslib_sms: neslib-compatible hardware layer for the Sega
; Master System. Pure Z80, z88dk-z80asm syntax, callable from sccz80 C
; (include/neslib_sms.h) or asm. Standalone: no engine, crt0 or sound-driver
; dependencies (sound comes from an adapter library, see README.md).
;
; Calling conventions (sccz80):
;   __z88dk_fastcall : single argument in HL (8-bit in L)
;   __z88dk_callee   : arguments pushed left to right, callee pops them
;   return value     : HL (8-bit in L)
; Registers: every routine may destroy AF BC DE HL. IX, IY and AF' are only
; touched where noted (oam_meta_spr uses AF').
;
; RAM:
;   HAL_SAT_PAGE (default $C0) * 256: 256-byte shadow of the VDP sprite table,
;                same layout as VRAM
;                $3F00: Y[64] at +$00, unused, X/tile pairs[64] at +$80.
;                Page-aligned, so entry n is (hal_sat_hi, n) and its X/tile
;                pair is (hal_sat_hi, $80 + 2n): one 8-bit register indexes both.
;
; Sprite numbering: neslib's "sprid" is a byte offset into the NES OAM
; (4 bytes per sprite, 0..252). The HAL keeps that meaning so engine code that
; does  oam_index = oam_meta_spr (x, y, oam_index, spr)  or  oam_index = 4
; works unchanged: SMS sprite n = sprid >> 2.
; ============================================================================

        SECTION code_user

        INCLUDE "fade_tables.inc"
        INCLUDE "pad_tables.inc"

        SECTION code_user

        defc    VDP_DATA  = $be
        defc    VDP_CTRL  = $bf
        defc    VDP_VCNT  = $7e
        defc    PORT_PAD1 = $dc
        defc    PORT_PAD2 = $dd
        defc    MAPPER2   = $ffff

        ; The SAT shadow must be a whole RAM page that nothing else uses.
        ; Default $C000-$C0FF: with crt0_agnes it is reserved already; with
        ; z88dk's stock crt0 add  -pragma-define:CRT_ORG_BSS=0xC100  to zcc.
        IFNDEF  HAL_SAT_PAGE
        defc    HAL_SAT_PAGE = $c0
        ENDIF
        defc    hal_sat    = HAL_SAT_PAGE * 256
        defc    HAL_HIDDEN_Y = $c0              ; Y of an unused sprite (off screen)
        IFNDEF  HAL_ROT_STEP
        defc    HAL_ROT_STEP = 29               ; sprite rotation step (a prime)
        ENDIF
        defc    hal_sat_hi = HAL_SAT_PAGE
        PUBLIC  hal_sat_hi              ; for game code writing the SAT shadow directly (e.g. a HUD in asm)

        EXTERN  hal_snd_frame           ; sound adapter (neslib_sms_psglib / _nosound)

        PUBLIC  _hal_init, hal_vblank, _hal_vblank, hal_nmi, hal_pause_hook, _hal_pause_hook, _pause_req

        PUBLIC  _hal_irq
        PUBLIC  _hal_slot2, _hal_frame, _hal_upd_buf, _hal_upd_len
        PUBLIC  _ppu_waitnmi, _ppu_off, _ppu_on_all, _ppu_on_bg, _ppu_on_spr, _ppu_mask, _ppu_system
        PUBLIC  _oam_rotate, _oam_fix, _hal_spr_dx, _nt_col_upload, _hal_left_mask, _hal_backdrop
        PUBLIC  _oam_clear, _oam_size, _oam_spr, _oam_meta_spr, _oam_hide_rest
        PUBLIC  _pal_all, _pal_bg, _pal_spr, _pal_col, _pal_clear, _pal_bright
        PUBLIC  _pad_poll, _pad_trigger, _pad_state
        PUBLIC  _scroll, _split, _hal_split, _nt_row_upload, _vram_job, _hal_job_n, _spr_tiles_at
        PUBLIC  _bank_bg, _bank_spr, _bankswitch
        PUBLIC  _rand8, _rand16, _set_rand, hal_seed
        PUBLIC  _set_vram_update, _vram_adr, _vram_put, _vram_fill, _vram_inc
        PUBLIC  _vram_read, _vram_write, _unrle_vram
        PUBLIC  _memfill, _delay

; ============================================================================
; Interrupt handler (jumped to from $0038 by crt0_agnes)
; ============================================================================
; vblank work, in order: SAT (192 bytes), CRAM if dirty (32), update list,
; scroll registers; then sound with its banks mapped; then slot 2 restored.
; Worst case VDP traffic ~ 3.1k + 0.6k + 32 x 94 = ~6.7k cycles, well inside
; the ~15.9k-cycle NTSC vblank (70 lines x 228).
; Two entry points:
;   _hal_irq    complete interrupt handler: point the $0038 vector at it
;               (crt0_agnes does "jp _hal_irq").
;   hal_vblank  the frame work as a subroutine, for crt0s that own the IRQ:
;               with z88dk's stock crt0 call  add_raster_int (hal_vblank).
;               Preserves BC, DE, HL (the stock dispatcher saves AF, HL, BC, DE).
_hal_irq:
        push    af
        in      a, (VDP_CTRL)           ; acknowledge; bit 7 = frame interrupt
        or      a
        jp      p, irq_line             ; line interrupt: the split (hal_split)
        call    hal_vblank
irq_done:
        pop     af
        ei
        reti
irq_line:                               ; the lines from the split on: their H scroll
        ld      a, (hal_split_x)
        out     (VDP_CTRL), a
        ld      a, $88
        out     (VDP_CTRL), a
        jr      irq_done

hal_vblank:
_hal_vblank:
        push    bc
        push    de
        push    hl

        ld      hl, _hal_frame
        inc     (hl)

        ld      a, (hal_on)
        or      a
        jp      z, irq_sound            ; display off: main code owns the VDP

        ; --- 1. sprite table ------------------------------------------------
        ; Only the n sprites in use are sent (n = last oam_hide_rest / 0 after
        ; oam_clear), followed by the $D0 end marker. The first F sprites
        ; (oam_fix: the player's) always go first, in order, so they keep
        ; priority and never drop out. Sprite rotation (on by default,
        ; oam_rotate (0) turns it off) applies to the rest: they are sent
        ; starting at entry s (F <= s < n) and wrapping round to F, with s
        ; advancing by a prime every frame, so when more than 8 sprites share
        ; a line a different set is dropped each frame (flicker instead of
        ; permanently missing sprites).
        ; Three segments: [0, F), [s, n), [F, s).
        ld      a, (hal_oam_n)
        ld      e, a                    ; E = n
        or      a
        jp      z, irq_sat_empty
        ld      a, (hal_oam_fix)
        cp      e
        jr      c, irq_sat_fix
        ld      a, e                    ; F = min (fix, n)
irq_sat_fix:
        ld      (hal_seg_c0), a
        ld      d, a                    ; D = F
        ld      a, e
        sub     d
        jr      z, irq_sat_norot        ; nothing to rotate
        ld      b, a                    ; B = n - F
        ld      a, (hal_rot_off)
        or      a
        ld      a, 0
        jr      nz, irq_sat_r
        ld      a, (hal_rot_pos)
        add     a, HAL_ROT_STEP
irq_sat_mod:
        cp      b
        jr      c, irq_sat_r
        sub     b
        jr      irq_sat_mod
irq_sat_r:
        ld      (hal_rot_pos), a        ; 0 <= r < n - F
irq_sat_norot:
        add     a, d                    ; s = F + r (F = n if nothing to rotate)
        ld      (hal_seg_s1), a
        ld      b, a
        ld      a, e
        sub     b
        ld      (hal_seg_c1), a         ; n - s
        ld      a, b
        sub     d
        ld      (hal_seg_c2), a         ; s - F
        ; Y table
        xor     a
        out     (VDP_CTRL), a
        ld      a, $3f | $40
        out     (VDP_CTRL), a
        ld      h, hal_sat_hi
        ld      c, VDP_DATA
        ld      l, 0
        ld      a, (hal_seg_c0)
        call    irq_sat_out
        ld      a, (hal_seg_s1)
        ld      l, a
        ld      a, (hal_seg_c1)
        call    irq_sat_out
        ld      l, d
        ld      a, (hal_seg_c2)
        call    irq_sat_out
        ld      a, $d0
        out     (c), a                  ; end marker (harmless at $3F40 if n = 64)
        ; X/tile pairs, same segments
        ld      a, $80
        out     (VDP_CTRL), a
        ld      a, $3f | $40
        out     (VDP_CTRL), a
        ld      l, $80
        ld      a, (hal_seg_c0)
        add     a, a
        call    irq_sat_out
        ld      a, (hal_seg_s1)
        add     a, a
        or      $80
        ld      l, a
        ld      a, (hal_seg_c1)
        add     a, a
        call    irq_sat_out
        ld      a, d
        add     a, a
        or      $80
        ld      l, a
        ld      a, (hal_seg_c2)
        add     a, a
        call    irq_sat_out
        jr      irq_sat_done
irq_sat_out:
        ; A bytes from (HL) to the VDP; A = 0: nothing. 2 x 64 = 128 fits B.
        or      a
        ret     z
        ld      b, a
        otir
        ret
irq_sat_empty:
        out     (VDP_CTRL), a           ; A = 0: $3F00
        ld      a, $3f | $40
        out     (VDP_CTRL), a
        ld      a, $d0
        out     (VDP_DATA), a
irq_sat_done:
        ld      c, VDP_DATA             ; the palette upload below relies on C

        ; --- 2. palette ------------------------------------------------------
        ld      a, (hal_pal_dirty)
        or      a
        jr      z, irq_nopal
        xor     a
        ld      (hal_pal_dirty), a
        out     (VDP_CTRL), a
        ld      a, $c0
        out     (VDP_CTRL), a
        ld      hl, hal_pal_out
        ld      b, 32
irq_pal:
        outi
        outi
        outi
        outi
        jp      nz, irq_pal
irq_nopal:

        ; --- 3. update list: records {addr lo, addr hi | $40, data lo, data hi}
        ;        length in bytes in (_hal_upd_len) (points at the engine's
        ;        update_index), buffer at (_hal_upd_buf)
        ld      hl, (_hal_upd_len)
        ld      a, h
        or      l
        jr      z, irq_noupd
        ld      a, (hl)
        rrca
        rrca
        and     $3f                     ; records
        jr      z, irq_noupd
        ld      d, a
        ld      hl, (_hal_upd_buf)
irq_upd:
        ld      c, VDP_CTRL
        outi
        outi
        ld      c, VDP_DATA
        outi
        outi
        dec     d
        jp      nz, irq_upd
irq_noupd:

        ; --- 3b. name table row: nt_row_upload () leaves one block (up to 255
        ;     bytes, e.g. two character rows = one metatile row, 128 bytes) to
        ;     copy here, so a scroller writes the incoming row and moves the
        ;     scroll register in the same vblank.
        ld      a, (hal_row_len)
        or      a
        jr      z, irq_norow
        ld      b, a
        xor     a
        ld      (hal_row_len), a
        ld      hl, (hal_row_vram)
        ld      a, l
        out     (VDP_CTRL), a
        ld      a, h
        or      $40
        out     (VDP_CTRL), a
        ld      hl, (hal_row_src)
        ld      c, VDP_DATA
irq_row:
        outi                            ; 16 cycles + jp: 26 per byte (safe pace)
        jp      nz, irq_row
irq_norow:

        ; --- 3b'. name table column: nt_col_upload () leaves one column (a
        ;     word per character row, 64 bytes apart) for a horizontal scroller.
        ld      a, (hal_col_len)
        or      a
        jp      z, irq_nocol
        ld      b, a
        xor     a
        ld      (hal_col_len), a
        ld      hl, (hal_col_src)
        ld      de, (hal_col_vram)
        ld      c, VDP_DATA
        ld      a, b
        cp      24
        jp      nz, irq_col
        ; 24 rows (the whole screen): unrolled
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        outi
        ld      a, e                    ; (time between the two data writes;
        add     a, 64                   ; OUTI changes the carry: test it first)
        ld      e, a
        jr      nc, ASMPC + 3
        inc     d
        outi
        jp      irq_nocol
irq_col:
        ld      a, e
        out     (VDP_CTRL), a
        ld      a, d
        or      $40
        out     (VDP_CTRL), a
        ld      a, (hl)
        inc     hl
        out     (c), a
        ld      a, e                    ; (time between the two data writes)
        add     a, 64
        ld      e, a
        ld      a, (hl)
        inc     hl
        out     (c), a
        jr      nc, irq_col_nc
        inc     d
irq_col_nc:
        djnz    irq_col
irq_nocol:

        ; --- 3c. VRAM jobs: blocks queued with vram_job () (the engine's
        ;     streamed sprite cells), records {vram, src, tiles}. Copied at the
        ;     safe pace like the row above, so a long one may go on past the
        ;     end of vblank (the screen top is drawn meanwhile).
        ld      a, (_hal_job_n)
        or      a
        jr      z, irq_nojob
        ld      e, a                    ; E = jobs
        ld      hl, hal_jobs
irq_job:
        ld      c, (hl)
        inc     hl
        ld      b, (hl)
        inc     hl
        ld      a, c
        out     (VDP_CTRL), a
        ld      a, b
        or      $40
        out     (VDP_CTRL), a
        ld      c, (hl)
        inc     hl
        ld      b, (hl)
        inc     hl
        ld      d, (hl)                 ; D = tiles
        inc     hl
        push    hl
        ld      h, b
        ld      l, c                    ; HL = src
        ld      c, VDP_DATA
irq_job_t:
        ld      b, 32
irq_job_b:
        outi                            ; 16 + 10: 26 cycles a byte
        jp      nz, irq_job_b
        dec     d
        jr      nz, irq_job_t
        pop     hl
        dec     e
        jr      nz, irq_job
        xor     a
        ld      (_hal_job_n), a
irq_nojob:

        ; --- 4. scroll ---------------------------------------------------------
        ld      a, (hal_scroll_x)
        out     (VDP_CTRL), a
        ld      a, $88
        out     (VDP_CTRL), a
        ld      a, (hal_scroll_y)
        out     (VDP_CTRL), a
        ld      a, $89
        out     (VDP_CTRL), a

        ; --- the split (hal_split): line counter (reg 10) and line IRQ (reg 0
        ;     bit 4) for this frame
        ld      a, (hal_split_line)
        or      a
        jr      z, irq_nosplit
        dec     a
        out     (VDP_CTRL), a
        ld      a, $8a
        out     (VDP_CTRL), a
        ld      a, (hal_reg0)
        or      $10
        jr      irq_reg0
irq_nosplit:
        dec     a                       ; $ff: line counter off
        out     (VDP_CTRL), a
        ld      a, $8a
        out     (VDP_CTRL), a
        ld      a, (hal_reg0)
irq_reg0:
        out     (VDP_CTRL), a
        ld      a, $80
        out     (VDP_CTRL), a

irq_sound:
        ; --- Pause: the NMI latch becomes PAD_START for exactly one frame, so
        ;     pad_poll/pad_trigger/pad_state agree within that frame
        ld      a, (_pause_req)
        ld      (hal_start), a
        xor     a
        ld      (_pause_req), a

        ; --- 5. sound adapter (maps its own banks), then slot 2 back
        call    hal_snd_frame
        ld      a, (_hal_slot2)
        ld      (MAPPER2), a

        pop     hl
        pop     de
        pop     bc
        ret

; Pause button. hal_nmi: complete NMI handler (crt0_agnes: "jp hal_nmi" at $0066).
; hal_pause_hook: subroutine for crt0s that own the NMI (stock z88dk crt0:
; add_pause_int (hal_pause_hook)).
hal_nmi:
        push    af
        ld      a, 1
        ld      (_pause_req), a
        pop     af
        retn
hal_pause_hook:
_hal_pause_hook:
        ld      a, 1
        ld      (_pause_req), a
        ret

; void hal_init (void): VDP registers for the neslib_sms layout, display off,
; frame IRQ off (ppu_off/ppu_on_all start it). Call first. crt0_agnes already
; sets the same registers; with another crt0 this is required.
;   name table $3800, SAT $3F00, sprite patterns $2000 (tiles 256-511), 192 lines
_hal_init:
        di
        ld      hl, hal_vdp_regs
        ld      b, hal_vdp_regs_end - hal_vdp_regs
        ld      c, VDP_CTRL
        otir
        xor     a
        ld      (hal_on), a
        call    _oam_clear              ; empty sprite list
        ld      a, (hal_irq_ok)
        or      a
        ret     z
        ei
        ret

; ============================================================================
; Frame / display control
; ============================================================================
_ppu_waitnmi:                           ; wait for the next frame interrupt
        ld      a, (hal_irq_ok)         ; interrupts not started yet: don't halt forever
        or      a
        ret     z
        ld      hl, _hal_frame
        ld      a, (hl)
pw_loop:
        halt
        cp      (hl)
        jr      z, pw_loop
        ret

; reg 1 = $E0: display on, frame IRQ on.  $A0: display off, frame IRQ on
; (music keeps playing while the screen is being drawn).
_ppu_on_all:
_ppu_on_bg:
_ppu_on_spr:
        call    _ppu_waitnmi_ei
        ld      a, 1
        ld      (hal_on), a
        ld      a, $e0
        jr      set_reg1

_ppu_off:
        call    _ppu_waitnmi_ei
        xor     a
        ld      (hal_on), a
        ld      (hal_split_line), a     ; no split (and no line IRQs) while off:
        ld      a, (hal_reg0)           ; the main code writes VRAM then
        di
        out     (VDP_CTRL), a
        ld      a, $80
        out     (VDP_CTRL), a
        ei
        ld      a, $a0
set_reg1:
        di
        out     (VDP_CTRL), a
        ld      a, $81
        out     (VDP_CTRL), a
        ei
        ret

_ppu_mask:                              ; fastcall L: NES mask; $18 bits = show bg/spr
        ld      a, l
        and     $18
        jr      z, _ppu_off
        jr      _ppu_on_all

; Wait for a frame only if interrupts are running (first call happens with
; the frame IRQ still disabled by crt0).
_ppu_waitnmi_ei:
        ld      a, (hal_irq_ok)
        or      a
        jp      nz, _ppu_waitnmi
        inc     a
        ld      (hal_irq_ok), a
        ei
        ret

; unsigned char ppu_system (void): 0 = PAL, non-zero = NTSC (neslib semantics).
; Counts a tight loop between two "line 0" events: NTSC ~1810, PAL ~2162.
_ppu_system:
        di
ps_wait0:
        in      a, (VDP_VCNT)
        or      a
        jr      nz, ps_wait0
ps_wait1:
        in      a, (VDP_VCNT)
        or      a
        jr      z, ps_wait1
        ld      de, 0
ps_count:
        inc     de                      ; 6
        in      a, (VDP_VCNT)           ; 11
        or      a                       ; 4
        jr      nz, ps_count            ; 12   = 33 cycles
        ld      a, (hal_irq_ok)
        or      a
        jr      z, ps_noei
        ei
ps_noei:
        ld      hl, 1
        ld      a, d                    ; DE < $07C2 -> NTSC
        cp      $07
        ret     c
        jr      nz, ps_pal
        ld      a, e
        cp      $c2
        ret     c
ps_pal:
        dec     l
        ret

; ============================================================================
; Sprites
; ============================================================================
_oam_clear:
        ; all 64 sprites hidden (Y = $C0: below the 192 visible lines). The
        ; shadow never holds $D0 (the VDP's end-of-list marker): the IRQ adds
        ; it after the n sprites in use, so a stale entry (e.g. the slot the
        ; engine never draws) can't cut the rotated list short.
        ld      hl, hal_sat
        ld      b, 64
        ld      a, HAL_HIDDEN_Y
oc_loop:
        ld      (hl), a
        inc     l
        djnz    oc_loop
        xor     a
        ld      (hal_oam_n), a
        ld      (hal_oam_fix), a
        ld      (_hal_spr_dx), a
        ld      (_hal_spr_dx + 1), a
        ret

; void oam_fix (unsigned char sprid) __z88dk_fastcall: the sprites before
; sprid (NES byte offset, as oam_spr returns: 4 per sprite) are always sent
; first and in order, out of the rotation: they keep priority over the rest
; and never flicker. AGNES passes oam_index right after drawing the player.
_oam_fix:
        ld      a, l
        rrca
        rrca
        and     $3f
        ld      (hal_oam_fix), a
        ret

; void oam_rotate (unsigned char on) __z88dk_fastcall: sprite rotation on/off
; (on after reset). With it on, the hardware order of the sprites changes every
; frame, so overlapping sprites also swap which one is in front.
_oam_rotate:
        ld      a, l
        or      a
        ld      a, 0
        jr      nz, orot_set
        inc     a
orot_set:
        ld      (hal_rot_off), a
        ret

_oam_size:                              ; NES 8x8 / 8x16 -> VDP reg 1 bit 1
        ret                             ; 8x16 needs even tile numbers: per game, see docs

; unsigned char oam_hide_rest (unsigned char sprid) __z88dk_fastcall
_oam_hide_rest:
        ld      a, l
        rrca
        rrca
        and     $3f
        ld      l, a
        ld      h, hal_sat_hi
        ld      (hl), HAL_HIDDEN_Y      ; first unused sprite hidden in the shadow
        ld      (hal_oam_n), a          ; sprites in use: the IRQ sends only these
        ret

; unsigned char oam_spr (x, y, chrnum, attr, sprid) __z88dk_callee
; returns sprid + 4. attr is ignored (no flip/palette per sprite on SMS).
_oam_spr:
        pop     de                      ; return
        pop     hl                      ; sprid
        ld      a, l
        pop     hl                      ; attr (ignored)
        pop     bc                      ; chrnum
        pop     hl                      ; y
        ld      b, l                    ; B = y, C = chr
        pop     hl                      ; x
        push    de
        ld      e, a                    ; E = sprid
        ; hal_spr_dx (a horizontal scroller's room offset): X = x + dx, the
        ; sprite left out when that is not in 0..255
        push    de
        ld      h, 0
        ld      de, (_hal_spr_dx)
        add     hl, de
        pop     de
        ld      a, h
        or      a
        jr      z, os_in
        ld      l, e                    ; off screen: sprid back, unchanged
        ld      h, 0
        ret
os_in:
        ld      a, e                    ; sprid
        rrca
        rrca
        and     $3f
        ld      d, a                    ; D = n
        ld      a, b
        dec     a                       ; SMS draws sprites one line lower
        cp      $d0
        jr      nz, os_y
        inc     a
os_y:
        ld      b, l                    ; B = x
        ld      l, d
        ld      h, hal_sat_hi
        ld      (hl), a
        ld      a, l
        add     a, a
        or      $80
        ld      l, a
        ld      (hl), b
        inc     l
        ld      (hl), c
        ld      a, e
        add     a, 4
        ld      l, a
        ld      h, 0
        ret

; unsigned char oam_meta_spr (x, y, sprid, const unsigned char *data) __z88dk_callee
; data: { dx, dy, tile } ... $80. dx/dy are signed. Returns sprid + 4 * count.
; Uses AF'. ~111 cycles per hardware sprite.
_oam_meta_spr:
        pop     hl                      ; return
        pop     de                      ; data
        pop     bc                      ; C = sprid
        ex      (sp), hl                ; HL = y, (sp) = return
        ld      b, l                    ; B = y
        pop     hl
        ex      (sp), hl                ; HL = x, (sp) = return
        ld      a, c
        rrca
        rrca
        and     $3f
        ld      c, l                    ; C = x
        ld      l, a                    ; L = n
        ld      h, hal_sat_hi
        cp      64
        jr      nc, oms_done
        ; hal_spr_dx != 0 (a horizontal scroller's room offset): the slower
        ; loop below, which leaves out pieces whose X is not in 0..255
        ld      a, (_hal_spr_dx)
        or      a
        jr      nz, oms_dx
        ld      a, (_hal_spr_dx + 1)
        or      a
        jr      nz, oms_dx
oms_loop:
        ld      a, (de)                 ; dx
        cp      $80
        jr      z, oms_done
        cp      $81                     ; streamed cell (smsgfx STREAM): ends too
        jr      z, oms_done
        inc     de
        add     a, c
        ex      af, af'                 ; A' = screen x
        ld      a, (de)                 ; dy
        inc     de
        add     a, b
        dec     a                       ; SMS Y is one line lower
        cp      $d0                     ; $D0 would end the list: nudge
        jr      nz, oms_y
        inc     a
oms_y:
        ld      (hl), a                 ; Y[n]
        ld      a, l
        add     a, a
        or      $80
        ld      l, a                    ; L = $80 + 2n
        ex      af, af'
        ld      (hl), a                 ; X
        inc     l
        ld      a, (de)                 ; tile
        inc     de
        ld      (hl), a
        ld      a, l                    ; L = $81 + 2n  ->  n + 1
        inc     a
        and     $7f
        rrca
        ld      l, a
        cp      64
        jr      c, oms_loop
oms_done:
        ld      a, l
        add     a, a
        add     a, a                    ; back to a NES-style byte offset
        ld      l, a
        ld      h, 0
        ret

oms_dx:
        ; base = x + hal_spr_dx. A piece is drawn when base + dx is in
        ; 0..255, that is, when dx is in lo..hi, with lo = max (-128, -base)
        ; and hi = min (127, 255 - base). Then its screen X is just
        ; dx + (base & 255), so the loop below is oms_loop plus a range test
        ; on dx: dx ^ $80 - lo ^ $80 < hi - lo + 1 (IXL = lo ^ $80, IXH =
        ; hi - lo + 1; IX is saved, the C code does not expect it to change).
        push    ix
        push    hl
        ld      l, c
        ld      h, 0
        push    de
        ld      de, (_hal_spr_dx)
        add     hl, de                  ; HL = base
        ld      c, l                    ; C = base & 255
        ex      de, hl                  ; DE = base
        ; lo = -base, at least -128 (base < -127: none visible)
        ld      hl, 0
        or      a
        sbc     hl, de                  ; HL = -base
        ld      a, h
        or      a
        jr      z, oms_dx_lo_pos
        inc     a
        jr      z, oms_dx_lo_neg
        bit     7, h
        jp      z, oms_dx_none          ; -base >= 256
        jr      oms_dx_lo_min           ; -base < -256
oms_dx_lo_neg:
        bit     7, l
        jr      nz, oms_dx_lo_ok        ; -128..-1
oms_dx_lo_min:
        ld      l, $80
        jr      oms_dx_lo_ok
oms_dx_lo_pos:
        bit     7, l
        jp      nz, oms_dx_none         ; -base 128..255
oms_dx_lo_ok:
        ld      a, l
        xor     $80
        ld      ixl, a                  ; IXL = lo ^ $80
        ; hi = 255 - base, at most 127 (below -128: none visible)
        ld      hl, 255
        or      a
        sbc     hl, de                  ; HL = 255 - base
        ld      a, h
        or      a
        jr      z, oms_dx_hi_pos
        inc     a
        jr      z, oms_dx_hi_neg
        bit     7, h
        jp      nz, oms_dx_none         ; < -256
        jr      oms_dx_hi_max           ; >= 256
oms_dx_hi_neg:
        bit     7, l
        jp      z, oms_dx_none          ; -256..-129
        jr      oms_dx_hi_ok            ; -128..-1
oms_dx_hi_pos:
        bit     7, l
        jr      z, oms_dx_hi_ok
oms_dx_hi_max:
        ld      l, 127                  ; 128 or more: 127
oms_dx_hi_ok:
        ld      a, l
        xor     $80
        sub     ixl
        inc     a                       ; hi - lo + 1 (0: all 256)
        ld      ixh, a
        pop     de
        pop     hl
        or      a
        jr      nz, oms_dx_loop
        pop     ix
        jp      oms_loop                ; every dx visible
oms_dx_loop:
        ld      a, (de)                 ; dx
        cp      $80
        jp      z, oms_dx_end
        cp      $81
        jp      z, oms_dx_end
        inc     de
        xor     $80
        sub     ixl
        cp      ixh
        jr      nc, oms_dx_skip
        add     a, ixl
        xor     $80                     ; dx again
        add     a, c
        ex      af, af'                 ; A' = screen x
        ld      a, (de)                 ; dy
        inc     de
        add     a, b
        dec     a
        cp      $d0
        jr      nz, oms_dx_y
        inc     a
oms_dx_y:
        ld      (hl), a                 ; Y[n]
        ld      a, l
        add     a, a
        or      $80
        ld      l, a
        ex      af, af'
        ld      (hl), a                 ; X
        inc     l
        ld      a, (de)                 ; tile
        inc     de
        ld      (hl), a
        ld      a, l
        inc     a
        and     $7f
        rrca
        ld      l, a
        cp      64
        jr      c, oms_dx_loop
oms_dx_end:
        pop     ix
        jp      oms_done
oms_dx_skip:
        inc     de                      ; dy, tile: not drawn
        inc     de
        jr      oms_dx_loop
oms_dx_none:
        pop     de
        pop     hl
        pop     ix
        jp      oms_done

; ============================================================================
; Palettes: hal_pal_base holds the game's 32 colours, hal_pal_out the
; brightness-adjusted copy the IRQ uploads.
; ============================================================================
_pal_all:                               ; fastcall HL = 32 colours
        ld      de, hal_pal_base
        ld      bc, 32
        jr      pal_copy
_pal_bg:                                ; fastcall HL = 16 colours
        ld      de, hal_pal_base
        jr      pal_16
_pal_spr:
        ld      de, hal_pal_base + 16
pal_16:
        ld      bc, 16
pal_copy:
        ldir
        jr      pal_update

_pal_col:                               ; callee (index, colour)
        pop     hl
        pop     bc                      ; C = colour
        ex      (sp), hl                ; L = index
        ld      a, l
        and     31
        ld      l, a
        ld      h, 0
        ld      de, hal_pal_base
        add     hl, de
        ld      (hl), c
        jr      pal_update

_pal_clear:
        ld      hl, hal_pal_base
        ld      de, hal_pal_base + 1
        ld      bc, 31
        ld      (hl), b
        ldir
        jr      pal_update

_pal_bright:                            ; fastcall L = 0..8 (4 = normal)
        ld      a, l
        cp      9
        jr      c, pb_ok
        ld      a, 8
pb_ok:
        ld      (hal_bright), a
        ; fall through
pal_update:                             ; hal_pal_out[i] = fade[bright][base[i]]
        ld      a, (hal_bright)
        ld      l, a
        ld      h, 0
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl
        add     hl, hl                  ; * 64
        ld      de, hal_fade_tab
        add     hl, de
        ld      (hal_fade_row), hl
        ld      hl, hal_pal_base
        ld      de, hal_pal_out
        ld      b, 32
pu_loop:
        push    bc
        ld      a, (hl)
        and     $3f
        ld      c, a
        ld      b, 0
        push    hl
        ld      hl, (hal_fade_row)
        add     hl, bc
        ld      a, (hl)
        ld      (de), a
        pop     hl
        pop     bc
        inc     hl
        inc     de
        djnz    pu_loop
        ld      a, 1
        ld      (hal_pal_dirty), a
        ret

; ============================================================================
; Pads.  unsigned char pad_poll (unsigned char pad) __z88dk_fastcall
; Returns neslib PAD_* bits. PAD_START = console Pause (NMI latch turned into
; a one-frame press by the IRQ). PAD_SELECT is not mapped (no button); games can map a combo.
; ============================================================================
_pad_poll:
        ld      a, l
        or      a
        jr      nz, pp_two
        in      a, (PORT_PAD1)
        cpl
        and     $3f
        jr      pp_map
pp_two:
        in      a, (PORT_PAD1)          ; pad 2 up/down in bits 6-7
        rlca
        rlca
        and     $03
        ld      b, a
        in      a, (PORT_PAD2)          ; pad 2 left/right/1/2 in bits 0-3
        add     a, a
        add     a, a
        or      b
        cpl
        and     $3f
pp_map:
        ld      c, l                    ; C = pad number
        ld      hl, hal_pad_tab
        add     a, l
        ld      l, a
        adc     a, h
        sub     l
        ld      h, a
        ld      b, (hl)                 ; B = NES bits
        ld      a, c
        or      a
        jr      nz, pp_store
        ld      a, (hal_start)
        or      a
        jr      z, pp_store
        set     3, b                    ; PAD_START
pp_store:
        ld      hl, hal_pad_state
        ld      a, c
        and     1
        add     a, l
        ld      l, a
        adc     a, h
        sub     l
        ld      h, a                    ; HL = &state[pad]
        ld      a, (hl)                 ; previous
        cpl
        and     b                       ; newly pressed
        inc     hl
        inc     hl
        ld      (hl), a                 ; trigger[pad]
        dec     hl
        dec     hl
        ld      (hl), b
        ld      l, b
        ld      h, 0
        ret

_pad_trigger:                           ; fastcall L = pad
        push    hl
        call    _pad_poll
        pop     hl
        ld      a, l
        and     1
        ld      hl, hal_pad_state + 2
        jr      ps_get
_pad_state:
        ld      a, l
        and     1
        ld      hl, hal_pad_state
ps_get:
        add     a, l
        ld      l, a
        adc     a, h
        sub     l
        ld      h, a
        ld      l, (hl)
        ld      h, 0
        ret

; ============================================================================
; Scroll.  scroll (x, y) __z88dk_callee.  SMS H scroll moves the picture
; right when it grows, NES moves it left: hscroll = -x.  V scroll wraps at 224.
; ============================================================================
_scroll:
        pop     bc
        pop     de                      ; y
        pop     hl                      ; x
        push    bc
        xor     a
        sub     l
        ld      (hal_scroll_x), a
        ex      de, hl                  ; HL = y (16 bits: a scroller's world y)
        ld      de, -224
sc_mod:
        ld      a, h
        or      a
        jr      nz, sc_sub
        ld      a, l
        cp      224
        jr      c, sc_ok
sc_sub:
        add     hl, de
        jr      sc_mod
sc_ok:
        ld      (hal_scroll_y), a
        ret

; void nt_row_upload (unsigned int vram, const unsigned char *src, unsigned char len) __z88dk_callee
; Copies len bytes (1..255) from src to VRAM at the next vblank, before the
; scroll registers are written. One block per frame; a second call in the
; same frame replaces the first. src must stay valid until then.
_nt_row_upload:
        pop     hl                      ; return
        pop     bc                      ; C = len
        pop     de                      ; src
        ex      (sp), hl                ; HL = vram, return back on the stack
        ld      (hal_row_vram), hl
        ld      (hal_row_src), de
        ld      a, c
        ld      (hal_row_len), a
        ret

; void nt_col_upload (unsigned int vram, const unsigned char *src, unsigned char rows) __z88dk_callee
; A name-table column: rows words from src, to vram, vram + 64, ... at the
; next vblank (before the scroll registers, like nt_row_upload). One column
; per frame; a second call replaces the first. src must stay valid until then.
_nt_col_upload:
        pop     hl                      ; return
        pop     bc                      ; C = rows
        pop     de                      ; src
        ex      (sp), hl                ; HL = vram, return back on the stack
        ld      (hal_col_vram), hl
        ld      (hal_col_src), de
        ld      a, c
        ld      (hal_col_len), a
        ret

; void hal_left_mask (unsigned char on) __z88dk_fastcall: VDP register 0 bit 5,
; the leftmost 8 pixels in the border colour (a horizontal scroller draws the
; incoming column there)
; void hal_backdrop (unsigned char c) __z88dk_fastcall: the border / backdrop
; colour (VDP register 7) is sprite palette entry c (0..15)
_hal_backdrop:
        ld      a, l
        and     15
        di
        out     (VDP_CTRL), a
        ld      a, $87
        out     (VDP_CTRL), a
        ei
        ret

_hal_left_mask:
        ld      a, l
        or      a
        ld      a, $06
        jr      z, hlm_set
        ld      a, $26
hlm_set:
        ld      (hal_reg0), a           ; (the vblank writes reg 0 again: the split)
        di
        out     (VDP_CTRL), a
        ld      a, $80
        out     (VDP_CTRL), a
        ei
        ret

; void vram_job (unsigned int vram, const unsigned char *src, unsigned char tiles)
; __z88dk_callee: queue tiles * 32 bytes from src (RAM, or ROM in a fixed
; bank) to VRAM for the next vblank. Up to HAL_JOBS per frame; more are
; dropped (hal_job_n == HAL_JOBS). src must stay as it is until the vblank:
; hal_job_n goes back to 0 when the jobs are done.
        defc    HAL_JOBS = 4
_vram_job:
        pop     hl                      ; return
        pop     bc                      ; C = tiles
        pop     de                      ; src
        ex      (sp), hl                ; HL = vram, return back on the stack
        di
        ld      a, (_hal_job_n)
        cp      HAL_JOBS
        jr      nc, vj_out
        push    de
        push    hl
        ld      l, a
        add     a, a
        add     a, a
        add     a, l                    ; 5 bytes a record
        ld      l, a
        ld      h, 0
        ld      de, hal_jobs
        add     hl, de
        pop     de                      ; vram
        ld      (hl), e
        inc     hl
        ld      (hl), d
        inc     hl
        pop     de                      ; src
        ld      (hl), e
        inc     hl
        ld      (hl), d
        inc     hl
        ld      (hl), c
        ld      hl, _hal_job_n
        inc     (hl)
vj_out:
        ld      a, (hal_irq_ok)
        or      a
        ret     z
        ei
        ret

; void spr_tiles_at (unsigned char hi) __z88dk_fastcall: where the sprite
; patterns are. 0: tiles 0..255 ($0000), so the background can use 256..447;
; else tiles 256..511 ($2000), the default.
_spr_tiles_at:
        ld      a, l
        or      a
        ld      a, $fb
        jr      z, sta_set
        ld      a, $ff
sta_set:
        di
        out     (VDP_CTRL), a
        ld      a, $86
        out     (VDP_CTRL), a
        ld      a, (hal_irq_ok)
        or      a
        ret     z
        ei
        ret

_split:                                 ; callee (x, y): NES sprite-0 split; not used on SMS
        pop     hl
        pop     bc
        pop     bc
        jp      (hl)

; void hal_split (unsigned char line, unsigned char x) __z88dk_callee
; From screen line `line` (1..191) down, the picture is scrolled horizontally
; to x (as scroll (): NES direction) instead of the frame scroll, from the
; next frame on (a line interrupt). line 0: no split. Call it every frame or
; once: it stays until changed. The main code must not write the VDP with
; interrupts on while a split is set (the AGNES engine does not).
_hal_split:
        pop     hl
        pop     bc                      ; C = x
        pop     de                      ; E = line
        push    hl
        xor     a
        sub     c
        ld      (hal_split_x), a
        ld      a, e
        ld      (hal_split_line), a
        ret

; ============================================================================
; Banks. The current slot-2 bank is shadowed in _hal_slot2 so the IRQ can
; restore it after mapping music/sfx banks. Always switch through here.
; bankswitch is what the CHR-ROM data paths of AGNES call: on SMS it maps the
; data bank where the librarian put the map/enemies.
; ============================================================================
_bankswitch:                            ; fastcall L = bank
        ld      a, l
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        ret
_bank_bg:
_bank_spr:
        ret                             ; no CHR banks: tiles are uploaded to VRAM

; ============================================================================
; Random numbers: 16-bit xorshift (7,9,8), John Metcalf. ~80 cycles.
; ============================================================================
_rand8:                                 ; unsigned char: H must be 0, sccz80
        call    _rand16                 ; promotes the result as HL (else
        ld      h, 0                    ; rand8 () % 5 divides the whole seed)
        ret
_rand16:
        ld      hl, (hal_seed)
        ld      a, h
        rra
        ld      a, l
        rra
        xor     h
        ld      h, a
        ld      a, l
        rra
        ld      a, h
        rra
        xor     l
        ld      l, a
        xor     h
        ld      h, a
        ld      (hal_seed), hl
        ret
_set_rand:                              ; fastcall HL = seed (0 is replaced by 1)
        ld      a, h
        or      l
        jr      nz, sr_ok
        inc     l
sr_ok:
        ld      (hal_seed), hl
        ret

; ============================================================================
; VRAM. Addresses are SMS VRAM addresses ($3800 = name table).
; These are for the display-off case (neslib has the same rule); vram_put is
; slow enough to be safe with the display on as well (>= 26 cycles apart).
; ============================================================================

; void set_vram_update (unsigned char *len, unsigned char *buf) __z88dk_callee
; SMS form: pass the ADDRESS of the engine's update_index (bytes used) and
; the buffer; NULL, NULL disables. Records are 4 bytes (see header).
_set_vram_update:
        pop     bc
        pop     hl
        ld      (_hal_upd_buf), hl
        pop     hl
        ld      (_hal_upd_len), hl
        push    bc
        ret

_vram_adr:                              ; fastcall HL = address (write)
        ld      a, l
        di
        out     (VDP_CTRL), a
        ld      a, h
        or      $40
        out     (VDP_CTRL), a
        ld      a, (hal_irq_ok)
        or      a
        ret     z
        ei
        ret

_vram_put:                              ; fastcall L = byte
        ld      a, l
        out     (VDP_DATA), a
        ret

_vram_inc:                              ; NES +1/+32 step: SMS always +1
        ret

; void vram_fill (unsigned char n, unsigned int len) __z88dk_callee
_vram_fill:
        pop     hl
        pop     de                      ; len
        ex      (sp), hl                ; L = n
        ld      a, e
        or      d
        ret     z
        ld      a, l
        dec     de
        inc     d
        inc     e                       ; D,E = loop counters for 16-bit DJNZ style
        ld      b, e
        ld      c, VDP_DATA
vf_loop:
        out     (c), a
        djnz    vf_loop
        dec     d
        jr      nz, vf_loop
        ret

; void vram_write (unsigned char *src, unsigned int adr, unsigned int size) __z88dk_callee
_vram_write:
        pop     af                      ; return in AF (temporarily)
        pop     de                      ; size
        pop     hl                      ; adr
        call    vw_setadr
        pop     hl                      ; src
        push    af
        ld      a, e
        or      d
        ret     z
        dec     de
        inc     d
        inc     e
        ld      b, e
        ld      c, VDP_DATA
vw_loop:
        outi
        jr      nz, vw_loop
        dec     d
        jr      nz, vw_loop
        ret
vw_setadr:
        push    af
        ld      a, l
        di
        out     (VDP_CTRL), a
        ld      a, h
        or      $40
        out     (VDP_CTRL), a
        ld      a, (hal_irq_ok)
        or      a
        jr      z, vw_sa
        ei
vw_sa:
        pop     af
        ret

; void vram_read (unsigned char *dst, unsigned int adr, unsigned int size) __z88dk_callee
_vram_read:
        pop     af
        pop     de                      ; size
        pop     hl                      ; adr
        push    af
        ld      a, l
        di
        out     (VDP_CTRL), a
        ld      a, h
        and     $3f                     ; read setup
        out     (VDP_CTRL), a
        ld      a, (hal_irq_ok)
        or      a
        jr      z, vr_noei
        ei
vr_noei:
        pop     af
        pop     hl                      ; dst
        push    af
        ld      a, e
        or      d
        ret     z
        dec     de
        inc     d
        inc     e
        ld      b, e
        ld      c, VDP_DATA
vr_loop:
        ini
        jr      nz, vr_loop
        dec     d
        jr      nz, vr_loop
        ret

; void unrle_vram (const unsigned char *data, unsigned int vram) __z88dk_callee
; neslib RLE: first byte = tag. byte != tag: literal. tag, n: repeat the last
; byte n times. tag, 0: end.
_unrle_vram:
        pop     bc
        pop     hl                      ; vram
        call    vw_setadr
        pop     hl                      ; data
        push    bc
        ld      c, VDP_DATA
        ld      e, (hl)                 ; tag
        inc     hl
        ld      d, 0                    ; last byte
ur_loop:
        ld      a, (hl)
        inc     hl
        cp      e
        jr      z, ur_run
        out     (c), a
        ld      d, a
        jr      ur_loop
ur_run:
        ld      a, (hl)
        inc     hl
        or      a
        ret     z
        ld      b, a
        ld      a, d
ur_rep:
        out     (c), a
        djnz    ur_rep
        jr      ur_loop

; ============================================================================
; Memory and timing
; ============================================================================
; void memfill (void *dst, unsigned char value, unsigned int len) __z88dk_callee
_memfill:
        pop     af
        pop     bc                      ; len
        pop     de                      ; E = value
        pop     hl                      ; dst
        push    af
        ld      a, b
        or      c
        ret     z
        ld      (hl), e
        dec     bc
        ld      a, b
        or      c
        ret     z
        ld      d, h
        ld      e, l
        inc     de
        ldir
        ret

_delay:                                 ; fastcall L = frames
        ld      a, l
        or      a
        ret     z
dl_loop:
        push    af
        call    _ppu_waitnmi
        pop     af
        dec     a
        jr      nz, dl_loop
        ret

; ============================================================================
; HAL state
; ============================================================================
        SECTION bss_user
_hal_slot2:     defb    0
_hal_frame:     defb    0
hal_on:         defb    0
hal_oam_n:      defb    0               ; sprites in use (oam_hide_rest)
hal_rot_pos:    defb    0               ; rotation start
hal_rot_off:    defb    0               ; 0 = rotation on
hal_oam_fix:    defb    0               ; sprites sent first, out of the rotation (oam_fix)
hal_seg_c0:     defb    0               ; IRQ: sprite table segments [0, F) [s, n) [F, s)
hal_seg_s1:     defb    0
hal_seg_c1:     defb    0
hal_seg_c2:     defb    0
hal_irq_ok:     defb    0
hal_start:      defb    0
hal_pal_dirty:  defb    0
hal_row_vram:   defw    0
hal_row_src:    defw    0
hal_row_len:    defb    0
hal_col_vram:   defw    0
hal_col_src:    defw    0
hal_col_len:    defb    0
_hal_spr_dx:    defw    0               ; added to sprite X (oam_spr, oam_meta_spr)
hal_scroll_x:   defb    0
hal_scroll_y:   defb    0
hal_split_line: defb    0               ; hal_split: 0 = off
hal_split_x:    defb    0
_hal_upd_buf:   defw    0
_hal_upd_len:   defw    0
hal_pad_state:  defs    4               ; state[2], trigger[2]
hal_fade_row:   defw    0
_pause_req:     defb    0
hal_pal_base:   defs    32
hal_pal_out:    defs    32
_hal_job_n:     defb    0
hal_jobs:       defs    5 * 4           ; HAL_JOBS records {vram, src, tiles}

        SECTION data_user               ; initialised (copied from ROM by crt0)
hal_bright:     defb    4               ; normal brightness
hal_reg0:       defb    $06             ; VDP reg 0 as set (left mask), for the vblank
hal_seed:       defw    $a5c3           ; xorshift seed must not be 0

        SECTION rodata_user
hal_vdp_regs:
        defb    $06, $80                ; reg0: mode 4, 192 lines
        defb    $80, $81                ; reg1: display off, frame IRQ off
        defb    $ff, $82                ; reg2: name table $3800
        defb    $ff, $83
        defb    $ff, $84
        defb    $ff, $85                ; reg5: SAT $3F00
        defb    $ff, $86                ; reg6: sprite patterns $2000
        defb    $00, $87                ; reg7: backdrop = sprite colour 0
        defb    $00, $88
        defb    $00, $89
        defb    $ff, $8a                ; line counter off
hal_vdp_regs_end:
