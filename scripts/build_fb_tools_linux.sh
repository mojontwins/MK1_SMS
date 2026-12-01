#!/bin/bash
# Build every AGNES FreeBASIC conversion tool natively on Linux.
#
# Usage: build_fb_tools.sh <FreeBASIC dir> <MK1_NES/src/utils dir> <output dir>
#   e.g. build_fb_tools.sh ~/FreeBASIC-1.10.1-linux-x86_64 ~/MK1_NES/src/utils ~/agnes-tools
#
# What it does (the original utils dir is never modified):
#   1. copies *.bas/*.bi into <output dir>
#   2. pnginterface.bas: picks the libpng 1.6 header on Linux (fixes the runtime
#      "png_create_read_struct() failed" caused by the bundled 1.2.53 header)
#   3. namgen/chrview/ponedor: swaps the Windows-only fbpng.bi for fbpng_compat.bi
#   4. compiles each tool with the module list it actually needs
#   5. writes one log per tool to <output dir>/logs
set -u
FB=${1:?FreeBASIC dir}; SRC=${2:?utils dir}; OUT=${3:?output dir}
HERE=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$OUT/logs"
cp "$SRC"/*.bas "$SRC"/*.bi "$OUT"/
cp "$HERE/tools/fbpng_compat.bas" "$HERE/tools/fbpng_compat.bi" "$OUT"/

# libtinfo.so.5 shim + link helpers (only if fbc can't start on its own)
LIBS="$OUT/fblibs"
if ! "$FB/bin/fbc" --version >/dev/null 2>&1; then
  "$HERE/shim/build_shim.sh" "$LIBS" >/dev/null
fi
mkdir -p "$LIBS"
FBC=(env LD_LIBRARY_PATH="$LIBS" "$FB/bin/fbc" -p "$LIBS")

cd "$OUT"
patch -s -p1 < "$HERE/patches/0001-pnginterface-libpng16-on-linux.patch"
# SMS: per-map binaries + librarian list fragment from the CHR-ROM map tools
patch -s -p1 < "$HERE/patches/0002-rle44mapchrrom-platform-sms.patch"
patch -s -p1 < "$HERE/patches/0002-rle53mapchrrom-platform-sms.patch"
# SMS: the bank librarian (new tool)
cp "$HERE/tools/agnes_lib.bas" .
for t in namgen chrview ponedor; do
  sed -i 's/#include "fbpng.bi"/#include "fbpng_compat.bi"/' $t.bas
done

# tool -> extra modules it needs (order matters little; fbc links all of them)
declare -A MODS=(
  [mkts]="cmdlineparser.bas mtparser.bas pnginterface.bas -l png"
  [namgen]="cmdlineparser.bas mtparser.bas pnginterface.bas fbpng_compat.bas -l png"
  [ponedor]="cmdlineparser.bas mtparser.bas pnginterface.bas fbpng_compat.bas bmp.bas gui.bas -l png"
  [chrview]="pnginterface.bas fbpng_compat.bas gui.bas -l png"
  [eneexp3]="cmdlineparser.bas"
  [rle53mapMK1]="cmdlineparser.bas"
  [rle44mapMK1]="cmdlineparser.bas"
  [rle53mapchrrom]="cmdlineparser.bas mtparser.bas"
  [rle44mapchrrom]="cmdlineparser.bas mtparser.bas"
  [mapcnvnes2]="cmdlineparser.bas"
  [fillto]="cmdlineparser.bas"
  [pencompiler]="cmdlineparser.bas mtparser.bas"
  [mscmk1]="cmdlineparser.bas mtparser.bas"
  [binpaster]="cmdlineparser.bas mtparser.bas"
  [agnes_lib]=""
)
ok=0; fail=0
for t in "${!MODS[@]}"; do
  [ -f "$t.bas" ] || continue
  # gui.bas may not exist as a module (gui.bi can be header-only); drop it if absent
  m=${MODS[$t]}; [ -f gui.bas ] || m=${m//gui.bas/}
  if [[ " $m " == *" gui.bas "* || "$t" == chrview || "$t" == ponedor ]] && [ ! -f gui.bas ]; then
    echo "SKIP  $t  (needs gui.bas - Lothar Schirm's 'Simple GUI' - not in the MK1_NES repo)"; continue
  fi
  if "${FBC[@]}" $t.bas $m >logs/$t.log 2>&1 && [ -x $t ]; then
    echo "OK    $t"; ok=$((ok+1))
  else
    echo "FAIL  $t  (see logs/$t.log)"; fail=$((fail+1))
  fi
done | sort
echo "Logs in $OUT/logs"
