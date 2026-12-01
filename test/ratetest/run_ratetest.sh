#!/bin/sh
# PAL/NTSC rate test: builds test ROMs for a 60 Hz and a 50 Hz version of one
# FamiTracker song, runs each 30 s on emulated NTSC and PAL consoles, and checks
# the recorded PSG writes against the source VGM (timing within one frame, no drift).
# needs: z88dk (zcc on PATH, ZCCCFG set), ../emu/smsrun, python3, tools built.
# usage: run_ratetest.sh music.txt [track]
[ -n "$1" ] || { echo "usage: $0 music.txt [track]"; exit 1; }
H="$(cd "$(dirname "$0")" && pwd)"; T="$H/../../tools"; E="$H/../emu/smsrun"; S="$H/../../neslib_sms/src"
cd "$H" || exit 1
TR=${2:-0}; rc=0
"$T/ftxt2vgm" "$1" src60.vgm -t "$TR" -ntsc >/dev/null || exit 1
"$T/ftxt2vgm" "$1" src50.vgm -t "$TR" -pal  >/dev/null || exit 1
"$T/ftxt2vgm" "$1" sfx.vgm -t "$TR" -sfx -map --23 >/dev/null || exit 1
"$T/vgm2psg" sfx.vgm sfx.psg -sfx 23 -q || exit 1
for hz in 60 50; do
    "$T/vgm2psg" src$hz.vgm tune.psg -q || exit 1
    zcc +sms -O2 main.c data.asm "$S/snd_psglib.asm" -o rt$hz.sms || exit 1
    python3 -c "import sys;f=sys.argv[1];d=open(f,'rb').read();open(f,'wb').write(d+b'\xff'*(32768-len(d)%32768 if len(d)%32768 else 0))" rt$hz.sms
    for m in ntsc pal; do
        [ $m = pal ] && n=1500 || n=1800
        "$E" rt$hz.sms $n $m rec${hz}_$m.vgm rec${hz}_$m.wav >/dev/null 2>&1 || exit 1
        echo "== $hz Hz tune on $m console"
        python3 "$H/../music/emucheck.py" src$hz.vgm rec${hz}_$m.vgm 28 || rc=1
    done
done
exit $rc
