; Hand-written resource table (what agnes_lib generates automatically).
; One 4-byte entry per id: bank, address (LE), 0. Bank is ignored for data in
; the fixed 32 KB, as here.
        SECTION rodata_user
        PUBLIC  lib_index, lib_sizes, _music
lib_index:
        defb    2
        defw    _music
        defb    0
lib_sizes:
        defw    311
_music:
        BINARY  "test_tune.psg"
