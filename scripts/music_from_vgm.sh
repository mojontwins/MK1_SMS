#!/bin/sh
# DefleMask / Furnace / any SN76489 .vgm or .vgz -> PSGlib .psg (with rate header).
# usage: music_from_vgm.sh dir_or_file [vgm2psg options]
#   music:  music_from_vgm.sh music/
#   SFX:    music_from_vgm.sh sfx/ -sfx 23      (keep only channels 2 and noise)
[ -n "$1" ] || { echo "usage: $0 dir_or_file [vgm2psg options]"; exit 1; }
T="$(cd "$(dirname "$0")/../tools" && pwd)"
SRC="$1"; shift
if [ -d "$SRC" ]; then set -- "$@"; FILES=$(ls "$SRC"/*.vgm "$SRC"/*.vgz 2>/dev/null); else FILES="$SRC"; fi
for f in $FILES; do
    o="${f%.*}.psg"
    "$T/vgm2psg" "$f" "$o" -q "$@" || exit 1
    echo "$(basename "$o"): $(wc -c < "$o") bytes"
done
