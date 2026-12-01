#!/bin/sh
# Sgt. Helmet SMS asset viewer. Needs z88dk (zcc on PATH, ZCCCFG set) and smsgfx built.
set -e
cd "$(dirname "$0")"
R=../../..
NL=$R/neslib_sms; RT=$R/sms_runtime
( cd ../gfx && ../../../tools/smsgfx gfx.spt )
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -O3 -m -crt0=$RT/crt0_agnes.asm -I$RT -I$NL/include -Ca-I$RT \
    viewer.c data.asm $RT/printer_sms.asm \
    -L$NL/lib -lneslib_sms_nosound -lneslib_sms \
    -o viewer -create-app
ls -la viewer.sms
