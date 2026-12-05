; ============================================================================
; general_sms.asm - AGNES engine/general.h collision & math helpers in pure Z80
;
; These run many times per frame (cm_two_points: 4-9 times per moving actor,
; collide: once per enemy, collide_in: per bullet x enemy and per hotspot),
; and under sccz80 they compile to helper-call-heavy code (16-bit compares,
; int parameters on the stack). Contracts are exactly the C ones, including
; C's int promotion in the comparisons (no 8-bit wrap-around).
;
; Engine constants (config.h) used here can be overridden at assembly time:
;   zcc ... -Ca-DPLAYER_COLLISION_VSTRETCH_BG=-4 -Ca-DPLAYER_COLLISION_VSTRETCH_FG=-4
;           -Ca-DENEMS_COLLISION_VSTRETCH_FG=0
; ============================================================================

        SECTION code_user

        IFNDEF  PLAYER_COLLISION_VSTRETCH_BG
        defc    PLAYER_COLLISION_VSTRETCH_BG = -4
        ENDIF
        IFNDEF  PLAYER_COLLISION_VSTRETCH_FG
        defc    PLAYER_COLLISION_VSTRETCH_FG = -4
        ENDIF
        IFNDEF  ENEMS_COLLISION_VSTRETCH_FG
        defc    ENEMS_COLLISION_VSTRETCH_FG = 0
        ENDIF

        EXTERN  _cx1, _cx2, _cy1, _cy2, _cy3, _at1, _at2, _at3
        EXTERN  _map_attr, _prx, _pry, __en_x, __en_y

        PUBLIC  _chr_read, _chr_bank
        EXTERN  _gp_chr, _hal_slot2
        PUBLIC  _cm_two_points, _cm_three_points, _collide, _collide_in
        PUBLIC  _saturate, _add_sign

        IFDEF   MAP_SCROLL
        EXTERN  _sec_axis, _p_seam
; Scroller, vertical section: map_attr is a pointer into the two-room window,
; which has a row of walls above it and the next room (or walls) below, so
; cy - 1 = -1 and cy - 1 = 12 are real rows.
; A = cy (0..15), C = cx  ->  A = map_attr [cx + ((cy - 1) << 4)]
; (cy 13..15: the next room, or the 4 rows under the window. A player in
; the room above the seam still has his feet there for a frame or two
; before he changes room: with 14 rows, a platform on row 1 of the next
; room was not seen and he fell through it.)
; Horizontal section: rows as in a flick-screen game (cy 0 is row 0, cy 13
; reads nothing: 0), and cx = 16 is column 0 of the room on the right
; (p_seam; walls if it is not in the window).
; destroys HL
        defc    ATTR_ROWS = 16
attr_at:
        ld      l, a
        ld      a, (_sec_axis)
        or      a
        jr      nz, aa_hl
        ld      a, l                    ; V: map_attr + cx + ((cy - 1) << 4)
        ld      hl, (_map_attr)
        dec     a
        jp      m, aa_v0                ; cy 0: the row of walls above
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        or      c                       ; (cy - 1) * 16 + cx: 0 .. 207
        add     a, l
        ld      l, a
        ld      a, (hl)
        ret     nc
        inc     h
        ld      a, (hl)
        ret
aa_v0:
        ld      a, c
        sub     16
        add     a, l                    ; map_attr + cx - 16 (carry: no borrow)
        ld      l, a
        ld      a, (hl)
        ret     c
        dec     h
        ld      a, (hl)
        ret
aa_hl:
        ld      a, l
aa_h:                                   ; H: A = cy, C = cx; rows as in flick screen
        cp      13
        jr      nc, aa_none
        or      a
        jr      z, aa_h0
        dec     a
aa_h0:
        add     a, a
        add     a, a
        add     a, a
        add     a, a                    ; row * 16
        ld      l, a
        ld      a, c
        cp      16
        jr      nc, aa_seam
        or      l                       ; row * 16 + cx: 0 .. 207
        ld      hl, (_map_attr)
aa_read:
        add     a, l
        ld      l, a
        ld      a, (hl)
        ret     nc
        inc     h
        ld      a, (hl)
        ret
aa_seam:
        sub     16
        or      l
        ld      hl, (_p_seam)
        inc     h
        dec     h
        jr      nz, aa_read
        ld      a, 8                    ; no room there: a wall
        ret
aa_none:
        xor     a
        ret
        ELSE
; A = cy (0..12), C = cx  ->  A = map_attr [cx | ((cy ? cy - 1 : 0) << 4)]
; destroys HL
        defc    ATTR_ROWS = 13
attr_at:
        or      a
        jr      z, aa_0
        dec     a
aa_0:
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        or      c
        ld      l, a
        ld      h, 0
        push    de
        ld      de, _map_attr
        add     hl, de
        pop     de
        ld      a, (hl)
        ret
        ENDIF

; void cm_two_points (void): at1, at2 from (cx1, cy1), (cx2, cy2)
_cm_two_points:
        ld      a, (_cy1)
        cp      ATTR_ROWS
        jp      nc, ctp_out
        ld      b, a
        ld      a, (_cy2)
        cp      ATTR_ROWS
        jp      nc, ctp_out
        IFDEF   MAP_SCROLL
        ld      c, a                    ; B = cy1, C = cy2
        ld      a, (_sec_axis)
        or      a
        jr      nz, ctp_h
        ; Vertical section, both points inline: at = map_attr [cx + ((cy - 1) << 4)]
        ; (the row above the room is cy 0: map_attr - 16 + cx)
        ld      de, (_map_attr)
        ld      hl, -16
        add     hl, de
        ex      de, hl                  ; DE = map_attr - 16
        ld      a, b
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        ld      hl, _cx1
        or      (hl)                    ; cy * 16 + cx: 0 .. 223
        ld      l, a
        ld      h, 0
        add     hl, de
        ld      a, (hl)
        ld      (_at1), a
        ld      a, c
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        ld      hl, _cx2
        or      (hl)
        ld      l, a
        ld      h, 0
        add     hl, de
        ld      a, (hl)
        ld      (_at2), a
        ret
ctp_h:
        ; Horizontal section, both points inline (attr_at, aa_h)
        ld      a, b                    ; point 1
        cp      13
        jr      nc, ctp_h1z
        sub     1
        adc     a, 0                    ; cy ? cy - 1 : 0
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        ld      l, a
        ld      a, (_cx1)
        cp      16
        jr      nc, ctp_h1s
        or      l                       ; row * 16 + cx
        ld      hl, (_map_attr)
ctp_h1r:
        add     a, l
        ld      l, a
        jr      nc, ctp_h1n
        inc     h
ctp_h1n:
        ld      a, (hl)
ctp_h1w:
        ld      (_at1), a
        ld      a, c                    ; point 2
        cp      13
        jr      nc, ctp_h2z
        sub     1
        adc     a, 0                    ; cy ? cy - 1 : 0
        add     a, a
        add     a, a
        add     a, a
        add     a, a
        ld      l, a
        ld      a, (_cx2)
        cp      16
        jr      nc, ctp_h2s
        or      l                       ; row * 16 + cx
        ld      hl, (_map_attr)
ctp_h2r:
        add     a, l
        ld      l, a
        jr      nc, ctp_h2n
        inc     h
ctp_h2n:
        ld      a, (hl)
ctp_h2w:
        ld      (_at2), a
        ret
ctp_h1z:
        xor     a
        jr      ctp_h1w
ctp_h2z:
        xor     a
        jr      ctp_h2w
ctp_h1s:
        sub     16                      ; the room on the right (p_seam)
        or      l
        ld      hl, (_p_seam)
        inc     h
        dec     h
        jr      nz, ctp_h1r
        ld      a, 8
        jr      ctp_h1w
ctp_h2s:
        sub     16
        or      l
        ld      hl, (_p_seam)
        inc     h
        dec     h
        jr      nz, ctp_h2r
        ld      a, 8
        jr      ctp_h2w
        ELSE
        ld      a, (_cx1)
        ld      c, a
        ld      a, b
        call    attr_at
        ld      (_at1), a
        ld      a, (_cx2)
        ld      c, a
        ld      a, (_cy2)
        call    attr_at
        ld      (_at2), a
        ret
        ENDIF
ctp_out:
        xor     a
        ld      (_at1), a
        ld      (_at2), a
        ret

; void cm_three_points (void): vertical column at cx1:
;   cy1 = (pry - VSTRETCH_BG) >> 4, cy2 = pry >> 4, cy3 = (pry + 15) >> 4
;   at_n = map_attr [...] only if cy_n <= 12 (else left unchanged, as in C)
_cm_three_points:
        ld      a, (_cx1)
        ld      c, a
        ld      a, (_pry)
        ld      l, a
        ld      h, 0
        ld      de, -PLAYER_COLLISION_VSTRETCH_BG
        add     hl, de                  ; int arithmetic, as in C
        call    hl_shr4_to_a            ; A = (unsigned char) (HL >> 4)
        ld      (_cy1), a
        cp      ATTR_ROWS
        jr      nc, c3_2
        call    attr_at
        ld      (_at1), a
c3_2:
        ld      a, (_pry)
        rrca
        rrca
        rrca
        rrca
        and     $0f
        ld      (_cy2), a
        cp      ATTR_ROWS
        jr      nc, c3_3
        call    attr_at
        ld      (_at2), a
c3_3:
        ld      a, (_pry)
        ld      l, a
        ld      h, 0
        ld      de, 15
        add     hl, de
        call    hl_shr4_to_a
        ld      (_cy3), a
        cp      ATTR_ROWS
        ret     nc
        call    attr_at
        ld      (_at3), a
        ret

hl_shr4_to_a:                           ; arithmetic shift right 4, low byte to A
        sra     h
        rr      l
        sra     h
        rr      l
        sra     h
        rr      l
        sra     h
        rr      l
        ld      a, l
        ret

; unsigned char collide (void)  - player box vs current enemy (_en_x, _en_y)
;   prx + 3 >= _en_x && prx <= _en_x + 11 &&
;   pry + 13 + ENEMS_FG >= _en_y && pry <= _en_y + 13 + PLAYER_FG
; C evaluates these as ints; here a carry out of an 8-bit add means ">= 256"
; (true) and a borrow out of a subtract means "negative" (false). ~110 cycles.
        defc    COL_K1 = 13 + ENEMS_COLLISION_VSTRETCH_FG
        defc    COL_K2 = 13 + PLAYER_COLLISION_VSTRETCH_FG
_collide:
        ld      hl, __en_x
        ld      a, (_prx)               ; 1. prx + 3 >= en_x
        add     a, 3
        jr      c, col_1
        cp      (hl)
        jr      c, col_no
col_1:
        ld      a, (hl)                 ; 2. en_x + 11 >= prx
        add     a, 11
        jr      c, col_2
        ld      hl, _prx
        cp      (hl)
        jr      c, col_no
col_2:
        ld      hl, __en_y
        ld      a, (_pry)               ; 3. pry + K1 >= en_y
        IF      COL_K1 >= 0
        add     a, COL_K1
        jr      c, col_3
        ELSE
        sub     -COL_K1
        jr      c, col_no               ; negative: false
        ENDIF
        cp      (hl)
        jr      c, col_no
col_3:
        ld      a, (hl)                 ; 4. en_y + K2 >= pry
        IF      COL_K2 >= 0
        add     a, COL_K2
        jr      c, col_yes
        ELSE
        sub     -COL_K2
        jr      c, col_no
        ENDIF
        ld      hl, _pry
        cp      (hl)
        jr      c, col_no
col_yes:
        ld      hl, 1
        ret
col_no:
        ld      hl, 0
        ret

; unsigned char collide_in (int x0, int y0, int x1, int y1) __z88dk_callee
;   x0 >= x1 && x0 <= x1 + 15 && y0 >= y1 && y0 <= y1 + 15   (signed int compares)
_collide_in:
        pop     af                      ; return address
        pop     de                      ; y1
        pop     bc                      ; x1
        pop     hl                      ; y0
        ld      (ci_y0), hl
        pop     hl                      ; x0
        push    af
        call    in_range16              ; x0 in [x1, x1 + 15] ?
        jr      c, cin_no
        ld      hl, (ci_y0)
        ld      b, d
        ld      c, e
        call    in_range16              ; y0 in [y1, y1 + 15] ?
        jr      c, cin_no
        ld      hl, 1
        ret
cin_no:
        ld      hl, 0
        ret

; signed HL in [BC, BC + 15] ?  carry clear = yes.  preserves DE, HL
in_range16:
        push    hl
        or      a
        sbc     hl, bc                  ; HL = v - lo (signed)
        jp      pe, ir_ovf              ; overflow: out of range for game values
        bit     7, h
        jr      nz, ir_no               ; v < lo
        ld      a, h
        or      a
        jr      nz, ir_no               ; v - lo >= 256
        ld      a, l
        cp      16                      ; carry if v - lo < 16
        ccf
        pop     hl
        ret
ir_ovf:
ir_no:
        pop     hl
        scf
        ret

; signed int saturate (signed int v, signed int max) __z88dk_callee
;   v >= 0 ? (v > max ? max : v) : (v < -max ? -max : v)
_saturate:
        pop     af
        pop     de                      ; max
        pop     hl                      ; v
        push    af
        bit     7, h
        jr      nz, sat_neg
        ; v >= 0: return min (v, max)
        push    hl
        or      a
        sbc     hl, de                  ; v - max
        pop     hl
        ret     m                       ; v < max (no overflow for game values)
        ret     z
        ex      de, hl
        ret
sat_neg:
        ; v < 0: return v < -max ? -max : v
        push    hl
        or      a
        adc     hl, de                  ; v + max (ADC sets S, ADD HL does not)
        pop     hl
        ret     p                       ; v + max >= 0 -> v >= -max
        ld      hl, 0
        or      a
        sbc     hl, de                  ; -max
        ret

; signed int add_sign (signed int sign, signed int value) __z88dk_callee
;   sign == 0 ? 0 : sign < 0 ? -value : value
_add_sign:
        pop     af
        pop     de                      ; value
        pop     hl                      ; sign
        push    af
        ld      a, h
        or      l
        ret     z                       ; HL = 0
        bit     7, h
        ex      de, hl
        ret     z
        ex      de, hl
        ld      hl, 0
        or      a
        sbc     hl, de
        ret

        SECTION bss_user
ci_y0:  defw    0

        SECTION code_user
; ---------------------------------------------------------------------------
; unsigned char chr_read (void): CHR_READ (chrrom_sms.h). The byte at gp_chr
; in bank chr_bank, gp_chr + 1; the bank in slot 2 is mapped back after, so
; code in a code bank can use it. ~110 cycles.
_chr_read:
        ld      a, (_hal_slot2)
        ld      c, a
        ld      a, (_chr_bank)
        ld      (_hal_slot2), a         ; (the frame interrupt maps _hal_slot2)
        ld      ($ffff), a
        ld      hl, (_gp_chr)
        ld      e, (hl)
        inc     hl
        ld      (_gp_chr), hl
        ld      a, c
        ld      (_hal_slot2), a
        ld      ($ffff), a
        ld      l, e
        ld      h, 0
        ret

        SECTION bss_user
_chr_bank:      defb    0               ; the bank of gp_chr (CHR_BANK, chrrom_sms.h)
