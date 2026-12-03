@echo off
rem ===========================================================================
rem Windows counterpart of build_z88dk_minimal.sh
rem
rem The toolchain for the SMS project is z88dk's own sccz80 + z88dk-z80asm +
rem appmake (never zsdcc), with OUR sccz80 fix (patches\0003, char + char
rem integer promotion) until it is merged upstream.
rem
rem On Windows the simplest route is:
rem   1. Install a z88dk Windows nightly build (zip from the z88dk site) to
rem      %Z88DK%  (e.g. C:\z88dk). It provides every binary and the libraries.
rem   2. Rebuild ONLY sccz80 from source with the fix and drop it into
rem      %Z88DK%\bin\z88dk-sccz80.exe. This script does step 2.
rem
rem Requirements: git, and a MinGW gcc on PATH (w64devkit, MSYS2 mingw64, or
rem TDM-GCC). Use the same z88dk revision for the nightly and the source
rem checkout (Z88DK_REV), so sccz80 and the libraries match.
rem
rem Usage: build_z88dk_windows.bat <z88dk install dir> <work dir> [revision]
rem ===========================================================================
setlocal
if "%~2"=="" ( echo usage: build_z88dk_windows.bat ^<z88dk install dir^> ^<work dir^> [revision] & exit /b 1 )
set "Z88DK=%~f1"
set "WORK=%~f2"
set "REV=%~3"
set "PATCH=%~dp0patches\0003-sccz80-char-arith-integer-promotion.patch"

where git >nul 2>nul || ( echo git not found & exit /b 1 )
where gcc >nul 2>nul || ( echo gcc not found: install w64devkit / MSYS2 mingw64 / TDM-GCC & exit /b 1 )

if not exist "%WORK%\z88dk-src\.git" (
  git clone --filter=blob:none https://github.com/z88dk/z88dk "%WORK%\z88dk-src" || exit /b 1
)
pushd "%WORK%\z88dk-src"
if not "%REV%"=="" git checkout %REV% || ( popd & exit /b 1 )
git submodule update --init ext/uthash
rem --ignore-whitespace: a Windows checkout may have turned the patch into CRLF
if not exist "%PATCH%" ( echo patch not found: %PATCH% & popd & exit /b 1 )
git apply --ignore-whitespace --check "%PATCH%" 2>nul && git apply --ignore-whitespace "%PATCH%"
git apply --ignore-whitespace --reverse --check "%PATCH%" 2>nul || ( echo patch 0003 did not apply & popd & exit /b 1 )

rem src\config.h is written by z88dk's Makefile; sccz80 only needs the version
if not exist src\config.h (
  > src\config.h echo #define Z88DK_VERSION "%REV%-mk1sms"
)

pushd src\sccz80
gcc -O2 -std=gnu99 -I..\common -I..\..\ext\uthash\src -o z88dk-sccz80.exe ^
    callfunc.c cdbfile.c codegen.c const.c cpp_invoke.c data.c declinit.c error.c expr.c goto.c io.c ^
    lex.c main.c misc.c plunge.c preproc.c primary.c stmt.c sym.c while.c declparse.c ^
    ..\common\option.c -lm || ( popd & popd & exit /b 1 )
if exist "%Z88DK%\bin\z88dk-sccz80.exe" if not exist "%Z88DK%\bin\z88dk-sccz80.orig.exe" ^
  copy /y "%Z88DK%\bin\z88dk-sccz80.exe" "%Z88DK%\bin\z88dk-sccz80.orig.exe" >nul
copy /y z88dk-sccz80.exe "%Z88DK%\bin\z88dk-sccz80.exe" >nul
popd
popd
echo Patched sccz80 installed in %Z88DK%\bin (original kept as z88dk-sccz80.orig.exe)
echo Use:  set PATH=%Z88DK%\bin;%%PATH%%  and  set ZCCCFG=%Z88DK%\lib\config
exit /b 0
