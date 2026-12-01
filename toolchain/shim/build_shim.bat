@echo off
rem Windows counterpart of build_shim.sh.
rem Nothing to do on Windows: the libtinfo.so.5 shim only exists because the
rem Linux build of FreeBASIC 1.10.1 links against an ncurses version modern
rem Linux distros no longer ship. Windows FreeBASIC has no such dependency.
echo build_shim: not needed on Windows.
exit /b 0
