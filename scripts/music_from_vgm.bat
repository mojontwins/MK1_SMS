@echo off
rem DefleMask / Furnace / any SN76489 .vgm or .vgz -> PSGlib .psg (with rate header).
rem usage: music_from_vgm.bat dir_or_file [vgm2psg options]
rem   music:  music_from_vgm.bat music
rem   SFX:    music_from_vgm.bat sfx -sfx 23      (keep only channels 2 and noise)
setlocal
if "%~1"=="" (echo usage: %~nx0 dir_or_file [vgm2psg options] & exit /b 1)
set "T=%~dp0..\tools"
set "SRC=%~1"
shift
if exist "%SRC%\*" (
    for %%f in ("%SRC%\*.vgm" "%SRC%\*.vgz") do (
        "%T%\vgm2psg.exe" "%%f" "%%~dpnf.psg" -q %1 %2 %3 %4 %5 %6 %7 %8 %9 || exit /b 1
        echo %%~nf.psg
    )
) else (
    "%T%\vgm2psg.exe" "%SRC%" "%~dpn1.psg" -q %1 %2 %3 %4 %5 %6 %7 %8 %9 || exit /b 1
)
