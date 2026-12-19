@echo off
rem Compila Aportador en Windows con MSYS2 (MinGW-w64). Normalmente no hace
rem falta: aportador.exe ya viene en esta carpeta.
rem
rem Hace falta MSYS2 (https://www.msys2.org) con, en una consola UCRT64:
rem   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja git
rem y C:\msys64\ucrt64\bin en el PATH (o ejecutar esto desde esa consola).
rem La primera vez descarga y compila FLTK (unos minutos).

cd /d "%~dp0"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || goto :error
cmake --build build || goto :error
strip build\aportador.exe
copy /y build\aportador.exe aportador.exe > nul
echo aportador.exe listo (en tools\aportador)
exit /b 0

:error
echo ERROR compilando Aportador
exit /b 1
