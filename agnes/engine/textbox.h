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

#include "engine/bank_code.h"

void textbox_frame (void) BANKED {
	// Draws or clears the frame upon the value of rdm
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
