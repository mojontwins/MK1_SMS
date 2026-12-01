# TODO

## Speed
- **Enemy copies:** the copies between the slot arrays and the `_en_*` variables are now the biggest part of `enems_move`: ~1,550 cycles per enemy, both ways. Make the asm movers work on the arrays directly (IX = slot), and copy only around calls to the C hooks.
- **`oam_meta_spr`:** ~900 cycles per 16×16 enemy. Add a fixed 2×2 fast path.
- **`player_move` → asm:** ~10 % of a frame.
- **Other configurations:** `ENEMS_MOVE_ASM` covers Helmet's configuration only (top-down; linear, fanty and pursuer enemies). Other configurations stop with `#error` and use the C version. The platformers (Jet Paco, Cheril, Espitene) need platforms and step-over enemies added first.

## Scroller
- **Items:** only the player's room shows its item.
- **Bullets:** they stop at the room boundary. Enemies in the other room can't be shot, and they don't shoot.
- **Text bar:** it can sit up to 7 px above the bottom of the screen.
- **Level design:** review the enemy placements now that two rooms are on screen.

## Maps
- **More tiles per map:** RLE44 allows 16 tiles. Decide between RLE53 (32 tiles) and a new format for all 48.
- **Aportador:** the `_ghosts` projects hold a copy of maps A and B, which goes stale when A or B is edited. Their map export goes to `scratch/` and the build doesn't use it. Fix: a `--import-map` CLI option plus a sync step, or enemy-only projects.

## Tools and upstream
- **sccz80 bugs:** file both upstream: `char` promotion (FINDINGS §10) and a comparison used as an array index (§17).
- **A/B test coverage:** `ab_test.py` doesn't exercise the boulder push yet.

## Games
- **Helmet:** play every mission to the end, in both builds.
- **Art:** replace the placeholder art when it's ready.
- **Next games:** Jet Paco, Cheril, Espitene. Jet Paco and Espitene need their FamiTracker SFX files.
