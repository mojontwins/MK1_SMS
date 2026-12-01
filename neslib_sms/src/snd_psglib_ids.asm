; =============================================================================
; snd_psglib_ids.asm - neslib_sms PSGlib adapter, resource-id entry points:
;   void music_play(unsigned char id) __z88dk_fastcall
;   void sfx_play(unsigned char id, unsigned char channel) __z88dk_callee
;        channel 0..3 -> PSGlib mask via sfx_masks
; Uses res_lib's lib_locate (A = id -> A = bank, HL = address; keeps BC, DE).
; (music_stop / music_pause are in snd_psglib.asm.)
; =============================================================================
        SECTION code_user

        EXTERN  lib_locate
        EXTERN  snd_music_start_asm, snd_sfx_start_asm

        PUBLIC  _music_play, _sfx_play

_music_play:
        ld      a, l
        call    lib_locate              ; A = bank, HL = data
        jp      snd_music_start_asm

; sccz80 callee, left to right: id pushed first, channel second
_sfx_play:
        pop     bc                      ; return
        pop     de                      ; E = channel
        pop     hl                      ; L = id
        push    bc
        ld      a, e
        and     3
        ld      e, a
        ld      d, 0
        push    hl
        ld      hl, sfx_masks
        add     hl, de
        ld      e, (hl)                 ; E = PSGlib channel mask
        pop     hl
        ld      a, l
        call    lib_locate              ; keeps DE
        jp      snd_sfx_start_asm       ; A = bank, HL = data, E = mask

        SECTION rodata_user
sfx_masks:
        defb    $02, $01, $03, $02      ; 0: noise, 1: ch2, 2: ch2+noise, 3: noise
