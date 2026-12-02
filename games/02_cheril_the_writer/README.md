# Cheril the Writer (SMS)

The MK1_NES example `08_cheril_the_writer` on the Sega Master System, on the shared engine (`agnes/`). Side view, five levels, dialogues, carried objects, a boss room. The NES game's own notes are in `README_NES.md`.

How to change the graphics, maps, texts, music and SFX, and rebuild: **[HOWTO.md](HOWTO.md)**.

## Status

| Part | State |
|---|---|
| Build | `dev/build.sh` / `build.bat`: 128 KB ROM `dev/cheril_the_writer.sms` |
| Levels | all five load and play: maps, enemies, hotspots, interactives, start positions, win conditions as on the NES |
| Graphics | converted automatically from the NES art, as placeholders (`gfx/nes/`) |
| Title, cutscenes | the NES pictures, rows 24..215 (the SMS shows 192 lines) |
| HUD | the engine's sprite HUD: life, keys, kills (whichever changed last, ~5 s), and the carried object in the top right corner |
| Dialogues | the engine's text box with portraits, at row 6; texts in a data bank |
| Music, SFX | the NES songs (`ogt/music.txt`) and effects (`ogt/sounds.s`), converted at build time |
| Played | each level's start, walking and jumping through rooms, a dialogue, the level 5 ghosts. Not played through yet |
| Mode | flick screen. Side scrolling with sections is the next step |

## Space (flick screen)

- **Fixed banks** (engine and game code, 32 KB): 11,291 bytes free.
- **Code bank:** the level and room set-up code (4,655 bytes) runs from bank 2 (`CODE_BANK` in `config.h`, `agnes/engine/banked.h`). `data/res.lst` reserves 4,864 bytes for it (`@codebank`); raise that if the build says the code doesn't fit.
- **Data banks** (2–7): 510 bytes free. The ROM is nearly full: compressing the tile sets, or a 256 KB ROM, is next if more data comes.
- **RAM:** about 2.7 KB used of 8 KB.

## CPU

Measured on level 4's first room (three enemies, the most a flick-screen room has), 61 frames, NTSC:

| | Cycles per game frame | Share of a frame |
|---|---|---|
| `enems_move` (C) | 14,400 | 24 % |
| `player_move` (C) | 6,200 | 10 % |
| Sprites (`oam_meta_spr`) | about 6,100 | 10 % |
| All the game logic | | about 50 % |

About half of each frame is idle, so the flick-screen game needs no more asm. The scroller will: the asm `enems_move` (`ENEMS_MOVE_ASM`) only covers top-down games so far.

## How it differs from the NES game

- **VRAM:** sprite patterns are at `$0000` (tiles 0..255) and the background from tile 256. The SMS can't flip sprites, so each sprite cell is stored twice, facing right and facing left.
  - The common sprites (82 tiles) stay loaded; each level group loads its own sprite set (`gfx/sprites.spt`).
  - Cheril's 22 frames are *streamed*: she has one 6-tile slot, and the engine uploads the frame it is about to draw during vblank (`agnes/engine/spr_stream.h`).
- **Text box:** at row 6 instead of 12 (no HUD band on top). While it is open the game's sprites hide and the portrait shows.
- **Palette cycling (quicksand, levels 1–2):** the SMS has one background palette, so the quicksand has its own colour entries (`gfx/ts1.png`, a recoloured copy of the NES tileset).
- **Metatile behaviours:** `behs1` goes up to tile 47. On the NES, tiles 41..44 (the sign in level 1, screen 11) read their behaviour past the end of the array; the same values are now in it.
- **NTSC:** the engine skips one frame in six to run at PAL speed. The sprites now stay on screen during that frame; they blinked before, on the NES template too.
- **Languages:** English by default; `build.sh -DSPANISH` makes the Spanish texts (`texts/custom_texts.h` has both). The title picture is the English one in both.
