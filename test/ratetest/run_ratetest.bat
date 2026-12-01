@echo off
rem PAL/NTSC rate test: builds test ROMs for a 60 Hz and a 50 Hz version of one
rem FamiTracker song, runs each 30 s on emulated NTSC and PAL consoles, and checks
rem the recorded PSG writes against the source VGM (timing within one frame, no drift).
rem needs: z88dk (zcc on PATH, ZCCCFG set), ..\emu\smsrun.exe, python, tools built.
rem usage: run_ratetest.bat music.txt [track]
setlocal enabledelayedexpansion
if "%~1"=="" (echo usage: %~nx0 music.txt [track] & exit /b 1)
set "H=%~dp0"
set "T=%H%..\..\tools"
set "E=%H%..\emu\smsrun.exe"
set "S=%H%..\..\neslib_sms\src"
set "TR=%~2"
if "%TR%"=="" set TR=0
set rc=0
pushd "%H%"
"%T%\ftxt2vgm.exe" "%~1" src60.vgm -t %TR% -ntsc >nul || exit /b 1
"%T%\ftxt2vgm.exe" "%~1" src50.vgm -t %TR% -pal >nul || exit /b 1
"%T%\ftxt2vgm.exe" "%~1" sfx.vgm -t %TR% -sfx -map --23 >nul || exit /b 1
"%T%\vgm2psg.exe" sfx.vgm sfx.psg -sfx 23 -q || exit /b 1
for %%z in (60 50) do (
    "%T%\vgm2psg.exe" src%%z.vgm tune.psg -q || exit /b 1
    call zcc +sms -O2 main.c data.asm "%S%\snd_psglib.asm" -o rt%%z.sms || exit /b 1
    python -c "import sys;f=sys.argv[1];d=open(f,'rb').read();open(f,'wb').write(d+b'\xff'*(32768-len(d)%%32768 if len(d)%%32768 else 0))" rt%%z.sms
    for %%m in (ntsc pal) do (
        if "%%m"=="pal" (set n=1500) else (set n=1800)
        "%E%" rt%%z.sms !n! %%m rec%%z_%%m.vgm rec%%z_%%m.wav >nul 2>&1 || exit /b 1
        echo == %%z Hz tune on %%m console
        python "%H%..\music\emucheck.py" src%%z.vgm rec%%z_%%m.vgm 28 || set rc=1
    )
)
popd
exit /b %rc%
