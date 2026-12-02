// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Cheril the Writer

// Cutscenes, title screen, etc.
// SMS: the pictures (title, cuts0..3) share one tile set from tile 0, and
// each has an RLE'd name table, in data banks (gfx/screens.spt). They are
// rows 24..215 of the NES screens, so text rows are 3 less than on the NES.
// Their font is at tile 0 (ul_attr 0). Text-only screens use the game's
// font (tile 256, ul_attr 1). The pictures overwrite the sprite tiles and
// the font: main loads them again before each level.
// All of this is in the code bank (engine/banked.h): data comes through
// lib_vram, lib_unrle_vram and bank_copy, which map the code bank back.

#include "engine/bank_code.h"

#define PRES_TITLE		0
#define PRES_CUTSCENE	1
#define PRES_LEVEL		2
#define PRES_GAME_OVER	3
#define PRES_THE_END	4

void bat_in (void) {
	pal_bright (0);
	ppu_on_all ();
	while (pad_poll (0));
	fade_delay = 4;
	fade_in ();
}

void bat_out (void) {
	music_stop ();
	fade_out ();
	oam_clear ();
	ppu_off ();
}

void pres_picture (unsigned char nt) {
	lib_vram (LIB_SCREENS_TILES, 0x0000);
	lib_unrle_vram (nt, 0x3800);
	pal_bg (scr_pal_bg);
	ul_attr = 0;				// their font is at tile 0
}

void pres_text (void) {
	lib_vram (LIB_FONT_TILES, 0x2000);
	ul_attr = FONT_FIRST >> 8;
	cls ();
	pal_bg (font_pal_bg);
}

const unsigned char * const level_names [] = {
	"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4", "LEVEL 5"
};

//	level 0    level 1    level 2    level 3    level 4    ending
const unsigned char cuts_nt [] = {
	LIB_CUTS0_NT, LIB_CUTS0_NT, LIB_CUTS1_NT, LIB_CUTS2_NT, LIB_CUTS3_NT, LIB_CUTS3_NT
};

unsigned char pres_buf [160];	// a cutscene text, from the texts bank

void pres (unsigned char what) BANKED {
	pal_spr (sms_pal_spr);

	switch (what) {
		case PRES_TITLE:
			pres_picture (LIB_TITLE_NT);
			#ifdef SPANISH
				_x = 10; _y = 16; pr_str ((unsigned char *) "PULSA START!"); 
			#else
				_x = 9; _y = 16; pr_str ((unsigned char *) "PRESS BUTTON 1!"); 
			#endif
			_x = 5;  _y = 23; pr_str ((unsigned char *) "@ 2018 THE MOJON TWINS"); 
			break;

		case PRES_CUTSCENE:
			// show cuts + text in level;
			pres_picture (cuts_nt [level]);
			bank_copy (TEXTS_BANK, cutscenes [level], pres_buf, 160);
			pres_buf [159] = 0;
			_x = 2; _y = 15; pr_str (pres_buf);
			music_play (MUSIC_CUTS);
			break;

		case PRES_LEVEL:
			pres_text ();
			_x = 12; _y = 11; pr_str ((unsigned char *) level_names [level]);
			break;

		case PRES_GAME_OVER:
			pres_text ();
			_x = 11; _y = 11; pr_str ((unsigned char *) "GAME OVER!");
			break;

		case PRES_THE_END:
			pres_text ();
			_x = 12; _y = 11; pr_str ((unsigned char *) "THE END");
			break;
	}

	ul_attr = FONT_FIRST >> 8;	// the game's (and pres_text's) font: tile 256
	bat_in ();
	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}
	bat_out ();
}

#include "engine/bank_fixed.h"
