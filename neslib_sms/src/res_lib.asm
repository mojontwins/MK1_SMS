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
_lib_vram:
        pop     bc
        pop     hl                      ; vram address
        call    _vram_adr
        pop     hl                      ; L = id
        push    bc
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
        ret     z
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
        ret

; void lib_copy (unsigned char id, void *dst) __z88dk_callee   (RAM copy, LDIR)
_lib_copy:
        pop     bc
        pop     de                      ; dst
        pop     hl                      ; L = id
        push    bc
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
        ret     z
        ldir
        ret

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
