#!/bin/sh
# Build the AGNES-SMS music tools with FreeBASIC (fbc on PATH, or FBC=/path/to/fbc)
cd "$(dirname "$0")" || exit 1
FBC=${FBC:-fbc}
$FBC -w all vgm2psg.bas || exit 1
$FBC -w all ftxt2vgm.bas || exit 1
echo "OK: vgm2psg ftxt2vgm"
