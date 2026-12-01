#!/bin/sh
# Converts every FamiTracker text export found under MK1_NES (arg 1) to VGM and
# PSG, and checks every PSG frame by frame against its VGM (psgcheck.py).
# usage: run_tool_tests.sh /path/to/MK1_NES [workdir]
[ -n "$1" ] || { echo "usage: $0 /path/to/MK1_NES [workdir]"; exit 1; }
T="$(cd "$(dirname "$0")/../../tools" && pwd)"; H="$(cd "$(dirname "$0")" && pwd)"
W="${2:-/tmp/agnes_music_test}"; mkdir -p "$W"; n=0; bad=0
find "$1" -path "*ogt*" -name "music*.txt" | while read -r f; do
    n=$((n+1)); "$T/ftxt2vgm" "$f" "$W/s$n.vgm" -all >/dev/null || exit 1
done
for v in "$W"/*.vgm; do
    "$T/vgm2psg" "$v" "${v%.vgm}.psg" -q || exit 1
    python3 "$H/psgcheck.py" "$v" "${v%.vgm}.psg" --header > "${v%.vgm}.log" || { echo "FAIL $v"; bad=1; }
done
[ $bad = 0 ] && echo "all PSG streams match their VGMs"
