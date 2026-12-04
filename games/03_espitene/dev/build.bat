@echo off
rem Espitene SMS: assets + compile + 256 KB ROM (the scrolling version: sections
rem from ..\sections.txt).
rem Needs: z88dk (zcc on PATH, ZCCCFG set), the MK1_SMS tools built (tools\build_tools.bat).
rem Extra arguments go to the compiler, e.g. a test start (assets\levelset.h):
rem   build.bat -DTEST_LEVEL=3 -DTEST_SCR_INI=4 -DTEST_INI_X=7 -DTEST_INI_Y=8
setlocal
cd /d "%~dp0"
set OUT=espitene
set ROM=espitene.sms
set VARIANT=-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL
set ARGS=
:argloop
if "%~1"=="" goto argdone
set ARGS=%ARGS% %1
shift
goto argloop
:argdone
set R=..\..\..
set T=%R%\tools
set NL=%R%\neslib_sms
set RT=%R%\sms_runtime
if not exist data mkdir data

echo == graphics
rem Sprites (common + one set per level group + streamed cells), the font, one
rem background set per tileset, the pictures and the text screens' font. See
rem gfx\*.spt (and gfx\nes\nes2sms.py, which made the tileset pictures).
pushd ..\gfx
for %%s in (sprites font ts0 ts1 ts2 ts3 ts4 ts4b ts5 ts5b title cuts0 cuts1 cuts2 textscr) do (
	..\..\..\tools\smsgfx.exe %%s.spt || exit /b 1
)
popd

echo == maps and enemies (-^> data banks)
rem Maps, unpacked (MAP_FORMAT_RAW_CHRROM): rawmapchrrom -^> data\maps.bin_map_NN.bin
rem (192 bytes per screen) + a librarian list fragment (data\maps.bin.lst) +
rem assets\maps.h (screen offsets). The list is map\maplist.txt's, with paths.
rem maxtile: the maps use metatiles 0..15 (my\map_renderer_customization.h
rem adds the rest).
if exist data\maps.txt del data\maps.txt
for /f "usebackq delims=" %%l in ("..\map\maplist.txt") do echo ../map/%%l>> data\maps.txt
"%T%\rawmapchrrom.exe" in=data\maps.txt bin=data\maps.bin out=assets\maps.h maxtile=15 > data\maps.log || exit /b 1
find /i "warning" data\maps.log
rem Scroll sections: ..\sections.txt -^> assets\sections.h
"%T%\sections.exe" in=..\sections.txt maps=data\maps.txt out=assets\sections.h || exit /b 1
rem Enemies + hotspots: eneexp3 bin -^> data\enemsNN.bin (assets\enemsNN.h: offsets, counts)
for %%e in (00 01 02 10 11 12 20 21 22 30 31 32 40 41 42 50 51 52) do (
	"%T%\eneexp3.exe" ..\enems\level%%e.ene assets\enems%%e.h %%e 1 gencounter bin > nul || exit /b 1
	move /y assets\enems%%e.h.bin data\enems%%e.bin > nul
)

echo == music and SFX (FamiTracker -^> SN76489 VGM -^> PSG with rate header)
rem Music: the FamiTracker text export (File ^> Export text of ogt\music.ftm).
rem A replacement made in DefleMask / Furnace goes in ..\mus\vgm\NN.vgm.
"%T%\ftxt2vgm.exe" ..\ogt\music.txt data\mus.vgm -all > data\music.log || exit /b 1
for %%n in (00 01 02 03 04 05 06) do call :song %%n || exit /b 1
rem SFX: FamiTone2's sounds.s (nsf2data of ogt\sounds.ftm) -^> one VGM per effect
"%T%\ftsfx2vgm.exe" ..\ogt\sounds.s data\fx.vgm > data\sfx.log || exit /b 1
for %%f in (data\fx_*.vgm) do call :sfx %%~nf || exit /b 1

echo == texts (-^> data bank)
rem texts\custom_texts.h: the strings go to data\texts.bin, assets\custom_texts.h
rem keeps the rest with #defines to them (LIB_TEXTS_ADDR + offset)
"%T%\cstr2bin.exe" ..\texts\custom_texts.h data\texts.bin assets\custom_texts.h LIB_TEXTS_ADDR || exit /b 1

echo == librarian
"%T%\agnes_lib.exe" pack res.lst assets\res > nul || exit /b 1

echo == compile
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat > nul
zcc +sms -O3 -custom-copt-rules=..\..\..\toolchain\sccz80_shifts.rules -m -crt0=%RT%\crt0_agnes.asm -I. -I..\..\..\agnes -I%RT% -I%NL%\include -Ca-I%RT% %VARIANT% %ARGS% game.c %RT%\printer_sms.asm %RT%\general_sms.asm assets\res_index.asm -L%NL%\lib -lneslib_sms_psglib -lneslib_sms -o %OUT% -create-app || exit /b 1

echo == ROM
"%T%\agnes_lib.exe" rom %OUT%.sms assets\res %ROM% kb=256 || exit /b 1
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
