@echo off
rem Windows counterpart of build_smsshot.sh: builds smsshot.exe (headless
rem Gearsystem test harness) with a MinGW g++ (w64devkit / MSYS2 mingw64).
rem Gearsystem (GPL-3.0) is not included: clone https://github.com/drhelius/Gearsystem
rem Usage: build_smsshot.bat <Gearsystem checkout> [out dir]
setlocal enabledelayedexpansion
if "%~1"=="" ( echo usage: build_smsshot.bat ^<Gearsystem dir^> [out dir] & exit /b 1 )
set "GS=%~f1"
set "OUT=%~2"
if "%OUT%"=="" set "OUT=."
set "G=%GS%\src"
set "M=%GS%\platforms\shared\dependencies\miniz"
set "T=%TEMP%\smsshot_build"
if not exist "%T%" mkdir "%T%"
gcc -O2 -w -c "%M%\miniz.c" -o "%T%\miniz.o" || exit /b 1
for /r "%G%\audio" %%c in (*.c) do gcc -O2 -w -I"%G%\audio" -I"%%~dpc" -c "%%c" -o "%T%\%%~nc.o" || exit /b 1
set "CPPS="
for %%c in ("%G%\*.cpp" "%G%\audio\*.cpp") do set "CPPS=!CPPS! "%%~c""
g++ -O2 -std=c++17 -w -I"%G%" -I"%G%\audio" -I"%M%" "%~dp0smsshot.cpp" !CPPS! "%T%\*.o" -o "%OUT%\smsshot.exe" || exit /b 1
echo built %OUT%\smsshot.exe
