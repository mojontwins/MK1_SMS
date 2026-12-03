// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Simple text box which works with ppu_on.
// SMS: TEXTBOX_Y (config.h) is the frame's top row on screen; the NES games
// had it at row 12 (6 rows of HUD on top of the play area).

#ifndef TEXTBOX_Y
	#define TEXTBOX_Y 12
#endif

#ifdef TEXTS_BANK
	#define TEXTBOX_BUF 160				// longest text + 1 (6 lines of 20 + breaks)
	unsigned char textbox_buf [TEXTBOX_BUF];
#endif

// Use the correct metatile values for your game!
// Remember that the frame is 12 tiles wide. 
// Please respect the 0xff byte padding.
const unsigned char box_buff [] = {
	0xff, 0xff, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0xff, 0xff,
	0xff, 0xff, 0x03, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x05, 0xff, 0xff, 
	0xff, 0xff, 0x03, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x05, 0xff, 0xff, 
	0xff, 0xff, 0x06, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x08, 0xff, 0xff,
};

#ifdef MAP_SCROLL
	// SMS scroller (fixed banks: the code bank is full): textbox_frame and
	// textbox_draw_text, through the name-table rings
	void scroll_textbox_frame (void) {
		// SMS scroller: the frame goes where the screen shows those rows and
		// columns now (scroll_screen_tile); clearing it rebuilds the rows it
		// covered from the window (a whole name-table row a frame)
		if (rdm) {
			rdct = 0; rdx = 0; rdy = TEXTBOX_Y; gp_ram = (unsigned char *) box_buff;
			gpit = 64; while (gpit --) {
				rdt = *gp_ram ++;
				if (rdct == 0) clear_update_list ();
				if (rdt != 0xff) { _t = rdt + rdm; _x = rdx; _y = rdy; scroll_screen_tile (); }
				rdx = (rdx + 2) & 0x1f; if (rdx == 0) rdy += 2;
				++ rdct; if (rdct == 4) { ppu_waitnmi (); rdct = 0; }
			}
		} else {
			// The text's last line is still in the update list, which the
			// vblank sends again every frame: forget it first, or it is
			// written back over the rebuilt rows
			clear_update_list ();
			if (sec_axis) {
				// H: name-table metatile rows TEXTBOX_Y / 2 .. + 3
				for (gpit = 0; gpit < 4; ++ gpit) {
					sr_row = (TEXTBOX_Y >> 1) + gpit; scroll_row_send (); ppu_waitnmi ();
				}
			} else {
				// V: the world rows under screen rows TEXTBOX_Y .. + 7
				for (gpit = 0; gpit < 5; ++ gpit) {
					sr_row = ((cam + (TEXTBOX_Y << 3)) >> 4) + gpit; scroll_row_send (); ppu_waitnmi ();
				}
			}
		}
	}

	void scroll_textbox_text (void) {
		// SMS scroller: each character at its own name-table address (the
		// rings wrap round)
		#ifdef TEXT_BOX_WITH_PORTRAITS
			rdx = rdm;
		#else
			rdx = 6;
		#endif
		clear_update_list ();
		while (rdt = *gp_gen ++) {
			if (rdt == '%') {
				ppu_waitnmi (); clear_update_list (); ++ rdy;
				#ifdef TEXT_BOX_WITH_PORTRAITS
					rdx = rdm;
				#else
					rdx = 6;
				#endif
			} else {
				gp_addr = scroll_screen_nt_addr (rdx ++, rdy); _n = rdt - 32; ul_putc ();
			}
		}
		ppu_waitnmi ();
	}
#endif

#include "engine/bank_code.h"

void textbox_frame (void) BANKED {
	// Draws or clears the frame upon the value of rdm
	#ifdef MAP_SCROLL
		scroll_textbox_frame (); return;
	#endif
	rdct = 0; _x = 0; _y = TEXTBOX_Y;
	gp_ram = rdm ? ((unsigned char *) box_buff) : (map_buff + (((_y - TOP_ADJUST) >> 1) << 4));
	gpit = 64; while (gpit --) {
		rdt = *gp_ram ++; 
		if (rdct == 0) clear_update_list ();
		if (rdt != 0xff) { 
			_t = rdt + rdm;
			update_list_tile (); 
		}
		_x = (_x + 2) & 0x1f; if (_x == 0) _y += 2;
		++ rdct; if (rdct == 4) { ppu_waitnmi (); rdct = 0; }
	}
}

void textbox_draw_text (void) BANKED {
	// Paints text inside the frame.
	// Text must be pointed at by gp_gen.
	// Text lines can be broken by %. 
	// If a line is more than 20 chars wide, ¡BUM!
	// Max is 6 lines.

	rda = 1; // New line marker!
	rdy = TEXTBOX_Y + 1;
	#ifdef MAP_SCROLL
		scroll_textbox_text (); return;
	#endif
	while (rdt = *gp_gen ++) {
		// SMS: NT_ADDR (sms_runtime/engine_sms.h), 2 bytes a cell
		#ifdef TEXT_BOX_WITH_PORTRAITS
			if (rda) { clear_update_list (); rda = 0; gp_addr = NT_ADDR (rdm, rdy); }
		#else
			if (rda) { clear_update_list (); rda = 0; gp_addr = NT_ADDR (6, rdy); }
		#endif
		if (rdt == '%') rda = 1; else { _n = rdt - 32; ul_putc (); }
		if (rda) { ppu_waitnmi (); ++ rdy; }
	}	
}

void textbox_do (void) BANKED {
	// Textbox example, simple.
	// Text must be pointed at by gp_gen.
	// if defined TEXT_BOX_WITH_PORTRAITS, portrait # is in rdd
	// rdd == 0 means no portrait.
	rdm = TEXT_BOX_FRAME_TILE_OFFSET; textbox_frame ();
	#ifdef TEXTS_BANK
		// SMS: the strings are in a data bank (tools/cstr2bin): copy this one
		// to RAM (this code may run from a code bank, engine/banked.h)
		bank_copy (TEXTS_BANK, gp_gen, textbox_buf, TEXTBOX_BUF);
		textbox_buf [TEXTBOX_BUF - 1] = 0;
		gp_gen = textbox_buf;
	#endif
#ifdef TEXT_BOX_WITH_PORTRAITS
	if (rdd) {
		// SMS: only the sprites in use are shown (oam_hide_rest), so the
		// portrait goes first and the game's sprites hide while the box is up.
		#ifdef SPR_STREAM_RES
			spr_stream (spr_hs [rdd]);
		#endif
		#ifdef MAP_SCROLL
			hal_spr_dx = 0;
		#endif
		oam_hide_rest (oam_meta_spr (
			44, (TEXTBOX_Y << 3) + 7,
			0,
			spr_hs [rdd]));
		rdm = 8;
	} else rdm = 6;
#endif	
	textbox_draw_text ();
	while (1) {
		ppu_waitnmi ();
		pad_read (); if (pad_this_frame & (PAD_A|PAD_B)) break;
	}
#ifdef TEXT_BOX_WITH_PORTRAITS
	if (rdd) oam_clear ();
#endif
	rdm = 0; textbox_frame ();
	clear_update_list ();
}

#ifdef TEXT_BOX_DIALOGUES
	void textbox_dialogue_do (unsigned char dfrom, unsigned char dto) BANKED {
		for (gpjt = dfrom; gpjt <= dto; gpjt ++) {
			rdd = dialogue_portraits [gpjt];
			gp_gen = dialogue_texts [gpjt];
			textbox_do ();
		}
	}
#endif

#include "engine/bank_fixed.h"
