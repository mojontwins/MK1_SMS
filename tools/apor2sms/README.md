# apor2sms

Reads Aportador projects (`.apor`: map, enemies, hotspots and tile behaviours in one file) for the MK1_SMS build.

- `apor2sms.cpp`: the converter, adapted from `apor2mk1` (Churrera).
- `project`, `json` and `base64` come from `../aportador/src`, so it reads exactly what Aportador writes, shared maps (`map_from`) included.

`tools/build_tools` builds it with g++ (no FLTK, no other dependencies). Run it without arguments for the options.
