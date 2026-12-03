; ============================================================================
; printer_sms.asm - AGNES engine/printer.h hot paths, rewritten in pure Z80
;
; Replaces the C (and 6502 inline asm) versions of:
;   ul_putc, clear_update_list, p_t, draw_tile, update_list_tile, map_set,
;   get_byte, pr_str, pr_ul_str (as pr_ul_str_raw, without the frame waits), cls
; Same contracts as the NES engine: parameters in the engine's globals
; (_x, _y, _n, _t, gp_addr, gp_gen, rdit...), no C arguments except pr_str.
;
; SMS data formats used here:
;   update_list : records of 4 bytes {addr lo, addr hi | $40, data lo, data hi},
;                 update_index = bytes used (the HAL IRQ flushes it every frame)
;   c_ts_tmaps  : 8 bytes per metatile = 4 name-table words TL, TR, BL, BR
;                 (low byte tile, high byte flags: bit0 tile+256, bit1 hflip,
;                 bit2 vflip, bit3 sprite palette, bit4 priority) - mkts platform=sms
;   name table  : $3800 + (y * 32 + x) * 2   (char coordinates)
; upd_attr_table() has no SMS equivalent (palette bits live in each word).
; ============================================================================

        SECTION code_user

        defc    VDP_DATA   = $be
        defc    UPD_RECORDS = 32                ; UPDATE_LIST_SIZE
        IFNDEF  TOP_ADJUST
        defc    TOP_ADJUST = 0                  ; SMS: play area starts at row 0
        ENDIF

        EXTERN  __x, __y, __n, __t, _gp_addr, _gp_gen, _rdit
        EXTERN  _update_list, _update_index
        EXTERN  _c_ts_tmaps, _c_behs
        IFNDEF  MAP_SCROLL
        EXTERN  _map_buff, _map_attr
        ENDIF
        EXTERN  _vram_adr

        PUBLIC  _ul_putc, _clear_update_list, _p_t, _draw_tile, _update_list_tile, _update_list_tile_h
        IFNDEF  MAP_SCROLL
        PUBLIC  _map_set
        ENDIF
        PUBLIC  _get_byte, _pr_str, _pr_ul_str_raw, _cls
        PUBLIC  _ul_attr

; HL = $3800 + _y * 64 + _x * 2   (no write flag).  _y < 64, _x < 32.  76 cycles
nt_xy:
        ld      a, (__y)
        rrca
        rrca                            ; A = (y >> 2) | (y << 6)
        ld      h, a
        and     $c0
        ld      l, a                    ; L = (y & 3) << 6
        xor     h                       ; A = y >> 2
        add     a, $38
        ld      h, a
        ld      a, (__x)
        add     a, a
        add     a, l                    ; 2x <= 62 and L in {00,40,80,C0}: no carry
        ld      l, a
        ret

; ---------------------------------------------------------------------------
; void clear_update_list (void)  - just forget the records (no memfill needed)
_clear_update_list:
        xor     a
        ld      (_update_index), a
        ret

; ---------------------------------------------------------------------------
; void ul_putc (void): gp_addr <- _n (high byte = ul_attr), gp_addr += 2
; ~150 cycles (the C version measured ~490)
_ul_putc:
        ld      a, (_update_index)
        cp      UPD_RECORDS * 4
        ret     nc                      ; full: drop (NES version overflowed)
        ld      e, a
        ld      d, 0
        ld      hl, _update_list
        add     hl, de
        ld      de, (_gp_addr)
        ld      (hl), e
        inc     hl
        ld      a, d
        or      $40
        ld      (hl), a
        inc     hl
        ld      a, (__n)
        ld      (hl), a
        inc     hl
        ld      a, (_ul_attr)
        ld      (hl), a
        inc     de
        inc     de
        ld      (_gp_addr), de
        ld      a, (_update_index)      ; publish the record last (IRQ-safe)
        add     a, 4
        ld      (_update_index), a
        ret

; append one record: HL = VRAM address, DE -> 2 data bytes (DE += 2)
; preserves HL
ul_word:
        ld      a, (_update_index)
        cp      UPD_RECORDS * 4
        jr      nc, ulw_full
        push    hl
        push    de
        ld      e, a
        ld      d, 0
        ld      hl, _update_list
        add     hl, de
        pop     de
        pop     bc                      ; BC = VRAM address
        ld      (hl), c
        inc     hl
        ld      a, b
        or      $40
        ld      (hl), a
        inc     hl
        ld      a, (de)
        ld      (hl), a
        inc     hl
        inc     de
        ld      a, (de)
        ld      (hl), a
        inc     de
        ld      h, b
        ld      l, c
        ld      a, (_update_index)
        add     a, 4
        ld      (_update_index), a
        ret
ulw_full:
        inc     de
        inc     de
        ret

; ---------------------------------------------------------------------------
; void p_t (void): _n (0..99) as two digits at (_x, _y). Font: tile = ASCII-32,
; so '0' = 16 (same layout as AGNES). Subtract-10 loop, no division.
_p_t:
        call    nt_xy
        ld      (_gp_addr), hl
        ld      a, (__n)
        ld      b, $ff
pt_div:
        inc     b
        sub     10
        jr      nc, pt_div
        add     a, 10 + 16              ; units digit tile
        push    af
        ld      a, b
        add     a, 16                   ; tens digit tile
        ld      (__n), a
        call    _ul_putc
        pop     af
        ld      (__n), a
        jp      _ul_putc

; ---------------------------------------------------------------------------
; HL = metatile data for _t  (c_ts_tmaps + _t * 8)
tmap_t:
        ld      a, (__t)
        ld      l, a
        ld      h, 0
        add     hl, hl
        add     hl, hl
        add     hl, hl
        ld      de, (_c_ts_tmaps)
        add     hl, de
        ret

; void draw_tile (void): metatile _t at char coords (_x, _y), straight to VRAM.
; Display off only (as on NES). ~260 cycles (the C version measured ~1640).
_draw_tile:
        call    tmap_t
        ex      de, hl                  ; DE = data
        call    nt_xy                   ; HL = address
        push    hl
        call    _vram_adr
        ex      de, hl                  ; HL = data
        ld      c, VDP_DATA
        outi
        outi
        outi
        outi
        ex      (sp), hl                ; HL = address, (sp) = data
        ld      de, 64
        add     hl, de
        call    _vram_adr
        pop     hl
        outi
        outi
        outi
        outi
        ret

; void update_list_tile (void): same, through the update list (display on)
_update_list_tile:
        call    tmap_t
        ex      de, hl                  ; DE = data
        call    nt_xy                   ; HL = address
        call    ul_word
        inc     hl
        inc     hl
        call    ul_word
        ld      bc, 62
        add     hl, bc
        call    ul_word
        inc     hl
        inc     hl
        jp      ul_word

; void update_list_tile_h (void): update_list_tile for a horizontal scroller:
; the right column of the metatile wraps round to column 0 when _x is 31
; (the name table is a ring of 32 columns)
_update_list_tile_h:
        call    tmap_t
        ex      de, hl                  ; DE = data
        call    nt_xy                   ; HL = address
        call    ul_word                 ; TL
        call    ulh_right
        call    ul_word                 ; TR
        call    ulh_left
        ld      bc, 64
        add     hl, bc
        call    ul_word                 ; BL
        call    ulh_right
        jp      ul_word                 ; BR
ulh_right:                              ; HL: the next column, wrapping round
        ld      a, l
        and     $3e
        cp      $3e
        jr      z, ulh_wrap
        inc     hl
        inc     hl
        ret
ulh_wrap:
        ld      a, l
        sub     62
        ld      l, a
        ret
ulh_left:                               ; HL: back to the column of _x
        ld      a, (__x)
        add     a, a
        ld      c, a
        ld      a, l
        and     $c0
        or      c
        ld      l, a
        ret

; ---------------------------------------------------------------------------
        IFNDEF  MAP_SCROLL              ; the scroller has its own (engine/scroller_early.h)
; void map_set (void): metatile (_x, _y) := _t, update buffers and screen.
; Destroys _x, _y (they become char coords), like the NES version.
_map_set:
        ld      a, (__y)
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        ld      hl, __x
        or      (hl)
        ld      e, a
        ld      d, 0                    ; DE = COORDS (_x, _y)
        ld      hl, _map_buff
        add     hl, de
        ld      a, (__t)
        ld      (hl), a
        ld      c, a
        ld      b, 0
        ld      hl, (_c_behs)
        add     hl, bc
        ld      a, (hl)                 ; c_behs [_t]
        ld      hl, _map_attr
        add     hl, de
        ld      (hl), a
        ld      hl, __x
        sla     (hl)
        ld      a, (__y)
        add     a, a
        add     a, TOP_ADJUST
        ld      (__y), a
        jp      _update_list_tile
        ENDIF

; ---------------------------------------------------------------------------
; unsigned char get_byte (void): -- rdit; return *gp_gen ++;
_get_byte:
        ld      hl, _rdit
        dec     (hl)
        ld      hl, (_gp_gen)
        ld      a, (hl)
        inc     hl
        ld      (_gp_gen), hl
        ld      l, a
        ld      h, 0
        ret

; ---------------------------------------------------------------------------
; void pr_str (unsigned char *s) __z88dk_fastcall : direct VRAM (display off).
; '%' = new line (same as AGNES).
_pr_str:
        ex      de, hl                  ; DE = string
pr_line:
        call    nt_xy
        call    _vram_adr
        ld      a, (_ul_attr)
        ld      c, a
pr_loop:
        ld      a, (de)
        inc     de
        or      a
        ret     z
        cp      '%'
        jr      z, pr_nl
        sub     32
        out     (VDP_DATA), a
        ld      a, c
        out     (VDP_DATA), a
        jr      pr_loop
pr_nl:
        ld      hl, __y
        inc     (hl)
        jr      pr_line

; void pr_ul_str_raw (void): string at gp_gen, through the update list
; (the NES version also waits a frame before and after; the caller does that)
_pr_ul_str_raw:
        call    nt_xy
        ld      (_gp_addr), hl
pu_loop:
        ld      hl, (_gp_gen)
        ld      a, (hl)
        inc     hl
        ld      (_gp_gen), hl
        or      a
        ret     z
        sub     32
        ld      (__n), a
        call    _ul_putc
        jr      pu_loop

; ---------------------------------------------------------------------------
; void cls (void): clear the visible name table ($3800, 32 x 28 words) with
; the font's space: tile 0 + ul_attr (high byte), so a font at tile 256 works
_cls:
        ld      hl, $3800
        call    _vram_adr
        ld      c, VDP_DATA
        ld      a, (_ul_attr)
        ld      e, a
        ld      d, 7                    ; 7 x 128 words = 1792 bytes
cls_o:
        ld      b, 128
cls_loop:
        xor     a
        out     (c), a
        out     (c), e
        djnz    cls_loop
        dec     d
        jr      nz, cls_o
        ret

        SECTION bss_user
_ul_attr:       defb    0               ; high byte for ul_putc / pr_str (palette/priority)
