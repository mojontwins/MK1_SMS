; ============================================================================
; crt0_agnes.asm - minimal startup for AGNES on Sega Master System
; z88dk-z80asm syntax. Used with:  zcc +sms -crt0=crt0_agnes.asm ...
;
; Target: standard Sega-mapper cartridge, 128 KB (1 Mbit):
;   bank 0  -> slot 0 (0000-3FFF)  fixed: vectors, crt, HAL, engine
;   bank 1  -> slot 1 (4000-7FFF)  fixed: engine, fixed data
;   bank 2-7-> slot 2 (8000-BFFF)  switched: data/gfx/music, managed by the
;                                  AGNES librarian (agnes_lib.bas), not by the linker
;
; What it does, and nothing else:
;   0000  di / im 1 / sp / jp to init
;   0038  IRQ  -> jp _hal_irq          (HAL owns status read, register saving, ei/reti)
;   0066  NMI  -> jp hal_nmi           (Pause button, latched by neslib_sms)
;   init: mapper regs, VDP regs (display off), clear all RAM, copy DATA,
;         clear VRAM fast, call _main
;
; Removed with respect to z88dk's classic sms_crt0: interrupt dispatcher
; chains (raster_procs/pause_procs), _timer, SMSlib hooks, RST helpers,
; stdio/atexit/exit machinery, Game Gear paths, banked_call trampolines,
; console defaults. ~140 bytes of code.
; ============================================================================

    MODULE  crt0_agnes

    defc    crt0 = 1
    INCLUDE "zcc_opt.def"

    EXTERN  _main
    EXTERN  _hal_irq                ; provided by neslib_sms (hal_core.asm)
    EXTERN  hal_nmi

    PUBLIC  __Exit
    PUBLIC  l_dcal
    PUBLIC  __IO_SN76489_PORT           ; PSGlib writes the PSG through this
    PUBLIC  __IO_VDP_DATA, __IO_VDP_COMMAND, __IO_VDP_STATUS
    defc    __IO_SN76489_PORT = $7f
    defc    __IO_VDP_DATA     = $be
    defc    __IO_VDP_COMMAND  = $bf
    defc    __IO_VDP_STATUS   = $bf

    ; -- settings consumed by z88dk's standard crt includes --
    defc    CRT_ORG_CODE        = 0
    defc    TAR__register_sp    = $dff0
    defc    TAR__clib_exit_stack_size = 0
    defc    __CPU_CLOCK         = 3579545
    defc    CRT_INITIALIZE_BSS  = 0         ; we clear all RAM ourselves
    defc    CLIB_EXIT_STACK_SIZE = 0
    INCLUDE "crt/classic/crt_rules.inc"

    defc    RAM_START  = $c000
    defc    RAM_CLEAR  = $dff0 - $c000       ; stack top and mapper mirrors excluded

    defc    VDP_DATA   = $be
    defc    VDP_CTRL   = $bf

    org     CRT_ORG_CODE

; ---------------------------------------------------------------------------
; 0000: reset
; ---------------------------------------------------------------------------
    di
    im      1
    ld      sp, $dff0
    jp      init

    defs    $0038 - ASMPC
; ---------------------------------------------------------------------------
; 0038: maskable interrupt (VDP frame / line). 10 cycles of overhead.
; ---------------------------------------------------------------------------
    jp      _hal_irq

    defs    $0066 - ASMPC
; ---------------------------------------------------------------------------
; 0066: NMI = Pause button -> neslib_sms (latches PAD_START)
; ---------------------------------------------------------------------------
    jp      hal_nmi

; ---------------------------------------------------------------------------
init:
    ; Sega mapper: control off, banks 0/1/2 in slots 0/1/2
    xor     a
    ld      ($fffc), a
    ld      ($fffd), a
    inc     a
    ld      ($fffe), a
    inc     a
    ld      ($ffff), a

    ; VDP registers (display off, mode 4, 192 lines)
    ld      hl, vdp_regs
    ld      bc, (vdp_regs_end - vdp_regs) * 256 + VDP_CTRL
    otir

    ; clear RAM $C000-$DFEF (BSS + everything; DATA is copied over it next)
    ld      hl, RAM_START
    ld      de, RAM_START + 1
    ld      bc, RAM_CLEAR - 1
    ld      (hl), l                 ; L = 0
    ldir

    ; copy initialised data (ROM model). Skip when empty: LDIR with BC=0 = 64 KB.
    EXTERN  __ROMABLE_END_tail
    EXTERN  __DATA_head
    EXTERN  __DATA_END_tail
    ld      bc, __DATA_END_tail - __DATA_head
    ld      a, b
    or      c
    jr      z, no_data
    ld      hl, __ROMABLE_END_tail
    ld      de, __DATA_head
    ldir
no_data:

    ; clear VRAM: display is off, so back-to-back OUTs are safe.
    ; 16 x OUT (C),A per DJNZ, 4 x 256 x 16 = 16384 bytes, ~210k cycles.
    xor     a
    out     (VDP_CTRL), a
    ld      a, $40
    out     (VDP_CTRL), a
    ld      c, VDP_DATA
    xor     a
    ld      d, 4
cv_outer:
    ld      b, a                    ; B = 0 -> 256 iterations
cv_inner:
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
    out     (c), a
    djnz    cv_inner
    dec     d
    jr      nz, cv_outer

    ; silence the PSG (4 channels, max attenuation)
    ld      a, $9f
    out     ($7f), a
    ld      a, $bf
    out     ($7f), a
    ld      a, $df
    out     ($7f), a
    ld      a, $ff
    out     ($7f), a

    ; interrupts stay disabled: the HAL enables them once its state is ready
    call    _main
__Exit:
    di
    halt
    jr      __Exit

l_dcal:                             ; used by sccz80 for calls through pointers
    jp      (hl)

vdp_regs:
    defb    $06, $80                ; reg0: mode 4, 192 lines, no line IRQ, no col blank
    defb    $80, $81                ; reg1: display OFF, frame IRQ off, 8x8 sprites
    defb    $ff, $82                ; reg2: name table at $3800
    defb    $ff, $83
    defb    $ff, $84
    defb    $ff, $85                ; reg5: SAT at $3F00
    defb    $ff, $86                ; reg6: sprite patterns at $2000 (tiles 256-511)
    defb    $00, $87                ; reg7: backdrop = sprite palette entry 0
    defb    $00, $88                ; reg8: H scroll
    defb    $00, $89                ; reg9: V scroll
    defb    $ff, $8a                ; reg10: line counter off
vdp_regs_end:

; ---------------------------------------------------------------------------
; Standard z88dk section layout (code_*, rodata_*, data_*, bss_*), so that
; sccz80 output and z88dk libraries (PSGlib, l_* runtime) link unchanged.
; C variables start at $C100; $C000-$C0FF is the HAL sprite table shadow.
; ---------------------------------------------------------------------------
    defc    __crt_org_bss = RAM_START + $100   ; $C000-$C0FF: HAL SAT shadow page (page-aligned)
    defc    __crt_model   = 1
    INCLUDE "crt/classic/crt_section.inc"

; ---------------------------------------------------------------------------
; Code banks: SECTION BANK_NN is ROM bank NN, seen at $8000 (slot 2). Code
; goes there with "#pragma codeseg BANK_NN" (agnes/engine/banked.h) and is
; called through banked_call (neslib_sms src/banked.asm). appmake writes
; the bank after the fixed 32 KB; agnes_lib rom puts the data banks with it.
; ---------------------------------------------------------------------------
    SECTION BANK_02
    org     $020000 + $8000
    SECTION BANK_03
    org     $030000 + $8000
    SECTION BANK_04
    org     $040000 + $8000
    SECTION BANK_05
    org     $050000 + $8000
    SECTION BANK_06
    org     $060000 + $8000
    SECTION BANK_07
    org     $070000 + $8000
