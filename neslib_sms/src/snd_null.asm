; ============================================================================
; snd_null.asm - neslib_sms sound adapter: no sound. Same API as snd_psglib,
; every call does nothing. Link with: -lneslib_sms_nosound -lneslib_sms
; Template for other drivers (Banjo, own driver): implement these 5 symbols.
; ============================================================================
        SECTION code_user
        PUBLIC  hal_snd_frame
        PUBLIC  _music_play, _music_stop, _music_pause, _sfx_play

hal_snd_frame:                          ; called every vblank (BC/DE/HL saved by the HAL)
_music_play:                            ; fastcall L = resource id
_music_stop:
_music_pause:                           ; fastcall L = 1 pause / 0 resume
        ret
_sfx_play:                              ; callee (id, channel): drop 2 arguments
        pop     hl
        pop     bc
        pop     bc
        jp      (hl)
