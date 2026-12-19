# TODO

## To test on Windows
Written on Linux; nobody has run these on Windows yet. **First, patch `sccz80`** with `toolchain\build_z88dk_windows.bat` (it has not been applied on the Windows machine yet): an unpatched compiler builds the ROMs, but they misbehave, and that would look like a `.bat` problem.
- `toolchain\build_z88dk_windows.bat` itself.
- `tools\build_tools.bat` (now needs g++ for `apor2sms`).
- `src\dev\build.bat`, also with `scroll` and `-DTEST_SCR_INI=n`.
- The `build.bat` changes the tutorial asks for (chapters 8, 11, 12, 13, 14 and 15 of `docs/es` and `docs/en`, same lines in both). `build.sh` was tested with every one of them; `build.bat` was not.
- `tools\build_tools.bat` again if you already had the tools: `agnes_lib` and `smsgfx` changed, and `pencompiler` is new.
- `tools\aportador\aportador.exe` with `src\map\level0.apor`, and `tools\aportador\build.bat`.
- `src\legacy\ponedor.bat` (Ponedor opening the template's `.ene`).

## Speed
- **`oam_meta_spr`:** ~900 cycles per 16×16 enemy. Add a fixed 2×2 fast path.
- **`player_move` → asm:** ~10 % of a frame.
- **`bullets_move`:** now asm (3.9 % of a frame with bullets flying). What is left is mostly `scr_y`, `oam_spr` and the room context calls.
- **Other configurations:** `ENEMS_MOVE_ASM` covers Helmet's configuration only (top-down; linear, fanty and pursuer enemies). Other configurations stop with `#error` and use the C version. The platformers (Jet Paco, Cheril, Espitene) need platforms and step-over enemies added first. Cheril in flick screen doesn't need it (half of each frame is idle); the side scroller will.
- **Enemy copies:** now one `ldir` each way (~1,130 cycles per enemy). The rest would only go if the asm movers worked on the slot record directly and copied around the C hooks; not worth it while `enems_custom` runs for every enemy.

## Scroller
- **Level design:** review the enemy placements now that two rooms are on screen.

## Maps
- **Aportador:** the `_ghosts` projects hold a copy of maps A and B. After editing A or B, re-import the `.map` into its `_ghosts` project (HOWTO §2). Aportador can now share the map between projects (`map_from`): use that instead.

## Tools and upstream
- **Aportador:** `tools/aportador` is a copy (`UPSTREAM_COMMIT`); update it when it changes upstream. A repository of its own would let every engine share it as a submodule.
- **sccz80 bugs:** file both upstream: `char` promotion (FINDINGS §10) and a comparison used as an array index (§17).
- **A/B test coverage:** `ab_test.py` doesn't exercise the boulder push yet.

## Games
- **Helmet:** play every mission to the end, in both builds.
- **Art:** replace the placeholder art when it's ready; the free tiles (22–29, 42–47) can now be painted in the maps.
- **Cheril:** play it through (objects, propellers, resonators, the level ends); replace the placeholder art; side scrolling with sections.
- **Next games:** Jet Paco, Espitene. Their SFX convert from their `sounds.s` (`tools/ftsfx2vgm`), like Cheril's.

## Space
- **Fixed banks:** Cheril leaves 11.3 KB free in flick screen, with its set-up code in bank 2 (FINDINGS §24). More can go there (the player and enemy initialisation, the `my/` set-up hooks).
- **Data banks:** Cheril leaves 510 bytes. Next candidates: compress the tile sets (each is loaded once per level), share the font with the pictures (2 KB), or a 256 KB ROM.
- **Sprites:** level 5's sprite set takes 249 of 256 tiles.
