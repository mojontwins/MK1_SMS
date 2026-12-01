#!/bin/sh
# Phase-0 probe build: z88dk native toolchain ONLY (sccz80 + z88dk-z80asm + appmake).
# Requires z88dk's bin/ on PATH and ZCCCFG pointing at z88dk/lib/config.
set -e
cd "$(dirname "$0")"

# Guard: refuse anything that would bring SDCC in.
if grep -nE 'sdcc|-compiler=|sdcc_i[xy]|reserve-regs-iy' build.sh | grep -v '^[0-9]*:#' | grep -v 'grep' ; then
  echo "ERROR: SDCC-related option found in build.sh"; exit 1
fi

zcc +sms -v -O3 -m \
    probe.c bank2.c hal.asm music.asm \
    -o probe -create-app 2>&1 | tee build.log

# Proof of toolchain: list the tools zcc actually invoked
echo "--- tools invoked:"
grep -oE 'z88dk-[a-z0-9]+' build.log | sort | uniq -c
! grep -q 'zsdcc\|sdcc' build.log && echo "OK: no SDCC in the build log"
ls -la probe.sms
