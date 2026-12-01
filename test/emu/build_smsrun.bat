@echo off
rem Build smsrun.exe (headless Gearsystem) with MinGW-w64 g++ (e.g. MSYS2 or w64devkit) on PATH.
rem usage: build_smsrun.bat C:\path\to\Gearsystem
setlocal enabledelayedexpansion
if "%~1"=="" (echo usage: %~nx0 C:\path\to\Gearsystem & exit /b 1)
set "G=%~1"
set "H=%~dp0"
if not exist "%H%obj" mkdir "%H%obj"
set INC=-I"%G%\src" -I"%G%\platforms\shared\dependencies\miniz"
for %%s in ("%G%\src\*.cpp" "%G%\src\audio\*.cpp") do (
    g++ -O2 -w %INC% -c "%%s" -o "%H%obj\%%~ns.o" || exit /b 1
)
gcc -O2 -w -c "%G%\src\audio\emu2413\emu2413.c" -o "%H%obj\emu2413.o" || exit /b 1
gcc -O2 -w -c "%G%\platforms\shared\dependencies\miniz\miniz.c" -o "%H%obj\miniz.o" || exit /b 1
g++ -O2 -w %INC% "%H%smsrun.cpp" "%H%obj\*.o" -o "%H%smsrun.exe" || exit /b 1
echo OK: %H%smsrun.exe
