@echo off
rem Windows counterpart of build.sh. Phase-0 probe: z88dk native toolchain only.
rem Needs z88dk\bin on PATH and ZCCCFG=<z88dk>\lib\config.
setlocal
cd /d "%~dp0"
findstr /r /c:"compiler=" /c:"sdcc_i" /c:"reserve-regs-iy" build.bat | findstr /v /b "rem" | findstr /v "findstr" && ( echo ERROR: SDCC-related option found in build.bat & exit /b 1 )
zcc +sms -v -O3 -m probe.c bank2.c hal.asm music.asm -o probe -create-app > build.log 2>&1
set RC=%ERRORLEVEL%
type build.log | findstr /i "error appmake Adding Notice"
findstr /i "zsdcc" build.log >nul && ( echo ERROR: SDCC was invoked & exit /b 1 )
if not "%RC%"=="0" ( echo BUILD FAILED & exit /b 1 )
echo OK: no SDCC in the build log
dir probe.sms | findstr probe.sms
