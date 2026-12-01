; pad_tables.inc - generated. SMS pad (6 bits, active high) -> neslib PAD_* byte
; default: PAD_A = button 2 (right), PAD_B = button 1 (left), like the NES layout.
; assemble with -Ca-DHAL_SWAP_AB (zcc) to make PAD_A = button 1.
    SECTION rodata_user
hal_pad_tab:
IFDEF HAL_SWAP_AB
    defb $00,$10,$20,$30,$40,$50,$60,$70,$80,$90,$a0,$b0,$c0,$d0,$e0,$f0
    defb $01,$11,$21,$31,$41,$51,$61,$71,$81,$91,$a1,$b1,$c1,$d1,$e1,$f1
    defb $02,$12,$22,$32,$42,$52,$62,$72,$82,$92,$a2,$b2,$c2,$d2,$e2,$f2
    defb $03,$13,$23,$33,$43,$53,$63,$73,$83,$93,$a3,$b3,$c3,$d3,$e3,$f3
ELSE
    defb $00,$10,$20,$30,$40,$50,$60,$70,$80,$90,$a0,$b0,$c0,$d0,$e0,$f0
    defb $02,$12,$22,$32,$42,$52,$62,$72,$82,$92,$a2,$b2,$c2,$d2,$e2,$f2
    defb $01,$11,$21,$31,$41,$51,$61,$71,$81,$91,$a1,$b1,$c1,$d1,$e1,$f1
    defb $03,$13,$23,$33,$43,$53,$63,$73,$83,$93,$a3,$b3,$c3,$d3,$e3,$f3
ENDIF
