@echo off
rem Windows counterpart of agnes_assets_linux.sh: the asset half of AGNES'
rem compile.bat (pals, chr, enems, enembehs, map, script) with the tools in <tools dir>.
rem Usage: agnes_assets.bat <project src dir (has dev\ gfx\ map\ enems\ script\)> <tools dir>
setlocal
if "%~2"=="" ( echo usage: agnes_assets.bat ^<project src dir^> ^<tools dir^> & exit /b 1 )
set "P=%~f1"
set "T=%~f2"
if not exist "%P%\dev\work" mkdir "%P%\dev\work"
if not exist "%P%\dev\assets" mkdir "%P%\dev\assets"
pushd "%P%"

echo Generating pals
"%T%\mkts.exe" mode=pals pals=gfx\palts0.png out=dev\work\palts0.h label=palts0 silent || goto :err
"%T%\mkts.exe" mode=pals pals=gfx\palss0.png out=dev\work\palss0.h label=palss0 silent || goto :err
copy /b dev\work\*.h dev\assets\palettes.h > nul

echo Exporting chr
pushd gfx
"%T%\mkts.exe" mode=scripted in=import_patterns.spt out=..\dev\tileset.chr silent || (popd & goto :err)
popd

echo Exporting enems
pushd enems
"%T%\eneexp3.exe" level0.ene ..\dev\assets\enems0.h 0 1 gencounter || (popd & goto :err)
popd

echo Compiling enembehs
pushd script
"%T%\pencompiler.exe" enembehs.spt ..\dev\assets\compiled_enems.h || (popd & goto :err)
popd

echo Making map
pushd map
"%T%\rle53mapMK1.exe" ..\map\level0.map ..\dev\assets\map0.h 3 3 15 0 1 scrsizes || (popd & goto :err)
popd

echo Building script
pushd script
"%T%\mscmk1.exe" script.spt ..\dev\assets\mscnes.h 25 || (popd & goto :err)
popd
del /q dev\work\*.h 2>nul
popd
echo DONE
exit /b 0
:err
popd
echo FAILED
exit /b 1
