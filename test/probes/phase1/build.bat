@echo off
rem Windows counterpart of build.sh.
rem Phase-1 probe: custom crt0 + asm HAL + librarian, 128 KB Sega-mapper ROM.
rem z88dk native toolchain only (sccz80, z88dk-z80asm, appmake). Needs z88dk\bin on
rem PATH, ZCCCFG=<z88dk>\lib\config, and agnes_lib.exe on PATH or in AGNES_LIB.
setlocal
cd /d "%~dp0"
set "RT=..\..\..\sms_runtime"
if "%AGNES_LIB%"=="" set "AGNES_LIB=agnes_lib.exe"

findstr /r /c:"compiler=" /c:"sdcc_i" /c:"reserve-regs-iy" build.bat | findstr /v /b "rem" | findstr /v "findstr" && ( echo ERROR: SDCC-related option found in build.bat & exit /b 1 )

rem 1. data banks + index
"%AGNES_LIB%" pack data\probe.lst data\res || exit /b 1

rem 2. fixed 32 KB: game + runtime (custom crt0, no classic crt)
set "NL=..\..\..\neslib_sms"
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat >nul
zcc +sms -v -O3 -m -crt0=%RT%\crt0_agnes.asm -I%RT% -I%NL%\include -Ca-I%RT% ^
    probe1.c %RT%\printer_sms.asm data\res_index.asm ^
    -L%NL%\lib -lneslib_sms_psglib -lneslib_sms ^
    -o probe1 -create-app > build.log 2>&1 || ( type build.log & echo BUILD FAILED & exit /b 1 )

rem 3. final 128 KB ROM: fixed part + data banks + header (size code F, full checksum)
"%AGNES_LIB%" rom probe1.sms data\res probe1_128k.sms kb=128 || exit /b 1

findstr /i "zsdcc" build.log >nul && ( echo ERROR: SDCC was invoked & exit /b 1 )
echo OK: no SDCC in the build log
dir probe1_128k.sms | findstr probe1_128k
