; ============================================================================
; banked.asm - neslib_sms: calls to code in switchable banks (sccz80 __banked)
; Pure Z80.
;
; sccz80 compiles a call to a function declared __banked as
;       call    banked_call
;       defq    _function               ; address (16 bits), bank, 0
; where the function's 24-bit address is $BB8xxx: bank BB, slot 2. z88dk puts
; the code of SECTION BANK_BB there (e.g. #pragma codeseg BANK_02).
;
; banked_call maps the bank in slot 2 (through the HAL shadow _hal_slot2, so
; the frame interrupt keeps it mapped), calls the function with the stack as
; a normal call (the parameters right above the return address), then maps
; the previous bank back and returns after the defq. The caller's return
; address and its bank go on a small stack of their own: banked functions can
; call other banked functions, BANKED_DEPTH deep.
;
; The function's return value (HL, and DE for longs) is kept. A banked
; function must not be __z88dk_fastcall (HL is used here).
;
; Code running from a code bank can call any fixed-bank routine, as long as
; that routine leaves the bank in slot 2 as it found it (lib_vram, lib_copy,
; lib_unrle_vram, bank_copy and the sound driver do; bankswitch and lib_map
; don't, on purpose).
; ============================================================================
        SECTION code_user

        EXTERN  _hal_slot2
        PUBLIC  banked_call

        defc    MAPPER2 = $ffff
        defc    BANKED_DEPTH = 8

banked_call:
        pop     hl                      ; HL = the defq data after the call
        ld      e, (hl)
        inc     hl
        ld      d, (hl)                 ; DE = function address (slot 2)
        inc     hl
        ld      c, (hl)                 ; C = its bank
        inc     hl
        inc     hl                      ; HL = where the caller goes on
        push    de                      ; function address
        ex      de, hl                  ; DE = caller return
        ld      hl, (bc_sp)
        ld      (hl), e
        inc     hl
        ld      (hl), d
        inc     hl
        ld      a, (_hal_slot2)
        ld      (hl), a                 ; the caller's bank
        inc     hl
        ld      (bc_sp), hl
        ld      a, c
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        pop     hl                      ; HL = function
        call    bc_jphl
        ; back: HL (and DE) hold the return value
        push    hl
        ld      hl, (bc_sp)
        dec     hl
        ld      a, (hl)                 ; the caller's bank
        dec     hl
        ld      b, (hl)
        dec     hl
        ld      c, (hl)                 ; BC = caller return
        ld      (bc_sp), hl
        ld      (_hal_slot2), a
        ld      (MAPPER2), a
        pop     hl
        push    bc
        ret
bc_jphl:
        jp      (hl)

        SECTION data_user               ; initialised (copied from ROM by crt0)
bc_sp:  defw    bc_stack

        SECTION bss_user
bc_stack:
        defs    3 * BANKED_DEPTH
