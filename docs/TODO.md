# TODO

## Speed
- **`oam_meta_spr`:** ~900 cycles per 16×16 enemy. Add a fixed 2×2 fast path.
- **`player_move` → asm:** ~10 % of a frame.
- **Other configurations:** `ENEMS_MOVE_ASM` covers Helmet's configuration only (top-down; linear, fanty and pursuer enemies). Other configurations stop with `#error` and use the C version. The platformers (Jet Paco, Cheril, Espitene) need platforms and step-over enemies added first.
- **Enemy copies:** now one `ldir` each way (~1,130 cycles per enemy). The rest would only go if the asm movers worked on the slot record directly and copied around the C hooks; not worth it while `enems_custom` runs for every enemy.

## Scroller
- **Bullets:** they stop at the room boundary. Enemies in the other room can't be shot, and they don't shoot.
- **Text bar:** it can sit up to 7 px above the bottom of the screen.
- **Level design:** review the enemy placements now that two rooms are on screen.

## Maps
- **Aportador:** the `_ghosts` projects hold a copy of maps A and B. After editing A or B, re-import the `.map` into its `_ghosts` project (HOWTO §2).

## Tools and upstream
- **sccz80 bugs:** file both upstream: `char` promotion (FINDINGS §10) and a comparison used as an array index (§17).
- **A/B test coverage:** `ab_test.py` doesn't exercise the boulder push yet.

## Games
- **Helmet:** play every mission to the end, in both builds.
- **Art:** replace the placeholder art when it's ready; the free tiles (22–29, 42–47) can now be painted in the maps.
- **Next games:** Jet Paco, Cheril, Espitene. Jet Paco and Espitene need their FamiTracker SFX files.
