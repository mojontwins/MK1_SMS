# AGNES for the SMS: the shared engine

Every game in `games/` builds with this engine. A game's `dev/` folder holds only what is its own: `game.c`, `config.h`, `my/` (the code hooks), `assets/`, `data/` and the build scripts.

| Here | What |
|---|---|
| `engine/` | The engine modules (player, enemies, map, hotspots, scroller...) |
| `mainloop/`, `mainloop.h` | The game loop and its parts |
| `ram/` | Variables (`zp.h`, `bss.h`) |
| `definitions.h`, `autodefs.h` | Constants, and the options that follow from `config.h` |

The build passes `-I. -I<repo>/agnes`, so a game finds its own files first. A game can override an engine file by putting a copy at the same path in its `dev/` (for example `dev/engine/player.h`), but options in `config.h` are the better way: every change here reaches every game.

Before changing anything here, build every game and check that the ones you didn't mean to change still make the same ROM (`md5sum`).
