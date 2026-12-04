#!/bin/sh
# Espitene SMS: assets + compile + 256 KB ROM (the scrolling version: sections
# from ../sections.txt).
# Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools/build_tools.sh).
# Extra arguments go to the compiler, e.g. a test start (assets/levelset.h):
#   build.sh -DTEST_LEVEL=3 -DTEST_SCR_INI=4 -DTEST_INI_X=7 -DTEST_INI_Y=8
set -e
OUT=espitene; ROM=espitene.sms
VARIANT="-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL"
cd "$(dirname "$0")"
R=../../..
T=$R/tools; NL=$R/neslib_sms; RT=$R/sms_runtime
mkdir -p data

echo "== graphics"
# Sprites (common + one set per level group + streamed cells), the font, one
# background set per tileset, the pictures and the text screens' font. See
# gfx/*.spt (and gfx/nes/nes2sms.py, which made the tileset pictures).
( cd ../gfx && for s in sprites font ts0 ts1 ts2 ts3 ts4 ts4b ts5 ts5b title cuts0 cuts1 cuts2 textscr; do ../../../tools/smsgfx $s.spt; done )

echo "== maps and enemies (-> data banks)"
# Maps, unpacked (MAP_FORMAT_RAW_CHRROM): rawmapchrrom -> data/maps.bin_map_NN.bin
# (192 bytes per screen) + a librarian list fragment (data/maps.bin.lst) +
# assets/maps.h (screen offsets). The list is map/maplist.txt's, with paths.
# maxtile: the maps use metatiles 0..15 (my/map_renderer_customization.h
# adds the rest).
# (The list names the files as Windows sees them: find each one's real case.)
sed -e 's/\r//' -e '/^$/d' ../map/maplist.txt | while IFS= read -r l; do
	f=${l%%,*}
	echo "../map/$(ls ../map | grep -i -x "$f"),${l#*,}"
done > data/maps.txt
"$T/rawmapchrrom" in=data/maps.txt bin=data/maps.bin out=assets/maps.h maxtile=15 > data/maps.log
grep -i warning data/maps.log || true
# Scroll sections: ../sections.txt -> assets/sections.h
"$T/sections" in=../sections.txt maps=data/maps.txt out=assets/sections.h
# Enemies + hotspots: eneexp3 bin -> data/enemsNN.bin (assets/enemsNN.h: offsets, counts)
for e in 00 01 02 10 11 12 20 21 22 30 31 32 40 41 42 50 51 52; do
	"$T/eneexp3" ../enems/level$e.ene assets/enems$e.h $e 1 gencounter bin > /dev/null
	mv -f assets/enems$e.h.bin data/enems$e.bin
done

echo "== music and SFX (FamiTracker -> SN76489 VGM -> PSG with rate header)"
# Music: the FamiTracker text export (File > Export text of ogt/music.ftm).
# A replacement made in DefleMask / Furnace goes in ../mus/vgm/NN.vgm.
"$T/ftxt2vgm" ../ogt/music.txt data/mus.vgm -all > data/music.log
for n in 00 01 02 03 04 05 06; do
	if [ -f ../mus/vgm/$n.vgm ]; then
		"$T/vgm2psg" ../mus/vgm/$n.vgm data/mus_$n.psg -q
	else
		"$T/vgm2psg" data/mus_$n.vgm data/mus_$n.psg -q
	fi
done
# SFX: FamiTone2's sounds.s (nsf2data of ogt/sounds.ftm) -> one VGM per effect
"$T/ftsfx2vgm" ../ogt/sounds.s data/fx.vgm > data/sfx.log
for f in data/fx_*.vgm; do
	n=$(basename $f .vgm)
	if [ -f ../mus/vgm/$n.vgm ]; then
		"$T/vgm2psg" ../mus/vgm/$n.vgm data/$n.psg -sfx 23 -q
	else
		"$T/vgm2psg" $f data/$n.psg -sfx 23 -q
	fi
done

echo "== texts (-> data bank)"
# texts/custom_texts.h: the strings go to data/texts.bin, assets/custom_texts.h
# keeps the rest with #defines to them (LIB_TEXTS_ADDR + offset)
"$T/cstr2bin" ../texts/custom_texts.h data/texts.bin assets/custom_texts.h LIB_TEXTS_ADDR

echo "== librarian"
"$T/agnes_lib" pack res.lst assets/res > /dev/null

echo "== compile"
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -O3 -custom-copt-rules=../../../toolchain/sccz80_shifts.rules -m -crt0=$RT/crt0_agnes.asm -I. -I$R/agnes -I$RT -I$NL/include -Ca-I$RT \
    $VARIANT "$@" game.c $RT/printer_sms.asm $RT/general_sms.asm assets/res_index.asm \
    -L$NL/lib -lneslib_sms_psglib -lneslib_sms \
    -o $OUT -create-app

echo "== ROM"
"$T/agnes_lib" rom $OUT.sms assets/res $ROM kb=256
ls -la $ROM
