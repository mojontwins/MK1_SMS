@echo off
rem Converts every FamiTracker text export found under MK1_NES (arg 1) to VGM and
rem PSG, and checks every PSG frame by frame against its VGM (psgcheck.py).
rem usage: run_tool_tests.bat C:\path\to\MK1_NES [workdir]
setlocal enabledelayedexpansion
if "%~1"=="" (echo usage: %~nx0 C:\path\to\MK1_NES [workdir] & exit /b 1)
set "T=%~dp0..\..\tools"
set "H=%~dp0"
set "W=%~2"
if "%W%"=="" set "W=%TEMP%\agnes_music_test"
if not exist "%W%" mkdir "%W%"
set n=0
set bad=0
for /r "%~1" %%f in (music*.txt) do (
    echo %%~dpf | find /i "ogt" >nul && (
        set /a n+=1
        "%T%\ftxt2vgm.exe" "%%f" "%W%\s!n!.vgm" -all >nul || exit /b 1
    )
)
for %%v in ("%W%\*.vgm") do (
    "%T%\vgm2psg.exe" "%%v" "%%~dpnv.psg" -q || exit /b 1
    python "%H%psgcheck.py" "%%v" "%%~dpnv.psg" --header > "%%~dpnv.log" || (echo FAIL %%v & set bad=1)
)
if !bad!==0 echo all PSG streams match their VGMs
