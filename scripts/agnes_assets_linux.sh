#!/bin/bash
# Linux equivalent of the asset half of MK1_NES src/dev/compile.bat
# (everything before "cc65 game.c"). Music/SFX steps are skipped: they use
# Shiru's FamiTone C++ tools (text2data/nsf2data), which an SMS build replaces
# with PSGlib data anyway.
#
# Usage: agnes_assets_linux.sh <project src dir (has dev/ gfx/ map/ enems/ script/)> <tools dir>
# Run on a COPY of the project: .spt files get their '\' paths converted to '/'.
set -eu
P=$(cd "${1:?project src dir}" && pwd); T=$(cd "${2:?tools dir}" && pwd)
cd "$P"
# Windows-style paths inside import scripts -> '/' (also valid on Windows)
find . -name '*.spt' -exec sed -i 's#\\#/#g' {} +
mkdir -p dev/work dev/assets

echo "Generating pals"
"$T/mkts" mode=pals pals=gfx/palts0.png out=dev/work/palts0.h label=palts0 silent
"$T/mkts" mode=pals pals=gfx/palss0.png out=dev/work/palss0.h label=palss0 silent
cat dev/work/*.h > dev/assets/palettes.h   # = copy /b work\*.h (alphabetical: palss0, palts0)

echo "Exporting chr"
( cd gfx && "$T/mkts" mode=scripted in=import_patterns.spt out=../dev/tileset.chr silent )

echo "Exporting enems"
( cd enems && "$T/eneexp3" level0.ene ../dev/assets/enems0.h 0 1 gencounter )

echo "Compiling enembehs"
( cd script && "$T/pencompiler" enembehs.spt ../dev/assets/compiled_enems.h )

echo "Making map"
( cd map && "$T/rle53mapMK1" ../map/level0.map ../dev/assets/map0.h 3 3 15 0 1 scrsizes )

echo "Building script"
( cd script && "$T/mscmk1" script.spt ../dev/assets/mscnes.h 25 )
rm -f dev/work/*.h
echo DONE
