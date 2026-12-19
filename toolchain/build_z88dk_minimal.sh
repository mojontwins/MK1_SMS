#!/bin/bash
# How z88dk was built for this study (Linux, no root packages needed beyond gcc/g++/make/bison/perl).
# Builds only the native toolchain pieces the SMS port needs plus the sms libraries.
#   - z88dk-sccz80, z88dk-z80asm, zcc, z88dk-appmake, z88dk-ucpp, z88dk-copt, z88dk-zpragma,
#     z88dk-z80nm, z88dk-ticks, z88dk-lib
#   - libsrc with TARGETS=sms  (sms_clib.lib, ndos.lib, z80_crt0.lib, math libs, ...)
# zsdcc/SDCC is NOT built (by design).
# usage: build_z88dk_minimal.sh <dir to clone into>
set -e
D=${1:?dir}
HERE="$(cd "$(dirname "$0")" && pwd)"	# before the cd below: $0 may be relative
git clone --depth 1 --recursive --shallow-submodules https://github.com/z88dk/z88dk "$D"
cd "$D"
# appmake links libgmp only for the TI-83+/84+ flash-app signer (ti8xk.c).
# If libgmp-dev is unavailable, stub it (does not affect +sms):
if ! echo '#include <gmp.h>' | gcc -E - >/dev/null 2>&1; then
  mv src/appmake/ti8xk.c src/appmake/ti8xk.c.needs-gmp
  cat > src/appmake/ti8xk.c <<'STUB'
#include "appmake.h"
option_t ti8xk_options[] = { { 0, NULL, NULL, OPT_NONE, NULL } };
int ti8xk_exec(char *target) { fprintf(stderr, "ti8xk disabled in this build (no GMP)\n"); return -1; }
STUB
  APPMAKE_LDFLAGS="LDFLAGS="
fi
# Optional: fix sccz80's char+char integer promotion (patches/0003, see FINDINGS).
# Pass PATCH_SCCZ80=1 to apply it before building.
if [ "${PATCH_SCCZ80:-0}" = 1 ]; then
  patch -p1 < "$HERE/patches/0003-sccz80-char-arith-integer-promotion.patch"
fi
make -j"$(nproc)" bin/z88dk-copt bin/z88dk-ucpp bin/z88dk-sccz80 bin/z88dk-z80asm bin/zcc \
     bin/z88dk-zpragma bin/z88dk-z80nm bin/z88dk-ticks bin/z88dk-lib
make -j"$(nproc)" bin/z88dk-appmake ${APPMAKE_LDFLAGS:-}
export PATH="$PWD/bin:$PATH" ZCCCFG="$PWD/lib/config"
make -C libsrc -j"$(nproc)" TARGETS=sms
make -C libsrc install TARGETS=sms
echo
echo "Done. Use:  export PATH=$PWD/bin:\$PATH ZCCCFG=$PWD/lib/config"
echo "Test:      echo 'void main(void){while(1);}' > t.c && zcc +sms t.c -o t -create-app"
