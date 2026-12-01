@echo off
rem Sgt. Helmet SMS: assets + compile + 128 KB ROM.
rem Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools\build_tools.bat).
setlocal
cd /d "%~dp0"
set R=..\..\..
set T=%R%\tools
set NL=%R%\neslib_sms
set RT=%R%\sms_runtime

echo == graphics
pushd ..\gfx
..\..\..\tools\smsgfx.exe gfx.spt || exit /b 1
popd

echo == maps and enemies (map_def -^> assets)
for %%m in (0 1 2) do "%T%\rle44mapMK1.exe" ..\map_def\map%%m.map assets\map%%m.h 1 24 15 %%m 1 scrsizes nodecos cwithheader > nul || exit /b 1
for %%e in (0 1 2 3 4) do "%T%\eneexp3.exe" ..\map_def\enems%%e.ene assets\enems%%e.h %%e 1 > nul || exit /b 1

echo == music (FamiTracker text -^> VGM -^> PSG with rate header)
"%T%\ftxt2vgm.exe" ..\ogt\music.txt data\mus.vgm -all > nul || exit /b 1
for %%f in (data\mus_0?.vgm) do "%T%\vgm2psg.exe" "%%f" "%%~dpnf.psg" -q || exit /b 1

echo == librarian
"%T%\agnes_lib.exe" pack data\res.lst assets\res > nul || exit /b 1

echo == compile
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat > nul
zcc +sms -O3 -m -crt0=%RT%\crt0_agnes.asm -I. -I%RT% -I%NL%\include -Ca-I%RT% game.c %RT%\printer_sms.asm %RT%\general_sms.asm assets\res_index.asm -L%NL%\lib -lneslib_sms_psglib -lneslib_sms -o helmet -create-app || exit /b 1

echo == ROM
"%T%\agnes_lib.exe" rom helmet.sms assets\res sgt_helmet.sms kb=128 || exit /b 1
dir sgt_helmet.sms
