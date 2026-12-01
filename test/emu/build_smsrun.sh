#!/bin/sh
# Build smsrun (headless Gearsystem: records PSG writes as VGM + audio as WAV).
# usage: build_smsrun.sh /path/to/Gearsystem      (git clone https://github.com/drhelius/Gearsystem)
[ -n "$1" ] || { echo "usage: $0 /path/to/Gearsystem"; exit 1; }
G="$1"; H="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$H/obj" || exit 1
for s in $(sed -n '/SOURCES_CXX/,/^$/p' "$G/platforms/libretro/Makefile.common" | grep -o 'SOURCE_DIR)/[^ ]*' | sed 's#SOURCE_DIR)/##'); do
    g++ -O2 -w -I"$G/src" -I"$G/platforms/shared/dependencies/miniz" -c "$G/src/$s" -o "$H/obj/$(basename "$s" .cpp).o" || exit 1
done
gcc -O2 -w -c "$G/src/audio/emu2413/emu2413.c" -o "$H/obj/emu2413.o" || exit 1
gcc -O2 -w -c "$G/platforms/shared/dependencies/miniz/miniz.c" -o "$H/obj/miniz.o" || exit 1
g++ -O2 -w -I"$G/src" -I"$G/platforms/shared/dependencies/miniz" "$H/smsrun.cpp" "$H"/obj/*.o -o "$H/smsrun" || exit 1
echo "OK: $H/smsrun"
