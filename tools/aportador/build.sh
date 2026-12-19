#!/bin/bash
# Compila Aportador en Linux. Hacen falta g++, cmake, git y las cabeceras de
# X11 (en Debian/Ubuntu/Mint: sudo apt install g++ cmake git libx11-dev
# libxext-dev libxft-dev libxrender-dev libfontconfig-dev libxinerama-dev
# libxfixes-dev libxcursor-dev). La primera vez descarga y compila FLTK.
# Deja el ejecutable en esta misma carpeta.
set -e
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
cp build/aportador aportador
echo "aportador listo (en tools/aportador)"
