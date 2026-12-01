' fbpng_compat.bas - see fbpng_compat.bi
#ifndef __LIBPNG_VERSION
	#ifdef __FB_LINUX__
		#define __LIBPNG_VERSION 16
	#else
		#define __LIBPNG_VERSION 12
	#endif
#endif
#include once "png.bi"
#include once "crt.bi"
#include once "fbpng_compat.bi"

function png_load (byref filename as string, byval target as png_target_e = PNG_TARGET_DEFAULT) as any ptr
	' AGNES tools always work in 32 bpp FB images.
	return imageread_png (filename, 32)
end function

sub png_destroy (byval buffer as any ptr)
	if buffer then ImageDestroy buffer
end sub

sub png_dimensions (byref filename as string, byref w as uinteger, byref h as uinteger)
	dim as FB.IMAGE ptr img = imageread_png (filename, 32)
	w = 0: h = 0
	if img then w = img->width: h = img->height: ImageDestroy img
end sub

' Writes a 32 bpp FB image as an RGBA PNG. Returns 0 on success (fbpng semantics), -1 on error.
function png_save (byref filename as string, byval img as any ptr) as integer
	dim as FB.IMAGE ptr im = img
	if im = 0 orelse im->bpp <> 4 then return -1

	dim as FILE ptr fp = fopen (filename, "wb")
	if fp = 0 then return -1

	dim as png_structp png = png_create_write_struct (png_get_libpng_ver (NULL), NULL, NULL, NULL)
	dim as png_infop info = png_create_info_struct (png)
	if png = 0 orelse info = 0 then fclose (fp): return -1

	png_init_io (png, fp)
	png_set_IHDR (png, info, im->width, im->height, 8, PNG_COLOR_TYPE_RGB_ALPHA, _
		PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT)
	png_write_info (png, info)
	png_set_bgr (png)    ' FB pixels are &hAARRGGBB little-endian = B,G,R,A in memory

	dim as ubyte ptr pixels = cast (ubyte ptr, im) + sizeof (FB.IMAGE)
	for y as integer = 0 to im->height - 1
		png_write_row (png, pixels + y * im->pitch)
	next y

	png_write_end (png, NULL)
	png_destroy_write_struct (@png, @info)
	fclose (fp)
	return 0
end function
