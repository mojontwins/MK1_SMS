#!/bin/sh
# Build the MK1_SMS FreeBASIC tools (fbc on PATH, or FBC=/path/to/fbc).
# Linux needs libpng (1.6) for smsgfx; if fbc can't start, see toolchain/shim.
# apor2sms (Aportador projects) is C++: g++ on PATH, or CXX=...
# Extra fbc options (e.g. -p <shimdir>) can be passed in FBCOPT.
cd "$(dirname "$0")" || exit 1
FBC=${FBC:-fbc}
$FBC -w all $FBCOPT vgm2psg.bas || exit 1
$FBC -w all $FBCOPT ftxt2vgm.bas || exit 1
$FBC -w all $FBCOPT ftsfx2vgm.bas || exit 1
$FBC -w all $FBCOPT cstr2bin.bas || exit 1
$FBC -w all $FBCOPT agnes_lib.bas || exit 1
$FBC -w all $FBCOPT smsgfx.bas pnginterface.bas -x smsgfx || exit 1
$FBC -w all $FBCOPT cpcmap2sms.bas || exit 1
$FBC $FBCOPT rle44mapMK1.bas || exit 1
$FBC $FBCOPT eneexp3.bas || exit 1
$FBC $FBCOPT pencompiler.bas mtparser.bas || exit 1
$FBC -w all $FBCOPT wyz2vgm.bas || exit 1
$FBC -w all $FBCOPT ftxt2dmf.bas || exit 1
$FBC $FBCOPT rle44mapchrrom.bas cmdlineparser.bas mtparser.bas || exit 1
$FBC -w all $FBCOPT rawmapchrrom.bas cmdlineparser.bas mtparser.bas || exit 1
$FBC -w all $FBCOPT sections.bas cmdlineparser.bas -x sections || exit 1
CXX=${CXX:-g++}
$CXX -std=c++17 -O2 -Iaportador/src apor2sms/apor2sms.cpp aportador/src/project.cpp aportador/src/json.cpp aportador/src/base64.cpp -o apor2sms/apor2sms || exit 1
echo "OK: apor2sms vgm2psg ftxt2vgm ftsfx2vgm cstr2bin agnes_lib smsgfx cpcmap2sms rle44mapMK1 eneexp3 wyz2vgm rle44mapchrrom rawmapchrrom ftxt2dmf sections pencompiler"
