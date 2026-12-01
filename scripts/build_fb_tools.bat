@echo off
rem ===========================================================================
rem Windows counterpart of build_fb_tools.sh
rem Builds every AGNES FreeBASIC conversion tool with the Windows FreeBASIC.
rem
rem Usage: build_fb_tools.bat <FreeBASIC dir> <tool sources dir> <output dir>
rem   e.g. build_fb_tools.bat C:\FreeBASIC-1.10.1-winlibs-gcc-9.3.0 ..\src\utils ..\bin
rem
rem In the SMS project repository the tool sources are committed already
rem patched (patches 0001/0002 applied, agnes_lib.bas added), so nothing is
rem patched here. On Windows pnginterface.bas keeps libpng 1.2 (the DLLs the
rem AGNES utils folder ships) and namgen/chrview/ponedor can use the original
rem fbpng.bi + libfbpng.a. chrview/ponedor also need gui.bas (Simple GUI).
rem ===========================================================================
setlocal enabledelayedexpansion
if "%~3"=="" (
  echo usage: build_fb_tools.bat ^<FreeBASIC dir^> ^<tool sources dir^> ^<output dir^>
  exit /b 1
)
set "FB=%~1"
set "SRC=%~f2"
set "OUT=%~f3"
if not exist "%OUT%\logs" mkdir "%OUT%\logs"
copy /y "%SRC%\*.bas" "%OUT%\" >nul
copy /y "%SRC%\*.bi"  "%OUT%\" >nul
for %%f in (libpng.dll.a libfbpng.a libpng3.dll zlib1.dll) do if exist "%SRC%\%%f" copy /y "%SRC%\%%f" "%OUT%\" >nul
if exist "%~dp0..\tools\agnes_lib.bas" copy /y "%~dp0..\tools\agnes_lib.bas" "%OUT%\" >nul

pushd "%OUT%"
set "FBC=%FB%\fbc.exe"
if not exist "%FBC%" set "FBC=%FB%\fbc64.exe"

call :tool mkts           "cmdlineparser.bas mtparser.bas pnginterface.bas -l png"
call :tool namgen         "cmdlineparser.bas mtparser.bas"
call :tool eneexp3        "cmdlineparser.bas"
call :tool rle53mapMK1    "cmdlineparser.bas"
call :tool rle44mapMK1    "cmdlineparser.bas"
call :tool rle53mapchrrom "cmdlineparser.bas mtparser.bas"
call :tool rle44mapchrrom "cmdlineparser.bas mtparser.bas"
call :tool mapcnvnes2     "cmdlineparser.bas"
call :tool fillto         "cmdlineparser.bas"
call :tool pencompiler    "cmdlineparser.bas mtparser.bas"
call :tool mscmk1         "cmdlineparser.bas mtparser.bas"
call :tool binpaster      "cmdlineparser.bas mtparser.bas"
call :tool agnes_lib      ""
if exist gui.bas (
  call :tool chrview      "gui.bas"
  call :tool ponedor      "cmdlineparser.bas mtparser.bas bmp.bas gui.bas"
) else (
  echo SKIP  chrview  ^(needs gui.bas - Simple GUI^)
  echo SKIP  ponedor  ^(needs gui.bas - Simple GUI^)
)
popd
echo Logs in %OUT%\logs
exit /b 0

:tool
if not exist "%~1.bas" exit /b 0
"%FBC%" %~1.bas %~2 > "logs\%~1.log" 2>&1
if exist "%~1.exe" (echo OK    %~1) else (echo FAIL  %~1  ^(see logs\%~1.log^))
exit /b 0
