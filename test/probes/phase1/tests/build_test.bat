@echo off
rem Windows counterpart of build_test.sh.
rem Correctness test of general_sms.asm against the original C, run in the emulator
rem (smsshot test_general.sms 1500 out 1500, then read _bad[] from the RAM dump).
setlocal
cd /d "%~dp0"
set "RT=..\..\..\..\sms_runtime"
set "NL=..\..\..\..\neslib_sms"
if not exist %NL%\lib\neslib_sms.lib call %NL%\build_lib.bat >nul
zcc +sms -O3 -m -crt0=%RT%\crt0_agnes.asm -I%RT% -I%NL%\include -Ca-I%RT% ^
    test_general.c %RT%\general_sms.asm %RT%\printer_sms.asm empty_index.asm ^
    -L%NL%\lib -lneslib_sms_nosound -lneslib_sms ^
    -o test_general -create-app || exit /b 1
echo built test_general.sms
