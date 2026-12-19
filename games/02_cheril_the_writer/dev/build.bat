@echo off
rem Cheril the Writer SMS: assets + compile + 128 KB ROM.
rem Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools\build_tools.bat).
rem build.bat scroll: the scrolling version (sections from ..\sections.txt),
rem cheril_the_writer_scroll.sms.
rem Extra arguments go to the compiler, e.g. a test start (assets\levelset.h):
rem   build.bat -DTEST_SCR_INI=4 -DTEST_INI_X=7 -DTEST_INI_Y=8
setlocal
cd /d "%~dp0"
set OUT=cheril
set ROM=cheril_the_writer.sms
set VARIANT=
rem The arguments are taken whole: cmd splits %1, %2... at "=", which broke -DNAME=n
set ARGS=%*
if /i not "%~1"=="scroll" goto argdone
set OUT=cheril_scroll
set ROM=cheril_the_writer_scroll.sms
set VARIANT=-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL
set ARGS=%ARGS:~6%
:argdone
set R=..\..\..
set T=%R%\tools
set NL=%R%\neslib_sms
set RT=%R%\sms_runtime

echo == graphics
rem Sprites (common + one set per level group + streamed cells), and one
rem background set per tileset. See gfx\*.spt.
pushd ..\gfx
rem Title and cutscene pictures: screens.spt.
for %%s in (sprites font ts0 ts1 ts2 ts3 screens) do (
	..\..\..\tools\smsgfx.exe %%s.spt || exit /b 1
)
popd

echo == maps and enemies (-^> data banks)
rem Maps, unpacked (MAP_FORMAT_RAW_CHRROM): rawmapchrrom -^> data\maps.bin_map_NN.bin
rem (192 bytes per screen) + a librarian list fragment (data\maps.bin.lst) +
rem assets\maps.h (screen offsets, locks). The list is map\maplist.txt's, with
rem paths and prefixes. maxtile: the tilesets have 48 metatiles (0-47).
(
echo ../map/level0.map,6,4,15,nodecos,prefix=MAP_00
echo ../map/level1.MAP,8,3,99,fixmappy,nodecos,prefix=MAP_01
echo ../map/level2.MAP,6,4,99,nodecos,prefix=MAP_02
echo ../map/level3.map,4,6,15,nodecos,prefix=MAP_03
echo ../map/level4.MAP,6,2,99,fixmappy,nodecos,prefix=MAP_04
) > data\maps.txt
"%T%\rawmapchrrom.exe" in=data\maps.txt bin=data\maps.bin out=assets\maps.h maxtile=47 > data\maps.log || exit /b 1
find /i "warning" data\maps.log
rem Backgrounds of levels 2 and 3 (my\bgs.h): screen after screen, the same way
(
echo ../map/level0_bg.MAP,1,1,99,nodecos,prefix=BG_0
echo ../map/level3_bg.MAP,2,1,99,nodecos,prefix=BG_3
) > data\bgs.txt
"%T%\rawmapchrrom.exe" in=data\bgs.txt bin=data\bgs.bin out=data\bgs.h > data\bgs.log || exit /b 1
rem Scroll sections (build.bat scroll): ..\sections.txt -^> assets\sections.h
"%T%\sections.exe" in=..\sections.txt maps=data\maps.txt out=assets\sections.h || exit /b 1
rem Enemies + hotspots: eneexp3 bin -^> data\enemsN.bin (assets\enemsN.h: offsets, counts)
for %%e in (0 1 2 3 4) do (
	"%T%\eneexp3.exe" ..\enems\level%%e.ene assets\enems%%e.h %%e 1 gencounter bin > nul || exit /b 1
	move /y assets\enems%%e.h.bin data\enems%%e.bin > nul
)

echo == music and SFX (FamiTracker -^> SN76489 VGM -^> PSG with rate header)
rem Music: the FamiTracker text export (File ^> Export text of ogt\music.ftm).
rem A replacement made in DefleMask / Furnace goes in ..\mus\vgm\NN.vgm.
"%T%\ftxt2vgm.exe" ..\ogt\music.txt data\mus.vgm -all > data\music.log || exit /b 1
for %%n in (00 01 02 03 04) do call :song %%n || exit /b 1
rem SFX: FamiTone2's sounds.s (nsf2data of ogt\sounds.ftm) -^> one VGM per effect
"%T%\ftsfx2vgm.exe" ..\ogt\sounds.s data\fx.vgm > data\sfx.log || exit /b 1
for %%f in (data\fx_*.vgm) do call :sfx %%~nf || exit /b 1

rem Spanish texts: build.bat -DSPANISH (cstr2bin gets it too)
set TXTDEF=
echo %ARGS% | find "-DSPANISH" > nul && set TXTDEF=-D SPANISH

echo == texts (-^> data bank)
rem texts\custom_texts.h: the strings go to data\texts.bin, assets\custom_texts.h
rem keeps the rest with #defines to them (LIB_TEXTS_ADDR + offset)
"%T%\cstr2bin.exe" ..\texts\custom_texts.h data\texts.bin assets\custom_texts.h LIB_TEXTS_ADDR %TXTDEF% || exit /b 1

echo == librarian
"%T%\agnes_lib.exe" pack data\res.lst assets\res > nul || exit /b 1

echo == compile
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat > nul
zcc +sms -O3 -custom-copt-rules=..\..\..\toolchain\sccz80_shifts.rules -m -crt0=%RT%\crt0_agnes.asm -I. -I..\..\..\agnes -I%RT% -I%NL%\include -Ca-I%RT% %VARIANT% %ARGS% game.c %RT%\printer_sms.asm %RT%\general_sms.asm assets\res_index.asm -L%NL%\lib -lneslib_sms_psglib -lneslib_sms -o %OUT% -create-app || exit /b 1

echo == ROM
"%T%\agnes_lib.exe" rom %OUT%.sms assets\res %ROM% kb=128 || exit /b 1
dir %ROM%
goto :eof

:song
if exist ..\mus\vgm\%1.vgm (
	"%T%\vgm2psg.exe" ..\mus\vgm\%1.vgm data\mus_%1.psg -q || exit /b 1
) else (
	"%T%\vgm2psg.exe" data\mus_%1.vgm data\mus_%1.psg -q || exit /b 1
)
goto :eof

:sfx
if exist ..\mus\vgm\%1.vgm (
	"%T%\vgm2psg.exe" ..\mus\vgm\%1.vgm data\%1.psg -sfx 23 -q || exit /b 1
) else (
	"%T%\vgm2psg.exe" data\%1.vgm data\%1.psg -sfx 23 -q || exit /b 1
)
goto :eof
