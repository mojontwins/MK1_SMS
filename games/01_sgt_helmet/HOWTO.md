# Sgt. Helmet SMS: changing the assets and rebuilding

How to edit the maps, the enemies, the graphics, the music and the SFX of the Edición Definitiva, and rebuild the ROM. Every command has a Windows `.bat` and a Linux `.sh`; the Windows form is given.

## 0. Once: the tools

1. **z88dk** with the sccz80 fix: install a z88dk Windows nightly to `C:\z88dk`, then run `toolchain\build_z88dk_windows.bat` (it rebuilds `z88dk-sccz80.exe` with `patches/0003`). Put `C:\z88dk\bin` on `PATH` and set `ZCCCFG=C:\z88dk\lib\config`.
2. **FreeBASIC** (1.10) on `PATH`, or `set FBC=C:\path\to\fbc.exe`. Then `tools\build_tools.bat` builds every converter.
3. **Aportador** (the group's map editor): `aportador.exe` from the MK1 repositories (`src\utils\aportador.exe`).
4. To listen to music: any VGM player (VGMPlay, foobar2000 + vgmstream).

## 1. Rebuild

```
cd games\01_sgt_helmet\dev
build.bat
```

The ROM is `dev\sgt_helmet.sms`. `build.bat scroll` builds the vertical-scroller version instead, `dev\sgt_helmet_scroll.sms` (same assets; `docs\SCROLLER.md`). The build converts everything every time, in this order:

| Step | From | Tool | To |
|---|---|---|---|
| Graphics | `gfx\*.png`, `gfx\gfx.spt` | `smsgfx` | `dev\assets\bg_tiles.bin`, `spr_tiles.bin`, `gfx_sms.h` |
| Behaviours | `map_def\behs.txt` | (the script) | `dev\assets\behs.h` |
| Maps | `map_def\map0..2.map` | `rawmapchrrom` (unpacked: 192 bytes per room) | `dev\data\maps.bin_map_NN.bin` + `dev\assets\maps.h` |
| Enemies, hotspots | `map_def\enems0..4.ene` | `eneexp3 ... bin` | `dev\data\enemsN.bin` + `dev\assets\enemsN.h` |
| Music, SFX | `cpc\mus\*.mus` + `mus\` (or `mus\vgm\*.vgm`) | `wyz2vgm`, `vgm2psg` | `dev\data\*.psg` |
| Data banks | `dev\data\res.lst` | `agnes_lib pack` | `dev\assets\res*` (bank usage: `res_report.txt`) |
| Code | `dev\` | `zcc` (sccz80) | `helmet.sms` (32 KB) |
| ROM | | `agnes_lib rom` | `sgt_helmet.sms` (128 KB) |

Don't edit anything under `dev\assets\` that a step above writes: the next build overwrites it.

## 2. Maps, enemies and hotspots (Aportador)

The levels use 3 maps and 5 enemy sets. Each enemy set has its own Aportador project in `map_def\`:

| Project | Map | Enemies | Levels |
|---|---|---|---|
| `helmet_A.apor` | A → `map0.map` | `enems0.ene` | 3 EVIL COMPUTER |
| `helmet_A_ghosts.apor` | A (copy) | `enems2.ene` | 6 GHOST ARMY! |
| `helmet_B.apor` | B → `map1.map` | `enems1.ene` | 4 NIGHT MISSION |
| `helmet_B_ghosts.apor` | B (copy) | `enems3.ene` | 7 GHOST NIGHT |
| `helmet_C.apor` | C → `map2.map` | `enems4.ene` | 1, 2, 5, 8 |

Which level uses which map and enemy set, its start room and position, life and palette: `dev\assets\levelset.h`.

**Workflow:** open the project, edit, **Exportar todo** (CTRL+E), save, rebuild. The exports already point to the right files.

- **Edit map A only in `helmet_A.apor`, and map B only in `helmet_B.apor`.** The `_ghosts` projects carry a copy of the map just to place their enemies on it. They export it to `map_def\scratch\`, which the build ignores. After changing map A, open `helmet_A_ghosts.apor` and do **Archivo > Importar > Mapa (.map)** with `map0.map`, so its copy is current. Same for B.
- **Behaviours** (the tile types: obstacle, kills, breakable...) are exported to `behs.txt` by `helmet_A.apor`. Edit them there (right click on the palette). The other projects export theirs to `scratch\`.
- **Rooms are 16 × 12 tiles** (not MK1's 15 × 10). The map is 1 room wide and 24 tall.
- **Tile numbers** are the CPC ones (`ART_GUIDE.md`). The maps are stored unpacked, so **any of the 48 tiles (0–47) can be painted**: details, shadows, variations. The build warns if a map uses a tile above 47. What a tile does comes from its behaviour (`behs.txt`), so give a new detail tile the behaviour it needs (walkable, obstacle...).
- **Tiles the game uses for something** (paint them only for that): 13 (a hostage on level 2, shown as 21), 14 (the boulder), 15 (a lock), 17 (a planted bomb), 30 (the alternate grass the game scatters over tile 0), and the tiles of the computer, the bombs and the bike (`dev\my\helmet_decos.h`).
- **Enemy types:** 1–4 linear (types 3+ can be shot and crushed), 6 ghost (fanty: 10 shots, gives a key), 7 soldier spawner (pursuer). `n` is the speed.
- **Hotspot types:** 1 object (bomb), 2 key, 3 life, 4 ammo.
- **Things the code places, not the map** (in `dev\my\`): the computer and the planted bombs (room 0, classic levels), the bike (room 21 on levels 3 and 6, room 5 on level 8), the hostages (tile 13 turns into a hostage on level 2), and the goals: `extra_routines.h`, `map_renderer_customization.h`, `helmet_decos.h`. They use room-local tile coordinates, the same numbers Aportador's HUD shows.

`map_def\convert_cpc.bat` remakes the maps and enemies from the CPC originals. That overwrites every edit, and the projects would have to be made again. Don't run it unless you mean to start over.

## 3. Graphics

All in `gfx\`, PNG, indexed or RGB. Colours are snapped to the SMS palette (2 bits per channel: 0, 85, 170, 255).

| File | What | Layout |
|---|---|---|
| `ts_def.png` | Background tiles | 16 × 16 tiles in rows of 16, numbered like the map (see `ART_GUIDE.md`). 48 tiles |
| `sprites.png` | Player, enemies, items, ghost | Row 0: player, 3 frames × right/left/up/down. Row 1: enemies 1–4, 2 frames each; then items at x = 144. Row 2: ghost, 2 frames |
| `extras.png` | Explosion, bullet | |
| `hud.png` | HUD sprites | 8 × 8: heart, ammo, bomb, key, `=`, digits 0–9 |
| `font.png` | Text | 8 × 8, ASCII from 32 |
| `pal_night.png`, `pal_dusk.png`, `pal_night2.png` | Palette variants | Row 0: the day colours; row 1: what each becomes |

Limits: 16 colours for the background (the build merges the rarest if there are more) and 15 + transparent for sprites. The transparent colour is (85, 85, 0). Where things are cut from each PNG is in `gfx\gfx.spt` (`METATILES`, `SPRITES`, `SPRCHARSET` lines); change it only when the layout changes.

To look at the graphics and maps without playing: `viewer\build.bat`, then open `viewer\viewer.sms` (UP/DOWN change room, button 2 the map, button 1 the palette).

After changing `ts_def.png`, open each `.apor` and do **Archivo > Reimportar el tileset actual**, so Aportador shows the new tiles.

## 4. Music

The 5 tunes are the CPC WYZTracker songs, converted at build time:

| # | Song | Plays |
|---|---|---|
| 0 | `cpc\mus\00_title.mus` | title, ending |
| 1 | `cpc\mus\01_ingamea.mus` | levels 1, 3, 5, 7 |
| 2 | `cpc\mus\02_gover.mus` | game over |
| 3 | `cpc\mus\03_ingameb.mus` | levels 2, 4, 6, 8 |
| 4 | `cpc\mus\04_sclear.mus` | ZONE CLEAR |

There are two ways to change one:

- **WYZTracker** (the sources are `cpc\mus\wyz\*.wyz`): export the song's `.mus` over the one in `cpc\mus\`. All the songs share one set of instruments and effects (one player). If you change instruments, export them too and replace `mus\instrumentos.asm`, keeping the labels. Then rebuild.
- **DefleMask or Furnace**, system **Sega Master System**: export **VGM** and save it as `mus\vgm\0N.vgm`, where N is the number in the table. The build uses it instead of the WYZ song. Delete the file to go back to the WYZ song. Loops: set a loop point in the tracker (it goes into the VGM). Only the SN76489 is used; no FM.

`docs\MUSIC_TOOLS.md` has the details of both converters, including how PAL and NTSC play at the same speed.

To hear the converted WYZ songs before building: `dev\data\wyz_0N.vgm` after a build.

## 5. SFX

The 15 effects are the CPC WYZ effects (`mus\efectos.asm`, effect 0–14), converted at build time. Which effect each engine sound uses is in `dev\data\res.lst`: the line `sfx_NN data/fx_MM.psg` means engine sound NN plays CPC effect MM (the comment says what NN is).

- **Different effect for a sound:** change MM in `res.lst`.
- **Edit an effect:** in WYZTracker's effect editor (same instruments file), then replace `mus\efectos.asm`. Or make it in DefleMask / Furnace (SMS): use only tone channel 3 and/or the noise channel, export VGM and save it as `mus\vgm\fx_MM.vgm`.
- All SFX play on tone channel 3 + noise. Music on those channels is muted while an effect plays, as on the CPC.

## 6. Texts, levels, palettes

- Level names, briefings and in-game messages: `dev\my\extra_modules.h` and `dev\my\on_entering_screen.h`. In-game messages (`ingame_text ("...")`) show in a box that stops the game until button 1 or 2; up to 28 characters fit. Title, intro, game over, continue and ending screens: `dev\my\pres.h`. The font is upper case only.
- Per level (map, enemy set, start room and position, life, palette, music): `dev\assets\levelset.h`.
- General settings (speeds, ammo, enemy life...): `dev\config.h`.

## 7. Checking a change

- Emulators: Emulicious and MEKA both run the ROM; Emulicious has a debugger and a VRAM viewer.
- Cheat to skip a level: UP + 1 + 2.
- If the build fails at "librarian", a data bank is full: `dev\assets\res_report.txt` shows how full each one is.
