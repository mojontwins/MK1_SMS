@echo off
rem Sgt. Helmet SMS asset viewer. Needs z88dk (zcc on PATH, ZCCCFG set) and smsgfx built.
setlocal
cd /d "%~dp0"
set R=..\..\..
set NL=%R%\neslib_sms
set RT=%R%\sms_runtime
pushd ..\gfx
..\..\..\tools\smsgfx.exe gfx.spt || exit /b 1
popd
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat > nul
zcc +sms -O3 -m -crt0=%RT%\crt0_agnes.asm -I%RT% -I%NL%\include -Ca-I%RT% viewer.c data.asm %RT%\printer_sms.asm -L%NL%\lib -lneslib_sms_nosound -lneslib_sms -o viewer -create-app || exit /b 1
dir viewer.sms
