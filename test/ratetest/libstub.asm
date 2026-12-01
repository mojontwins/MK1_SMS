        SECTION code_user
        PUBLIC lib_locate
        EXTERN _tune, _sfx
; stub librarian: A = id -> A = bank, HL = address (preserves BC, DE)
lib_locate:
        ld   hl,_tune
        or   a
        jr   z,ll_b
        ld   hl,_sfx
ll_b:   ld   a,2
        ret
