#!/bin/sh
# Cheril the Writer SMS: assets + compile + 128 KB ROM.
# Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools/build_tools.sh).
# build.sh scroll: the scrolling version (sections from ../sections.txt),
# cheril_the_writer_scroll.sms.
# Extra arguments go to the compiler, e.g. a test start (assets/levelset.h):
#   build.sh -DTEST_SCR_INI=4 -DTEST_INI_X=7 -DTEST_INI_Y=8
set -e
OUT=cheril; ROM=cheril_the_writer.sms; VARIANT=""
if [ "$1" = "scroll" ]; then
	shift
	OUT=cheril_scroll; ROM=cheril_the_writer_scroll.sms; VARIANT="-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL"
fi
cd "$(dirname "$0")"
R=../../..
T=$R/tools; NL=$R/neslib_sms; RT=$R/sms_runtime

echo "== graphics"
# Sprites (common + one set per level group + streamed cells), and one
# background set per tileset. See gfx/*.spt.
# Title and cutscene pictures: screens.spt.
( cd ../gfx && for s in sprites font ts0 ts1 ts2 ts3 screens; do ../../../tools/smsgfx $s.spt; done )

echo "== maps and enemies (-> data banks)"
# Maps, unpacked (MAP_FORMAT_RAW_CHRROM): rawmapchrrom -> data/maps.bin_map_NN.bin
# (192 bytes per screen) + a librarian list fragment (data/maps.bin.lst) +
# assets/maps.h (screen offsets, locks). The list is map/maplist.txt's, with
# paths and prefixes. maxtile: the tilesets have 48 metatiles (0-47).
printf "../map/level0.map,6,4,15,nodecos,prefix=MAP_00\n../map/level1.MAP,8,3,99,fixmappy,nodecos,prefix=MAP_01\n../map/level2.MAP,6,4,99,nodecos,prefix=MAP_02\n../map/level3.map,4,6,15,nodecos,prefix=MAP_03\n../map/level4.MAP,6,2,99,fixmappy,nodecos,prefix=MAP_04\n" > data/maps.txt
"$T/rawmapchrrom" in=data/maps.txt bin=data/maps.bin out=assets/maps.h maxtile=47 > data/maps.log
grep -i warning data/maps.log || true
# Backgrounds of levels 2 and 3 (my/bgs.h): screen after screen, the same way
printf "../map/level0_bg.MAP,1,1,99,nodecos,prefix=BG_0\n../map/level3_bg.MAP,2,1,99,nodecos,prefix=BG_3\n" > data/bgs.txt
"$T/rawmapchrrom" in=data/bgs.txt bin=data/bgs.bin out=data/bgs.h > data/bgs.log
# Scroll sections (build.sh scroll): ../sections.txt -> assets/sections.h
"$T/sections" in=../sections.txt maps=data/maps.txt out=assets/sections.h
# Enemies + hotspots: eneexp3 bin -> data/enemsN.bin (assets/enemsN.h: offsets, counts)
for e in 0 1 2 3 4; do
	"$T/eneexp3" ../enems/level$e.ene assets/enems$e.h $e 1 gencounter bin > /dev/null
	mv -f assets/enems$e.h.bin data/enems$e.bin
done

echo "== music and SFX (FamiTracker -> SN76489 VGM -> PSG with rate header)"
# Music: the FamiTracker text export (File > Export text of ogt/music.ftm).
# A replacement made in DefleMask / Furnace goes in ../mus/vgm/NN.vgm.
"$T/ftxt2vgm" ../ogt/music.txt data/mus.vgm -all > data/music.log
for n in 00 01 02 03 04; do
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

# Spanish texts: build.sh -DSPANISH (cstr2bin gets it too)
TXTDEF=""
case " $* " in *" -DSPANISH "*) TXTDEF="-D SPANISH";; esac

echo "== texts (-> data bank)"
# texts/custom_texts.h: the strings go to data/texts.bin, assets/custom_texts.h
# keeps the rest with #defines to them (LIB_TEXTS_ADDR + offset)
"$T/cstr2bin" ../texts/custom_texts.h data/texts.bin assets/custom_texts.h LIB_TEXTS_ADDR $TXTDEF

echo "== librarian"
"$T/agnes_lib" pack data/res.lst assets/res > /dev/null

echo "== compile"
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -O3 -custom-copt-rules=../../../toolchain/sccz80_shifts.rules -m -crt0=$RT/crt0_agnes.asm -I. -I$R/agnes -I$RT -I$NL/include -Ca-I$RT \
    $VARIANT "$@" game.c $RT/printer_sms.asm $RT/general_sms.asm assets/res_index.asm \
    -L$NL/lib -lneslib_sms_psglib -lneslib_sms \
    -o $OUT -create-app

echo "== ROM"
"$T/agnes_lib" rom $OUT.sms assets/res $ROM kb=128
ls -la $ROM
