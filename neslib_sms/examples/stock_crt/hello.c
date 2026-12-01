/* neslib_sms with z88dk's STOCK sms crt0 (no crt0_agnes, no AGNES engine).
 * Build: see build.sh / build.bat. A pad-controlled metasprite, an animated
 * single sprite, text, and a PSG tune through the PSGlib adapter. */
#include <sms.h>
#include "neslib_sms.h"

const unsigned char pal [16] = { 0x00, 0x3f, 0x0f, 0x30, 0,0,0,0, 0,0,0,0, 0,0,0,0 };
/* one 8x8 sprite tile, colour 2 */
const unsigned char ball [32] = {
	0x3c,0x3c,0,0, 0x7e,0x7e,0,0, 0xff,0xff,0,0, 0xff,0xff,0,0,
	0xff,0xff,0,0, 0xff,0xff,0,0, 0x7e,0x7e,0,0, 0x3c,0x3c,0,0 };
const unsigned char ms [] = { 0,0,0, 8,0,0, 0,8,0, 8,8,0, 0x80 };

unsigned char x = 100, y = 90, pad, old, edge, paused, sid;

void print (unsigned char cx, unsigned char cy, const char *s) {
	vram_adr (NT_ADR (cx, cy));
	while (*s) { vram_put (*s++ - 32); vram_put (0); }
}

void main (void) {
	hal_init ();
	add_raster_int (hal_vblank);
	add_pause_int (hal_pause_hook);

	ppu_off ();
	load_tiles (standard_font + 32 * 8, 0, 96, 1);   /* classic lib: font at tile 0 */
	vram_write (ball, 0x2000, 32);                  /* sprite tile 0 */
	pal_bg (pal);
	pal_spr (pal);
	print (6, 10, "NESLIB_SMS + STOCK CRT0");
	oam_clear ();
	music_play (0);
	ppu_on_all ();

	while (1) {
		ppu_waitnmi ();
		old = pad; pad = pad_poll (0); edge = (old ^ pad) & pad;
		if (pad & PAD_LEFT) -- x;
		if (pad & PAD_RIGHT) ++ x;
		if (pad & PAD_UP) -- y;
		if (pad & PAD_DOWN) ++ y;
		if (edge & PAD_START) paused ^= 1;
		sid = oam_meta_spr (x, y, 0, ms);
		sid = oam_spr (200, 40 + (hal_frame & 63), 0, 0, sid);
		oam_hide_rest (sid);
	}
}
