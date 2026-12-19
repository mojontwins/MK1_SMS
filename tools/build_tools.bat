@echo off
rem Build the MK1_SMS FreeBASIC tools (fbc on PATH, or set FBC=C:\path\to\fbc.exe).
rem smsgfx needs libpng: copy libpng.dll.a, libpng3.dll and zlib1.dll from
rem MK1_NES\src\utils into this folder (the same files AGNES' mkts uses).
rem apor2sms (Aportador projects) is C++: g++ on PATH (w64devkit, MSYS2), or set CXX=...
setlocal
cd /d "%~dp0"
if "%FBC%"=="" set FBC=fbc
"%FBC%" -w all vgm2psg.bas || exit /b 1
"%FBC%" -w all ftxt2vgm.bas || exit /b 1
"%FBC%" -w all ftsfx2vgm.bas || exit /b 1
"%FBC%" -w all cstr2bin.bas || exit /b 1
"%FBC%" -w all agnes_lib.bas || exit /b 1
if not exist libpng.dll.a ( echo smsgfx needs libpng.dll.a, libpng3.dll and zlib1.dll from MK1_NES\src\utils in this folder & exit /b 1 )
rem -p . : look for libpng.dll.a here
"%FBC%" -w all -p . smsgfx.bas pnginterface.bas -x smsgfx.exe || exit /b 1
"%FBC%" -w all cpcmap2sms.bas || exit /b 1
"%FBC%" rle44mapMK1.bas || exit /b 1
"%FBC%" eneexp3.bas || exit /b 1
"%FBC%" pencompiler.bas mtparser.bas || exit /b 1
"%FBC%" -w all wyz2vgm.bas || exit /b 1
"%FBC%" -w all ftxt2dmf.bas || exit /b 1
"%FBC%" rle44mapchrrom.bas cmdlineparser.bas mtparser.bas || exit /b 1
"%FBC%" rawmapchrrom.bas cmdlineparser.bas mtparser.bas || exit /b 1
"%FBC%" -w all sections.bas cmdlineparser.bas -x sections.exe || exit /b 1
if "%CXX%"=="" set CXX=g++
"%CXX%" -std=c++17 -O2 -static -Iaportador\src apor2sms\apor2sms.cpp aportador\src\project.cpp aportador\src\json.cpp aportador\src\base64.cpp -o apor2sms\apor2sms.exe || exit /b 1
echo OK: apor2sms.exe vgm2psg.exe ftxt2vgm.exe ftsfx2vgm.exe cstr2bin.exe agnes_lib.exe smsgfx.exe cpcmap2sms.exe rle44mapMK1.exe eneexp3.exe wyz2vgm.exe rle44mapchrrom.exe rawmapchrrom.exe ftxt2dmf.exe sections.exe pencompiler.exe
