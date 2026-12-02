@echo off
rem Builds the neslib_sms libraries with z88dk-z80asm (z88dk's native assembler).
rem   lib\neslib_sms.lib          core: HAL + resource access
rem   lib\neslib_sms_psglib.lib   sound adapter: PSGlib (link before neslib_sms)
rem   lib\neslib_sms_nosound.lib  sound adapter: none
rem Assembly-time options can be passed through, e.g.:
rem   build_lib.bat -DHAL_SWAP_AB -DHAL_SAT_PAGE=0xDE
setlocal
cd /d "%~dp0"
if not exist lib mkdir lib
z88dk-z80asm -mz80 -Isrc %* -xlib\neslib_sms.lib         src\hal_core.asm src\res_lib.asm src\banked.asm src\fast_clear_vram.asm || exit /b 1
z88dk-z80asm -mz80 -Isrc %* -xlib\neslib_sms_psglib.lib  src\snd_psglib.asm src\snd_psglib_ids.asm || exit /b 1
z88dk-z80asm -mz80 -Isrc %* -xlib\neslib_sms_nosound.lib src\snd_null.asm || exit /b 1
dir lib
