#!/bin/sh
# FamiTracker text export -> one VGM + one PSGlib .psg (with rate header) per track.
# usage: music_from_famitracker.sh music.txt outdir [ftxt2vgm options, e.g. -pal -trivol 2]
# output: outdir/music_00.vgm, outdir/music_00.psg, ...
[ -n "$2" ] || { echo "usage: $0 music.txt outdir [ftxt2vgm options]"; exit 1; }
T="$(cd "$(dirname "$0")/../tools" && pwd)"
IN="$1"; OUT="$2"; shift 2
mkdir -p "$OUT" || exit 1
"$T/ftxt2vgm" "$IN" "$OUT/music.vgm" -all "$@" || exit 1
for f in "$OUT"/music_*.vgm; do
    "$T/vgm2psg" "$f" "${f%.vgm}.psg" -q || exit 1
    echo "$(basename "${f%.vgm}.psg"): $(wc -c < "${f%.vgm}.psg") bytes"
done
