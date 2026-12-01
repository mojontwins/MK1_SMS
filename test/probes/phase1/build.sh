#!/bin/bash
# Phase-1 probe: custom crt0 + asm HAL + librarian, 128 KB Sega-mapper ROM.
# z88dk native toolchain only (sccz80, z88dk-z80asm, appmake). Needs z88dk on PATH/ZCCCFG
# and agnes_lib (FreeBASIC) as $AGNES_LIB (default: agnes_lib on PATH).
set -e -o pipefail
cd "$(dirname "$0")"
RT=../../../sms_runtime
LIB=${AGNES_LIB:-agnes_lib}

if grep -nE 'sdcc|-compiler=|sdcc_i[xy]|reserve-regs-iy' build.sh | grep -v '^[0-9]*:#' | grep -v grep ; then
  echo "ERROR: SDCC-related option found in build.sh"; exit 1
fi

# 1. data banks + index
$LIB pack data/probe.lst data/res

# 2. fixed 32 KB: engine/game + runtime (custom crt0, no classic crt)
NL=../../../neslib_sms
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -v -O3 -m -crt0=$RT/crt0_agnes.asm -I$RT -I$NL/include -Ca-I$RT \
    probe1.c $RT/printer_sms.asm data/res_index.asm \
    -L$NL/lib -lneslib_sms_psglib -lneslib_sms \
    -o probe1 -create-app 2>&1 | tee build.log

# 3. final 128 KB ROM: fixed part + data banks + header (size code F, full checksum)
$LIB rom probe1.sms data/res probe1_128k.sms kb=128 | tee -a build.log

echo "--- tools invoked:"
grep -oE 'z88dk-[a-z0-9]+' build.log | sort | uniq -c
! grep -q 'zsdcc\|sdcc' build.log && echo "OK: no SDCC in the build log"
ls -la probe1_128k.sms
