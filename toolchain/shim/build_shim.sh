#!/bin/sh
# Builds ./fblibs/libtinfo.so.5 and the -dev style symlinks fbgfx programs need to link.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${1:-$HERE/../fblibs}
mkdir -p "$OUT"
gcc -shared -fPIC -o "$OUT/libtinfo.so.5" "$HERE/libtinfo5_shim.c" \
    -Wl,--version-script="$HERE/libtinfo5.map" -Wl,-soname,libtinfo.so.5 -ldl
# fbgfx links -lXpm -lXrandr -lgpm; runtime .so.N exist but the unversioned
# names come only with -dev packages. Symlink them if the -dev packages are missing.
L=/usr/lib/x86_64-linux-gnu
for p in "Xpm:libXpm.so.4" "Xrandr:libXrandr.so.2" "gpm:libgpm.so.2"; do
  n=${p%%:*}; f=${p#*:}
  [ -e "$L/lib$n.so" ] || { [ -e "$L/$f" ] && ln -sf "$L/$f" "$OUT/lib$n.so"; }
done
echo "Shim + link helpers in $OUT"
