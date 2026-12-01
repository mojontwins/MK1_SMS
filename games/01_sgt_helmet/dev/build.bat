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

echo == music and SFX (CPC WYZ -^> SN76489 VGM -^> PSG with rate header)
z88dk-z80asm -b -o=data\wyz.bin ..\mus\wyz_wrap.asm || exit /b 1
set n=0
for %%s in (00_title 01_ingamea 02_gover 03_ingameb 04_sclear) do call :song %%s || exit /b 1
for %%n in (00 01 02 03 04 05 06 07 08 09 10 11 12 13 14) do call :sfx %%n || exit /b 1

echo == librarian
"%T%\agnes_lib.exe" pack data\res.lst assets\res > nul || exit /b 1

echo == compile
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat > nul
zcc +sms -O3 -m -crt0=%RT%\crt0_agnes.asm -I. -I%RT% -I%NL%\include -Ca-I%RT% game.c %RT%\printer_sms.asm %RT%\general_sms.asm assets\res_index.asm -L%NL%\lib -lneslib_sms_psglib -lneslib_sms -o helmet -create-app || exit /b 1

echo == ROM
"%T%\agnes_lib.exe" rom helmet.sms assets\res sgt_helmet.sms kb=128 || exit /b 1
dir sgt_helmet.sms
goto :eof

:song
"%T%\wyz2vgm.exe" data\wyz.bin ..\cpc\mus\%1.mus data\wyz_0%n%.vgm > nul || exit /b 1
"%T%\vgm2psg.exe" data\wyz_0%n%.vgm data\wyz_0%n%.psg -q || exit /b 1
set /a n=n+1
goto :eof

:sfx
set /a fx=1%1-100
"%T%\wyz2vgm.exe" data\wyz.bin -sfx %fx% data\fx_%1.vgm > nul || exit /b 1
"%T%\vgm2psg.exe" data\fx_%1.vgm data\fx_%1.psg -sfx 23 -q || exit /b 1
goto :eof
