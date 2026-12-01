' fbpng_compat.bi - drop-in replacement for fbpng.bi on Linux (and anywhere).
'
' AGNES' namgen, chrview and ponedor #include "fbpng.bi", which links the
' prebuilt Windows-only libfbpng.a. This header provides the subset of the
' fbpng API those tools use (png_load, png_save, png_destroy, png_dimensions)
' on top of pnginterface.bas (libpng), so they build with stock fbc + libpng.
'
' Use: replace  #include "fbpng.bi"  with  #include "fbpng_compat.bi"
'      and add fbpng_compat.bas pnginterface.bas -l png to the fbc command line.

#ifndef _FBPNG_COMPAT_BI_
#define _FBPNG_COMPAT_BI_

#include once "fbgfx.bi"
#include once "pnginterface.bi"

enum png_target_e
	PNG_TARGET_BAD
	PNG_TARGET_FBOLD
	PNG_TARGET_FBNEW
	PNG_TARGET_OPENGL
	PNG_TARGET_DEFAULT = PNG_TARGET_FBNEW
end enum

declare function png_load (byref filename as string, byval target as png_target_e = PNG_TARGET_DEFAULT) as any ptr
declare function png_save (byref filename as string, byval img as any ptr) as integer
declare sub png_destroy (byval buffer as any ptr)
declare sub png_dimensions (byref filename as string, byref w as uinteger, byref h as uinteger)

#endif
