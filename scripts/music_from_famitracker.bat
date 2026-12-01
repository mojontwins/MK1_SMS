@echo off
rem FamiTracker text export -> one VGM + one PSGlib .psg (with rate header) per track.
rem usage: music_from_famitracker.bat music.txt outdir [ftxt2vgm options, e.g. -pal -trivol 2]
rem output: outdir\music_00.vgm, outdir\music_00.psg, ...
setlocal
if "%~2"=="" (echo usage: %~nx0 music.txt outdir [ftxt2vgm options] & exit /b 1)
set "T=%~dp0..\tools"
set "IN=%~1"
set "OUT=%~2"
shift
shift
if not exist "%OUT%" mkdir "%OUT%"
"%T%\ftxt2vgm.exe" "%IN%" "%OUT%\music.vgm" -all %1 %2 %3 %4 %5 %6 %7 %8 %9 || exit /b 1
for %%f in ("%OUT%\music_*.vgm") do (
    "%T%\vgm2psg.exe" "%%f" "%%~dpnf.psg" -q || exit /b 1
    echo %%~nf.psg
)
