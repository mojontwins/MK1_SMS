; ============================================================================
; fast_clear_vram.asm - replacement for z88dk classic's clear_vram (sms target)
; The classic version writes 64 KB instead of 16 KB (~45 frames at boot, see
; upstream/z88dk_issue_sms_clear_vram.md). The stock crt0 calls clear_vram with
; the display off, so back-to-back OUTs are safe: ~210k cycles (3.5 frames).
; Linked from neslib_sms.lib ahead of sms_clib, so the stock crt0 picks this one.
; ============================================================================
        SECTION code_user
        PUBLIC  clear_vram, _clear_vram
clear_vram:
_clear_vram:
        di
        xor     a
        out     ($bf), a
        ld      a, $40
        out     ($bf), a
        ld      c, $be
        xor     a
        ld      d, 4
fcv_outer:
        ld      b, a
fcv_inner:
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
        djnz    fcv_inner
        dec     d
        jr      nz, fcv_outer
        ret                             ; the stock crt0 re-enables interrupts itself
