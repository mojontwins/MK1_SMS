#!/bin/bash
# Builds the neslib_sms libraries with z88dk-z80asm (z88dk's native assembler).
#   lib/neslib_sms.lib          core: HAL + resource access
#   lib/neslib_sms_psglib.lib   sound adapter: PSGlib (link before neslib_sms)
#   lib/neslib_sms_nosound.lib  sound adapter: none
# Assembly-time options can be passed through, e.g.:
#   ./build_lib.sh -DHAL_SWAP_AB -DHAL_SAT_PAGE=0xDE
set -e
cd "$(dirname "$0")"
mkdir -p lib
z88dk-z80asm -mz80 -Isrc "$@" -xlib/neslib_sms.lib         src/hal_core.asm src/res_lib.asm src/banked.asm src/fast_clear_vram.asm
z88dk-z80asm -mz80 -Isrc "$@" -xlib/neslib_sms_psglib.lib  src/snd_psglib.asm src/snd_psglib_ids.asm
z88dk-z80asm -mz80 -Isrc "$@" -xlib/neslib_sms_nosound.lib src/snd_null.asm
ls -la lib
