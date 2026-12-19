#!/bin/sh
# MK1_SMS template: assets + compile + 128 KB ROM.
# Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools/build_tools.sh).
# build.sh scroll: the scrolling version (sections from ../sections.txt), lala_scroll.sms.
# Extra arguments go to the compiler, e.g. a test start (assets/levelset.h):
#   build.sh -DTEST_SCR_INI=4 -DTEST_INI_X=7 -DTEST_INI_Y=8
set -e
GAME=lala; VARIANT=""
if [ "$1" = "scroll" ]; then
	shift
	GAME=${GAME}_scroll; VARIANT="-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL"
fi

cd "$(dirname "$0")"
# The MK1_SMS folder: this game may be in src/ or in games/<name>/
for R in ../.. ../../.. ; do [ -d "$R/agnes" ] && break; done
[ -d "$R/agnes" ] || { echo "MK1_SMS not found: put the game in MK1_SMS/games/"; exit 1; }
R=$(cd "$R" && pwd)
T=$R/tools; NL=$R/neslib_sms; RT=$R/sms_runtime
mkdir -p data

echo "== graphics"
( cd ../gfx && "$T/smsgfx" gfx.spt )

echo "== map, enemies and hotspots"
APOR=../map/level0.apor
# Legacy (Mappy + Ponedor, ../legacy): uncomment this to use them instead of Aportador
#APOR=data/legacy.apor; "$T/apor2sms/apor2sms" --new $APOR --map-in ../legacy/level0.map --ene-in ../legacy/level0.ene --behs-in ../legacy/behs.txt
# Aportador project -> map, enemies + hotspots, tile behaviours, sizes (assets/level0.h). 15 = the lock tile
"$T/apor2sms/apor2sms" $APOR --map data/level0.map --maplist data/maps.txt 15 MAP_00 --ene data/level0.ene --behs assets/behs.h behs0 --header assets/level0.h LEVEL0
"$T/rawmapchrrom" in=data/maps.txt bin=data/maps.bin out=assets/maps.h maxtile=47
[ -z "$VARIANT" ] || "$T/sections" in=../sections.txt maps=data/maps.txt out=assets/sections.h
"$T/eneexp3" data/level0.ene assets/enems0.h 0 1 gencounter bin > /dev/null
mv -f assets/enems0.h.bin data/enems0.bin

echo "== music and SFX"
"$T/ftxt2vgm" ../ogt/music.txt data/mus.vgm -all > data/music.log
for n in 00 04; do "$T/vgm2psg" data/mus_$n.vgm data/mus_$n.psg -q; done
"$T/ftsfx2vgm" ../ogt/sounds.s data/fx.vgm > data/sfx.log
for f in data/fx_*.vgm; do "$T/vgm2psg" $f ${f%.vgm}.psg -sfx 23 -q; done

echo "== librarian"
"$T/agnes_lib" pack res.lst assets/res > data/pack.log || { cat data/pack.log; exit 1; }

echo "== compile"
[ -f "$NL/lib/neslib_sms.lib" ] || "$NL/build_lib.sh" > /dev/null
zcc +sms -O3 -custom-copt-rules="$R/toolchain/sccz80_shifts.rules" -m -crt0="$RT/crt0_agnes.asm" \
    -I. -I"$R/agnes" -I"$RT" -I"$NL/include" -Ca-I"$RT" $VARIANT "$@" \
    game.c "$RT/printer_sms.asm" "$RT/general_sms.asm" assets/res_index.asm \
    -L"$NL/lib" -lneslib_sms_psglib -lneslib_sms -o $GAME -create-app

echo "== ROM"
mv -f $GAME.sms $GAME.tmp
"$T/agnes_lib" rom $GAME.tmp assets/res $GAME.sms kb=128
rm -f $GAME.tmp
