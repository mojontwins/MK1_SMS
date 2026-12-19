# apor2sms

Reads Aportador projects (`.apor`: map, enemies, hotspots and tile behaviours in one file) for the MK1_SMS build.

- `apor2sms.cpp`: the converter, adapted from `apor2mk1` (Churrera).
- `project`, `json`, `base64`: Aportador's own project code, unchanged (MK1v3.100 `src/utils/aportador/src`, commit 4ca4247), so it reads exactly what Aportador writes.

`tools/build_tools` builds it with g++ (no FLTK, no other dependencies). Run it without arguments for the options.
