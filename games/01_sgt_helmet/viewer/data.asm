        SECTION rodata_user
        PUBLIC  _bg_tiles, _spr_tiles, _level0_map, _level1_map
        PUBLIC  lib_index, lib_sizes
_bg_tiles:      BINARY  "../dev/assets/bg_tiles.bin"
_spr_tiles:     BINARY  "../dev/assets/spr_tiles.bin"
_level0_map:    BINARY  "../map/level0.map"
_level1_map:    BINARY  "../map/level1.map"
; no librarian resources in the viewer
lib_index:
lib_sizes:
        defb    0
