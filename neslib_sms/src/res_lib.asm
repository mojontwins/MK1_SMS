; ============================================================================
; res_lib.asm - neslib_sms resource access (banked data by id)
; Pure Z80. Needs the lib_index/lib_sizes tables: written by "agnes_lib pack"
; (<prefix>_index.asm) or by hand (see README). Only linked if used.
; ============================================================================
        SECTION code_user

        EXTERN  lib_index, lib_sizes
        EXTERN  _hal_slot2
        EXTERN  _vram_adr

        PUBLIC  lib_locate
        PUBLIC  _lib_map, _lib_bank, _lib_addr, _lib_size, _lib_vram, _lib_copy
        PUBLIC  _lib_unrle_vram, _bank_copy
        EXTERN  _unrle_vram

        defc    MAPPER2  = $ffff
        defc    VDP_DATA = $be

; A = id  ->  A = bank, HL = address in slot 2.  Preserves BC, DE.  (~95 cycles)
lib_locate:
        ld      l, a
        ld      h, 0
        add     hl, hl
        add     hl, hl
        push    de
        ld      de, lib_index
        add     hl, de
        ld      a, (hl)
        inc     hl
        ld      e, (hl)
        inc     hl
        ld      d, (hl)
        ex      de, hl
        pop     de
        ret

; const unsigned char *lib_map (unsigned char id) __z88dk_fastcall
; Maps the resource's bank in slot 2 (through the HAL shadow) and returns its address.
_lib_map:
        ld      a, l
        call    lib_locate
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        ret

; unsigned char lib_bank (unsigned char id) __z88dk_fastcall
_lib_bank:
        ld      a, l
        call    lib_locate
        ld      l, a
        ld      h, 0
        ret

; unsigned int lib_addr (unsigned char id) __z88dk_fastcall   (no mapping)
_lib_addr:
        ld      a, l
        jr      lib_locate

; unsigned int lib_size (unsigned char id) __z88dk_fastcall
_lib_size:
        ld      h, 0
        add     hl, hl
        ld      de, lib_sizes
        add     hl, de
        ld      a, (hl)
        inc     hl
        ld      h, (hl)
        ld      l, a
        ret

; void lib_vram (unsigned char id, unsigned int vram) __z88dk_callee
; Copies a whole resource to VRAM. Display off (or a short one in vblank).
; The bank that was in slot 2 is mapped again afterwards (so code running in
; slot 2, from a code bank, can call it).
_lib_vram:
        pop     bc
        pop     hl                      ; vram address
        call    _vram_adr
        pop     hl                      ; L = id
        push    bc
        ld      a, (_hal_slot2)
        push    af
        ld      a, l
        push    hl
        call    _lib_size_a             ; DE = size
        pop     hl
        ld      a, l
        call    lib_locate
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        ld      a, e
        or      d
        jr      z, lv_done
        dec     de
        inc     d
        inc     e
        ld      b, e
        ld      c, VDP_DATA
lv_loop:
        outi
        jr      nz, lv_loop
        dec     d
        jr      nz, lv_loop
lv_done:
        pop     af
slot2_a:                                ; map bank A back in slot 2
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        ret

; void lib_copy (unsigned char id, void *dst) __z88dk_callee   (RAM copy, LDIR)
; Maps the bank that was in slot 2 back afterwards, as lib_vram.
_lib_copy:
        pop     bc
        pop     de                      ; dst
        pop     hl                      ; L = id
        push    bc
        ld      a, (_hal_slot2)
        push    af
        push    de
        ld      a, l
        push    hl
        call    _lib_size_a
        ld      b, d
        ld      c, e                    ; BC = size
        pop     hl
        ld      a, l
        push    bc
        call    lib_locate              ; HL = src
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        pop     bc
        pop     de
        ld      a, b
        or      c
        jr      z, lc_done
        ldir
lc_done:
        pop     af
        jr      slot2_a

; void lib_unrle_vram (unsigned char id, unsigned int vram) __z88dk_callee
; unrle_vram () of a resource (RLE'd with the NES tag format), then the bank
; that was in slot 2 is mapped back.
_lib_unrle_vram:
        pop     bc
        pop     de                      ; vram
        pop     hl                      ; L = id
        push    bc
        ld      a, (_hal_slot2)
        push    af
        ld      a, l
        call    lib_locate
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        push    hl                      ; data
        push    de                      ; vram
        call    _unrle_vram             ; callee: pops both
        pop     af
        jr      slot2_a

; void bank_copy (unsigned char bank, const void *src, void *dst, unsigned int len)
; __z88dk_callee: copy len bytes from src in bank (slot 2) to dst (RAM), then
; map the bank that was in slot 2 back. For code in a code bank reading data.
_bank_copy:
        pop     hl                      ; return
        ld      (bk_ret), hl
        pop     bc                      ; len
        pop     de                      ; dst
        pop     hl                      ; src
        ex      (sp), hl                ; L = bank, src on the stack
        ld      a, (_hal_slot2)
        ld      h, a                    ; H = the bank in slot 2 now
        ld      a, l
        ex      (sp), hl                ; HL = src, old bank on the stack
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        ld      a, b
        or      c
        jr      z, bk_done
        ldir
bk_done:
        pop     af                      ; A = old bank
        ld      hl, (bk_ret)
        push    hl
        jr      slot2_a

        SECTION bss_user
bk_ret: defw    0
        SECTION code_user

; A = id -> DE = size
_lib_size_a:
        ld      l, a
        ld      h, 0
        add     hl, hl
        ld      de, lib_sizes
        add     hl, de
        ld      e, (hl)
        inc     hl
        ld      d, (hl)
        ret
