#!/bin/bash
# Correctness test of general_sms.asm against the original C, run in the emulator.
set -e -o pipefail
cd "$(dirname "$0")"
RT=../../../../sms_runtime
NL=../../../../neslib_sms
[ -f $NL/lib/neslib_sms.lib ] || $NL/build_lib.sh > /dev/null
zcc +sms -O3 -m -crt0=$RT/crt0_agnes.asm -I$RT -I$NL/include -Ca-I$RT \
    test_general.c $RT/general_sms.asm $RT/printer_sms.asm empty_index.asm \
    -L$NL/lib -lneslib_sms_nosound -lneslib_sms \
    -o test_general -create-app
