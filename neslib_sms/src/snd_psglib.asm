; =============================================================================
; snd_psglib.asm - neslib_sms sound adapter: PSGlib (sverx, as shipped in z88dk)
; with PAL/NTSC rate compensation. Link with: -lneslib_sms_psglib -lneslib_sms
; =============================================================================
;
; Music and SFX data are PSGlib streams preceded by ONE rate byte (50 or 60),
; as written by tools/vgm2psg (default output). The rate byte says at what
; frame rate the stream was authored; the adapter plays it at that rate on any
; machine:
;
;   every vblank:  acc += stream_rate
;                  while acc >= display_rate: acc -= display_rate; play one frame
;
; Rates are the real console vblank rates in 1/100 Hz: a "60" stream advances
; once per NTSC vblank (59.92 Hz), a "50" stream once per PAL vblank (49.70 Hz),
; so a tune has the same tempo on both machines. The display rate is measured
; (V-counter timing) by snd_init(), or automatically at the first music/SFX
; start if the game didn't call it.
;
; Adapter interface (same 5 symbols as snd_null.asm):
;   hal_snd_frame                  called by the HAL every vblank
;   music_play(id)    fastcall     resource ids, through res_lib's lib_locate
;   music_stop()                   (those live in snd_psglib_ids.asm)
;   music_pause(p)    fastcall
;   sfx_play(id, channel) callee   channel 0..3 -> sfx_masks
; Extra (snd_psglib.h): snd_init, snd_frame, snd_music_start(bank, ptr),
;   snd_music_stop, snd_music_pause, snd_sfx_start(bank, ptr, mask),
;   snd_sfx_stop, snd_display_hz, snd_music_hz, snd_sfx_hz, snd_music_frames.
;
; Banking: the stream may live in any ROM bank paged into slot 2 ($8000-$BFFF).
; The adapter pages the music/SFX bank in around PSGlib calls and restores
; whatever was paged before (read back from the $FFFF RAM mirror).
; =============================================================================

        SECTION code_user

        defc MAPPER2 = $ffff            ; slot 2 bank register (RAM mirror readable)
        defc VCOUNT  = $7e
        ; real vblank rates in 1/100 Hz: 3579545/(228*262), 3546893/(228*313)
        defc RATE_NTSC = 5992           ; 59.92 Hz
        defc RATE_PAL  = 4970           ; 49.70 Hz

        EXTERN asm_PSGlib_Play, asm_PSGlib_Stop, asm_PSGlib_Frame
        EXTERN asm_PSGlib_SFXPlay, asm_PSGlib_SFXStop, asm_PSGlib_SFXFrame
        EXTERN asm_PSGlib_SilenceChannels, asm_PSGlib_RestoreVolumes
        EXTERN __PSGlib_SFXStatus

        PUBLIC _snd_init, _snd_frame, hal_snd_frame
        PUBLIC _snd_music_start, _snd_music_stop, _snd_music_pause
        PUBLIC _snd_sfx_start, _snd_sfx_stop
        PUBLIC snd_music_start_asm, snd_sfx_start_asm
        PUBLIC _snd_display_hz, _snd_music_hz, _snd_sfx_hz
        PUBLIC _snd_music_frames
        PUBLIC _music_stop, _music_pause

; -----------------------------------------------------------------------------
; snd_init: measure the display rate. Counts 33-cycle loop iterations during
; one frame: NTSC 59736/33 = ~1810, PAL 71364/33 = ~2162. Threshold 1986.
; Interrupts are held off during the measurement (~1 frame) and restored.
; -----------------------------------------------------------------------------
_snd_init:
        ld   a,i                        ; P/V = IFF2
        push af
        di
si_w0:  in   a,(VCOUNT)                 ; sync: wait for line 0...
        or   a
        jr   nz,si_w0
si_w1:  in   a,(VCOUNT)                 ; ...and for it to end
        or   a
        jr   z,si_w1
        ld   de,0
si_cnt: inc  de                         ;  6
        in   a,(VCOUNT)                 ; 11
        or   a                          ;  4
        jr   nz,si_cnt                  ; 12  = 33 cycles
        ld   hl,-1986
        add  hl,de                      ; carry if DE >= 1986 -> PAL
        ld   a,60
        ld   hl,RATE_NTSC
        jr   nc,si_set
        ld   a,50
        ld   hl,RATE_PAL
si_set: ld   (_snd_display_hz),a
        ld   (snd_disp_rate),hl
        xor  a
        ld   (snd_music_on),a
        ld   (snd_sfx_on),a
        pop  af
        ret  po                         ; interrupts were disabled
        ei
        ret

; snd_ensure_init: measure the display rate on first use. Preserves A, DE, HL.
snd_ensure_init:
        push af
        ld   a,(_snd_display_hz)
        or   a
        jr   nz,sei_done
        push de
        push hl
        call _snd_init
        pop  hl
        pop  de
sei_done:
        pop  af
        ret

; -----------------------------------------------------------------------------
; snd_frame: once per vblank (from the frame IRQ handler or the main loop)
; -----------------------------------------------------------------------------
_snd_frame:
hal_snd_frame:
        ld   a,(MAPPER2)
        push af

        ld   a,(snd_music_on)
        or   a
        jr   z,sf_sfx
        ld   a,(snd_music_bank)
        ld   (MAPPER2),a
        ld   hl,(snd_music_acc)
        ld   de,(snd_music_rate)
        add  hl,de
sf_mloop:
        ld   de,(snd_disp_rate)
        or   a
        sbc  hl,de
        jr   c,sf_mdone
        push hl
        call asm_PSGlib_Frame
        ld   hl,(_snd_music_frames)     ; song-frame counter (debug/sync aid)
        inc  hl
        ld   (_snd_music_frames),hl
        pop  hl
        jr   sf_mloop
sf_mdone:
        add  hl,de
        ld   (snd_music_acc),hl

sf_sfx:
        ld   a,(snd_sfx_on)
        or   a
        jr   z,sf_end
        ld   a,(__PSGlib_SFXStatus)
        or   a
        jr   nz,sf_sfxgo
        ld   (snd_sfx_on),a             ; SFX over
        jr   sf_end
sf_sfxgo:
        ld   a,(snd_sfx_bank)
        ld   (MAPPER2),a
        ld   hl,(snd_sfx_acc)
        ld   de,(snd_sfx_rate)
        add  hl,de
sf_sloop:
        ld   de,(snd_disp_rate)
        or   a
        sbc  hl,de
        jr   c,sf_sdone
        push hl
        call asm_PSGlib_SFXFrame
        pop  hl
        jr   sf_sloop
sf_sdone:
        add  hl,de
        ld   (snd_sfx_acc),hl

sf_end: pop  af
        ld   (MAPPER2),a
        ret

; -----------------------------------------------------------------------------
; read_rate: rate byte at (HL), HL++. 50 = PAL-authored, anything else = 60.
; out: A = nominal rate (50/60), BC = real rate in 1/100 Hz (4970 / 5992),
;      DE = initial accumulator = max(0, display - stream) so that the
;      first vblank already plays a frame.
; -----------------------------------------------------------------------------
read_rate:
        ld   a,(hl)
        inc  hl
        ld   bc,RATE_PAL
        cp   50
        jr   z,rr_ok
        ld   bc,RATE_NTSC
        ld   a,60
rr_ok:  push hl
        push af
        ld   hl,(snd_disp_rate)
        or   a
        sbc  hl,bc
        jr   nc,rr_pos
        ld   hl,0
rr_pos: ex   de,hl
        pop  af
        pop  hl
        ret

; -----------------------------------------------------------------------------
; void snd_music_start(unsigned char bank, const void *data) __z88dk_callee
; sccz80 pushes left to right: bank first, then data.
; -----------------------------------------------------------------------------
_snd_music_start:
        pop  bc                         ; return address
        pop  hl                         ; data
        pop  de                         ; E = bank
        push bc
        ld   a,e
snd_music_start_asm:                    ; A = bank, HL = data
        call snd_ensure_init
        ld   (snd_music_bank),a
        ld   e,a
        ld   a,(MAPPER2)
        push af
        ld   a,e
        ld   (MAPPER2),a
        xor  a
        ld   (snd_music_on),a           ; no frames while we switch songs
        call read_rate
        ld   (snd_music_acc),de
        ld   (snd_music_rate),bc
        ld   (_snd_music_hz),a
        call asm_PSGlib_Play            ; HL = PSG stream
        ld   hl,0
        ld   (_snd_music_frames),hl
        ld   a,1
        ld   (snd_music_on),a
        pop  af
        ld   (MAPPER2),a
        ret

_music_stop:
_snd_music_stop:
        xor  a
        ld   (snd_music_on),a
        jp   asm_PSGlib_Stop

; void snd_music_pause(unsigned char paused) __z88dk_fastcall
_music_pause:
_snd_music_pause:
        ld   a,l
        or   a
        jr   z,mp_resume
        xor  a
        ld   (snd_music_on),a
        jp   asm_PSGlib_SilenceChannels
mp_resume:
        ld   a,1
        ld   (snd_music_on),a
        jp   asm_PSGlib_RestoreVolumes

; -----------------------------------------------------------------------------
; void snd_sfx_start(unsigned char bank, const void *data, unsigned char chans)
; __z88dk_callee: stack = ret, chans, data, bank
; -----------------------------------------------------------------------------
_snd_sfx_start:
        pop  bc                         ; return
        pop  de                         ; E = chans
        pop  hl                         ; data
        ex   (sp),hl                    ; HL = bank, (SP) = data
        ld   a,l
        pop  hl                         ; data
        push bc
snd_sfx_start_asm:                      ; A = bank, HL = data, E = channel mask
        call snd_ensure_init
        ld   (snd_sfx_bank),a
        ld   d,a
        ld   a,(MAPPER2)
        push af
        ld   a,d
        ld   (MAPPER2),a
        xor  a
        ld   (snd_sfx_on),a
        push de
        call read_rate
        ld   (snd_sfx_acc),de
        ld   (snd_sfx_rate),bc
        ld   (_snd_sfx_hz),a
        pop  bc                         ; C = channel mask
        ex   de,hl                      ; DE = PSG stream
        call asm_PSGlib_SFXPlay
        ld   a,1
        ld   (snd_sfx_on),a
        pop  af
        ld   (MAPPER2),a
        ret

_snd_sfx_stop:
        xor  a
        ld   (snd_sfx_on),a
        jp   asm_PSGlib_SFXStop

; -----------------------------------------------------------------------------
        SECTION bss_user
_snd_display_hz:   defs 1
_snd_music_hz:     defs 1
_snd_sfx_hz:       defs 1
_snd_music_frames: defs 2
snd_music_on:      defs 1
snd_music_bank:    defs 1
snd_music_acc:     defs 2
snd_music_rate:    defs 2
snd_disp_rate:     defs 2
snd_sfx_on:        defs 1
snd_sfx_bank:      defs 1
snd_sfx_acc:       defs 2
snd_sfx_rate:      defs 2
