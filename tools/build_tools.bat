@echo off
rem Build the AGNES-SMS music tools with FreeBASIC (fbc on PATH, or set FBC=C:\path\to\fbc.exe)
setlocal
cd /d "%~dp0"
if "%FBC%"=="" set FBC=fbc
"%FBC%" -w all vgm2psg.bas || exit /b 1
"%FBC%" -w all ftxt2vgm.bas || exit /b 1
echo OK: vgm2psg.exe ftxt2vgm.exe
