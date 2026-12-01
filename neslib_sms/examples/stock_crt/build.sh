#!/bin/bash
# neslib_sms with z88dk's stock sms crt0. z88dk native toolchain only.
set -e -o pipefail
cd "$(dirname "$0")"
NL=../..
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -v -O3 -m -pragma-define:CRT_ORG_BSS=0xC100 -I$NL/include \
    hello.c res.asm -L$NL/lib -lneslib_sms_psglib -lneslib_sms \
    -o hello -create-app 2>&1 | tee build.log | grep -iE "error|warning" || true
! grep -q 'zsdcc' build.log && echo "OK: no SDCC in the build log"
ls -la hello.sms
