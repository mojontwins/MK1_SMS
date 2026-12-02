# Hot paths: identified, rewritten in Z80, measured

All cycle counts come from Gearsystem's function-level profiler, run through `emu_harness/smsshot --profile` and resolved with `symprof.py`. They are averages: inclusive cycles divided by calls. An NTSC frame is 59,736 cycles.

## 1. How the hot paths were identified

1. **Per-frame call graph.** Read from `mainloop.h`'s `while (1)` body:
   - **Every frame:** `hud_update`, the flick-screen checks, `update_cycle` (`oam_hide_rest` + `ppu_waitnmi` + `clear_update_list`), `pad_read`, hotspots, `player_move`, `player_render`, `enems_move` (a loop over 3 enemies, each running its type module and collisions), `bullets_move`, `cocos_do`, `hotspots_paint`, breakables / shines / chac-chacs.
   - **Not every frame:** game logic skips 1 frame in 6 on NTSC (`ntsc_frame`), to keep PAL speed.
2. **Static survey of the sccz80 output** (`scripts/hotpath_static.py`, results in `logs/hotpaths/*.txt`). For each function it counts the generated code and the calls to sccz80 runtime helpers (`l_gt`, `l_neg`, `l_gchar`, `l_asr_hl_by_e`, `l_gint`…). Each helper call is 30–60+ cycles of overhead, so the count is the best cheap predictor of "slow in C".
3. **Measurement** of everything already rewritten (sections 2–3).

Static survey for 12 Espitene, the largest game:

| Function | asm lines | helper calls | Runs |
|---|---|---|---|
| `enems_move` | 2,284 | 104 | every frame, 3 enemies |
| `player_move` | 1,107 | 30 | every frame |
| `saturate` | 33 | 11 | several times per frame (player physics) |
| `cocos_do` | 183 | 10 | every frame, per projectile |
| `game_loop` (inlined mainloop) | 1,062 | 10 | every frame |
| `draw_scr` / `prepare_scr` | 644 / 265 | 6 / 4 | on screen change (a visible stall) |
| `collide_in` | 32 | 12 | per bullet × enemy, per hotspot |
| `cm_two_points`, `collide` | 64 / 47 | 2 / 2 | 4–9× per actor / per enemy |

## 2. Rewritten so far (pure Z80), measured against the C versions

| Routine | C (sccz80) | Z80 asm | Speed-up | Where |
|---|---|---|---|---|
| `oam_meta_spr` (per hardware sprite) | ~723 | ~225 | 3.2× | `sms_runtime/hal_sms.asm` |
| `p_t` (2-digit number) | ~2,384 | ~755 | 3.2× | `printer_sms.asm` |
| `ul_putc` | ~489 | ~235 | 2.1× | `printer_sms.asm` |
| `draw_tile` (one metatile to VRAM) | ~1,639 | ~620 | 2.6× | `printer_sms.asm` |
| full-screen draw (192 metatiles) | 5.3 frames | 2.0 frames | 2.6× | (`draw_scr` loop still in C) |
| `cm_two_points` | 496 | 318 | 1.6× | `general_sms.asm` |
| `cm_three_points` | 1,310 | 738 | 1.8× | `general_sms.asm` |
| `collide` | 324 | 123 | 2.6× | `general_sms.asm` |
| `collide_in` | 589 | 94 | 6.3× | `general_sms.asm` |
| `saturate` | 514 | 136 | 3.8× | `general_sms.asm` |
| `add_sign` | 264 | 103 | 2.6× | `general_sms.asm` |
| boot VRAM clear | 2,683,002 | 210,052 | 12.8× | `crt0_agnes.asm` |
| `enems_move`, Helmet scroller, level 8, 4 live enemies (per frame) | 33,324 | 20,361 | 1.6× | `engine/enems_move_asm.h` |
| `enems_move`, Helmet flick screen, level 8, 2 live enemies (per frame) | 13,652 | 9,024 | 1.5× | `engine/enems_move_asm.h` |
| copies slot record ↔ `_en_*` (each way, per enemy) | 855 | 566 | 1.5× | `enengine.h` (one `ldir`, FINDINGS §20) |
| `bullets_move`, Helmet scroller, level 8, firing (per frame) | 2,924 | 2,316 | 1.3× | `engine/playermods/bullets_move_asm.h` (own code 2,119 → 1,275) |

The `general_sms.asm` row figures include the call from C. They were measured in `phase1_probe/tests/test_general.c`, which also checks the asm against the original C on 3,000 random cases per function: 0 mismatches (`logs/test_general_results.txt`). The C figures for those six functions come from the patched sccz80, i.e. *correct* C. The unpatched compiler is faster on some of them only because it computes wrong results (FINDINGS §10).

The rest of the HAL is also asm but not separately benchmarked: IRQ, pads, palettes/fades, VRAM block ops, RLE unpack, random numbers, bank switching, sound glue.

**Whole-frame view** (`phase1_probe`, 6 metasprites = 24 hardware sprites, 4 HUD numbers + 1 char, a `map_set` every 16 frames, music from bank 7):

| Item | Cycles/frame | Share of frame |
|---|---|---|
| vblank IRQ (SAT + palette + update list + scroll + PSG + bank juggling) | 6,250 | 10.5 % |
| main-loop work | ≈ 20,900 | 35 % |
| idle | ≈ 32,500 | 54 % |

## 3. The order for the rest

1. **Done for Helmet's configuration (`ENEMS_MOVE_ASM`)**: the loop, the scroller room context, the linear / fanty / pursuer movers, collisions, rendering. Rare paths stay in C. Checked with `test/emu/ab_test.py` (FINDINGS §18): 48 runs, every game frame identical. What is left of its cost: the copies between the slot record and `_en_*` (~1,130 cycles per enemy both ways, one `ldir` each) and `oam_meta_spr`.
   *(Original plan:)* **`enems_move` skeleton → asm.** Load/store of the `_en_*` temporaries (6502 asm on NES too), the 3-enemy loop, rendering (`oam_meta_spr` call set-up), player-vs-enemy collision, enemy-vs-bullet loop. The per-type modules (`enemmods/*.h`) stay in C at first, then the common ones are converted: linear, fanty, pursuers, and whichever each game uses.
2. **`player_move` → asm**, in two halves: vertical (gravity, jump, `cm_*` probes, `player_process_tile`), then horizontal. The 16-bit fixed-point `px/py/pvx/pvy` (FIXBITS 6) is where sccz80's signed-int helpers pile up.
3. **Map decoders → asm.** `draw_scr` with `add_tile`/`get_byte`, for PACKED, RLE16, RLE53, RLE44 and the banked (former CHR-ROM) variants. Not per frame, but it causes the visible stall at each screen change.
4. **`cocos_do`, `bullets_move`, `hotspots_paint`**, then the optional modules each game enables.

**Exit criterion per step:**

- **Correctness:** an on-target randomized A/B test against the C reference, like `tests/test_general.c`, run through `smsshot` with a RAM-dump check, so it can live in CI.
- **Speed:** a profiler capture of the template game before and after.

**Phase-4 budget:** the template game with 3 enemies, the player and bullets should stay under ~70 % of an NTSC frame, i.e. ~42k cycles including the IRQ.
