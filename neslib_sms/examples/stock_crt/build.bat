@echo off
rem neslib_sms with z88dk's stock sms crt0. z88dk native toolchain only.
setlocal
cd /d "%~dp0"
set "NL=..\.."
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat >nul
zcc +sms -v -O3 -m -pragma-define:CRT_ORG_BSS=0xC100 -I%NL%\include ^
    hello.c res.asm -L%NL%\lib -lneslib_sms_psglib -lneslib_sms ^
    -o hello -create-app > build.log 2>&1 || ( type build.log & exit /b 1 )
findstr /i "zsdcc" build.log >nul && ( echo ERROR: SDCC was invoked & exit /b 1 )
echo OK: no SDCC in the build log
dir hello.sms | findstr hello.sms
