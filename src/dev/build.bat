@echo off
rem MK1_SMS template: assets + compile + 128 KB ROM.
rem Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools\build_tools.bat).
rem build.bat scroll: the scrolling version (sections from ..\sections.txt), lala_scroll.sms.
rem Extra arguments go to the compiler, e.g. a test start (assets\levelset.h):
rem   build.bat -DTEST_SCR_INI=4 -DTEST_INI_X=7 -DTEST_INI_Y=8
rem (cmd splits arguments at "=", so they are taken whole from %*)
setlocal
set GAME=lala
set VARIANT=
set ARGS=%*
if /i not "%~1"=="scroll" goto argdone
set GAME=%GAME%_scroll
set VARIANT=-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL
set ARGS=%ARGS:~6%
:argdone

cd /d "%~dp0"
rem The MK1_SMS folder: this game may be in src\ or in games\<name>\
set R=..\..
if not exist %R%\agnes set R=..\..\..
if not exist %R%\agnes (
	echo MK1_SMS not found: put the game in MK1_SMS\games\
	exit /b 1
)
set T=%R%\tools
set NL=%R%\neslib_sms
set RT=%R%\sms_runtime
if not exist data mkdir data

echo == graphics
pushd ..\gfx
..\dev\%T%\smsgfx.exe gfx.spt || exit /b 1
popd

echo == map, enemies and hotspots
set APOR=..\map\level0.apor
rem Legacy (Mappy + Ponedor, ..\legacy): uncomment these two lines to use them instead of Aportador
rem set APOR=data\legacy.apor
rem %T%\apor2sms\apor2sms.exe --new %APOR% --map-in ..\legacy\level0.map --ene-in ..\legacy\level0.ene --behs-in ..\legacy\behs.txt || exit /b 1
rem Aportador project -^> map, enemies + hotspots, tile behaviours, sizes (assets\level0.h). 15 = the lock tile
%T%\apor2sms\apor2sms.exe %APOR% --map data\level0.map --maplist data\maps.txt 15 MAP_00 --ene data\level0.ene --behs assets\behs.h behs0 --header assets\level0.h LEVEL0 || exit /b 1
%T%\rawmapchrrom.exe in=data\maps.txt bin=data\maps.bin out=assets\maps.h maxtile=47 || exit /b 1
if not "%VARIANT%"=="" %T%\sections.exe in=..\sections.txt maps=data\maps.txt out=assets\sections.h || exit /b 1
%T%\eneexp3.exe data\level0.ene assets\enems0.h 0 1 gencounter bin > nul || exit /b 1
move /y assets\enems0.h.bin data\enems0.bin > nul

echo == music and SFX
%T%\ftxt2vgm.exe ..\ogt\music.txt data\mus.vgm -all > data\music.log || exit /b 1
for %%n in (00 04) do %T%\vgm2psg.exe data\mus_%%n.vgm data\mus_%%n.psg -q || exit /b 1
%T%\ftsfx2vgm.exe ..\ogt\sounds.s data\fx.vgm > data\sfx.log || exit /b 1
for %%f in (data\fx_*.vgm) do %T%\vgm2psg.exe %%f data\%%~nf.psg -sfx 23 -q || exit /b 1

echo == librarian
%T%\agnes_lib.exe pack res.lst assets\res > data\pack.log || (type data\pack.log & exit /b 1)

echo == compile
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat > nul
zcc +sms -O3 -custom-copt-rules=%R%\toolchain\sccz80_shifts.rules -m -crt0=%RT%\crt0_agnes.asm -I. -I%R%\agnes -I%RT% -I%NL%\include -Ca-I%RT% %VARIANT% %ARGS% game.c %RT%\printer_sms.asm %RT%\general_sms.asm assets\res_index.asm -L%NL%\lib -lneslib_sms_psglib -lneslib_sms -o %GAME% -create-app || exit /b 1

echo == ROM
move /y %GAME%.sms %GAME%.tmp > nul
%T%\agnes_lib.exe rom %GAME%.tmp assets\res %GAME%.sms kb=128 || exit /b 1
del %GAME%.tmp
