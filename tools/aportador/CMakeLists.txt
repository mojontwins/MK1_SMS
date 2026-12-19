# Aportador - Editor de mapas, enemigos y hotspots para MK1
# Copyleft 2026 The Mojon Twins
#
# Solo necesita FLTK 1.4 (se descarga y se compila con el proyecto, enlazado
# estático). Ver README.md para compilar en Windows y en Linux.

cmake_minimum_required (VERSION 3.15)
project (aportador CXX C)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
if (NOT CMAKE_BUILD_TYPE)
	set (CMAKE_BUILD_TYPE Release)
endif ()

# FLTK: uno ya compilado (-DFLTK_DIR=...) o se descarga
find_package (FLTK 1.4 CONFIG QUIET)
if (NOT FLTK_FOUND)
	include (FetchContent)
	set (FLTK_BUILD_TEST OFF CACHE BOOL "" FORCE)
	set (FLTK_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
	set (FLTK_BUILD_FLUID OFF CACHE BOOL "" FORCE)
	set (FLTK_BUILD_FLTK_OPTIONS OFF CACHE BOOL "" FORCE)
	set (FLTK_BUILD_GL OFF CACHE BOOL "" FORCE)
	set (FLTK_BACKEND_WAYLAND OFF CACHE BOOL "" FORCE)
	set (FLTK_USE_SYSTEM_LIBPNG OFF CACHE BOOL "" FORCE)
	set (FLTK_USE_SYSTEM_ZLIB OFF CACHE BOOL "" FORCE)
	set (FLTK_USE_SYSTEM_LIBJPEG OFF CACHE BOOL "" FORCE)
	set (FLTK_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
	FetchContent_Declare (fltk
		GIT_REPOSITORY https://github.com/fltk/fltk.git
		GIT_TAG release-1.4.4
		GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable (fltk)
endif ()

add_executable (aportador WIN32
	src/main.cpp
	src/app.h
	src/project.cpp
	src/json.cpp
	src/base64.cpp
	src/tiles.cpp
	src/mapview.cpp
	src/palette.cpp
	src/form.cpp
	src/ponedor.cpp
	src/edit.cpp
	src/behaviours.cpp
	src/fmp.cpp
)
target_link_libraries (aportador PRIVATE fltk::images fltk::fltk)

if (MINGW)
	# Un .exe que no necesita DLLs
	target_link_options (aportador PRIVATE -static -static-libgcc -static-libstdc++)
endif ()
