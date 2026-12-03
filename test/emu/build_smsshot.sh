#!/bin/sh
# Builds smsshot, a headless test harness around the Gearsystem emulator core
# (https://github.com/drhelius/Gearsystem, GPL-3.0). Gearsystem itself is NOT
# included here: clone it and pass its path.
# usage: build_smsshot.sh <Gearsystem checkout> [out dir]
set -e
GS=${1:?Gearsystem dir}; OUT=${2:-.}
HERE=$(cd "$(dirname "$0")" && pwd)
G=$GS/src; M=$GS/platforms/shared/dependencies/miniz
T=$(mktemp -d)
gcc -O2 -w -c $M/miniz.c -o $T/miniz.o
for c in $(find $G/audio -name '*.c'); do gcc -O2 -w -I$G/audio -I$(dirname $c) -c $c -o $T/$(basename $c .c).o; done
g++ -O2 -std=c++17 -w -I$G -I$G/audio -I$M "$HERE/smsshot.cpp" $G/*.cpp $G/audio/*.cpp $T/*.o -o "$OUT/smsshot"
rm -rf $T
echo "built $OUT/smsshot"
# usage examples:
#   smsshot game.sms 200 shots/game 20 64 100 --hold right@30-80 --hold pause@150-152
#   smsshot game.sms 900 /tmp/x --sync PC --mwatch C123 w.txt   (who writes a RAM byte: PC after the write)
#   smsshot game.sms 900 /tmp/x --fill c2f9-c4c8=0@400-900   (RAM range = byte, every frame)
#   smsshot game.sms 170 /tmp/x --profile 101-160 prof.txt   then  symprof.py prof.txt game.map
