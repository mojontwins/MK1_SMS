#!/bin/sh
# Sgt. Helmet SMS: assets + compile + 128 KB ROM.
# Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools/build_tools.sh).
set -e
cd "$(dirname "$0")"
R=../../..
T=$R/tools; NL=$R/neslib_sms; RT=$R/sms_runtime

echo "== graphics"
( cd ../gfx && ../../../tools/smsgfx gfx.spt )

echo "== maps and enemies (map_def -> data banks)"
# Maps: rle44mapchrrom platform=sms -> data/maps.bin_map_NN.bin + a librarian
# list fragment (data/maps.bin.lst) + assets/maps.h (screen offsets, locks).
printf "../map_def/map0.map,1,24,15,fixmappy,nodecos,prefix=MAP_00\n../map_def/map1.map,1,24,15,fixmappy,nodecos,prefix=MAP_01\n../map_def/map2.map,1,24,15,fixmappy,nodecos,prefix=MAP_02\n" > data/maps.txt
"$T/rle44mapchrrom" in=data/maps.txt bin=data/maps.bin out=assets/maps.h platform=sms > /dev/null
# Enemies + hotspots: eneexp3 bin -> data/enemsN.bin (assets/enemsN.h: offsets, counts)
for e in 0 1 2 3 4; do
	"$T/eneexp3" ../map_def/enems$e.ene assets/enems$e.h $e 1 bin > /dev/null
	mv -f assets/enems$e.h.bin data/enems$e.bin
done

echo "== music and SFX (CPC WYZ -> SN76489 VGM -> PSG with rate header)"
z88dk-z80asm -b -o=data/wyz.bin ../mus/wyz_wrap.asm
n=0
for s in 00_title 01_ingamea 02_gover 03_ingameb 04_sclear; do
	"$T/wyz2vgm" data/wyz.bin ../cpc/mus/$s.mus data/wyz_0$n.vgm > /dev/null
	"$T/vgm2psg" data/wyz_0$n.vgm data/wyz_0$n.psg -q
	n=$((n+1))
done
for n in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do
	f=$(printf "%02d" $n)
	"$T/wyz2vgm" data/wyz.bin -sfx $n data/fx_$f.vgm > /dev/null
	"$T/vgm2psg" data/fx_$f.vgm data/fx_$f.psg -sfx 23 -q
done

echo "== librarian"
"$T/agnes_lib" pack data/res.lst assets/res > /dev/null

echo "== compile"
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -O3 -custom-copt-rules=../../../toolchain/sccz80_shifts.rules -m -crt0=$RT/crt0_agnes.asm -I. -I$RT -I$NL/include -Ca-I$RT \
    game.c $RT/printer_sms.asm $RT/general_sms.asm assets/res_index.asm \
    -L$NL/lib -lneslib_sms_psglib -lneslib_sms \
    -o helmet -create-app

echo "== ROM"
"$T/agnes_lib" rom helmet.sms assets/res sgt_helmet.sms kb=128
ls -la sgt_helmet.sms
