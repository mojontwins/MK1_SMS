// MK1_SMS - engine/printer.h
// Draw map, print text, etcetera.
// The hot routines are in Z80 in sms_runtime/printer_sms.asm (same contracts
// as the NES C/6502 versions): ul_putc, clear_update_list, p_t, draw_tile,
// update_list_tile, map_set, get_byte, pr_str, cls, pr_ul_str_raw.
// SMS differences: name-table cells are 2 bytes (use NT_ADR), the palette of
// each tile is in its name-table word (no attribute table), update-list
// records are 4 bytes.

// fade out
void fade_out (void) {
	for (fader = 4; fader > -1; -- fader) {
		pal_bright (fader);
		delay (fade_delay);
	}	
}

// fade in
void  fade_in (void) {
	for (fader = 0; fader < 5; ++ fader) {
		pal_bright (fader);
		delay (fade_delay);
	}	
}

#ifdef MAP_RENDERER_COMPLEX
	#include "engine/mapmods/map_renderer_complex.h"
#else
	#include "engine/mapmods/map_renderer_fast.h"
#endif

#ifdef ENABLE_UL_PRINTER
	// Needs _x, _y set and gp_gen pointing to the string
	void pr_ul_str (void) {
		ppu_waitnmi (); clear_update_list ();
		pr_ul_str_raw ();
		ppu_waitnmi (); clear_update_list ();
	}
#endif
