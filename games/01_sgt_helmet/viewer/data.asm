        SECTION rodata_user
        PUBLIC  _bg_tiles, _spr_tiles, _map0_map, _map1_map, _map2_map
        PUBLIC  lib_index, lib_sizes
_bg_tiles:      BINARY  "../dev/assets/bg_tiles.bin"
_spr_tiles:     BINARY  "../dev/assets/spr_tiles.bin"
_map0_map:      BINARY  "../map_def/map0.map"
_map1_map:      BINARY  "../map_def/map1.map"
_map2_map:      BINARY  "../map_def/map2.map"
; no librarian resources in the viewer
lib_index:
lib_sizes:
        defb    0
