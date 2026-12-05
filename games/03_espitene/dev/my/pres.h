// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Cutscenes, title screen, etc.
// SMS: the pictures (title, cuts0..2) each have their own tiles (from tile
// 0, their font first: ul_attr 0), palette and RLE'd name table, in data
// banks (gfx/title.spt, cuts*.spt). They are rows 24..215 (title) and
// 16..207 (cutscenes, which the NES showed 16 lines up) of the NES screens.
// The text screens use the NES game font with its graphics (gfx/textscr.spt)
// at tile 256 (ul_attr 1), so the sprite tiles (emeralds, cursor) are there.
// NES text rows are 3 less here (24 rows on screen instead of 30).
// The pictures overwrite the sprite tiles: they are loaded again after them,
// and main loads them and the game font before each level.
// All of this is in the code bank (engine/banked.h): data comes through
// lib_vram, lib_unrle_vram and bank_copy, which map the code bank back.
// SMS pads (PAD_B = button 1, PAD_A = button 2): on the title, button 1 /
// Pause = START, button 2 = SELECT.

#include "engine/bank_code.h"

#define PRES_LEVEL		0
#define PRES_GAME_OVER	1
#define PRES_THE_END	2

void bat_in (void) {
	pal_bright (0);
	ppu_on_all ();
	fade_delay = 4;
	fade_in ();
}

void bat_out (void) {
	fade_out ();
	oam_clear ();
	ppu_off ();
}

void pres_picture (unsigned char tiles, unsigned char nt, const unsigned char *pal) {
	hal_left_mask (0);			// (the scroller may have left it on)
	lib_vram (tiles, 0x0000);
	lib_unrle_vram (nt, 0x3800);
	pal_bg (pal);
	pal_spr (sms_pal_spr);
	ul_attr = 0;				// their font is at tile 0
}

void pres_text (void) {
	hal_left_mask (0);			// (the scroller may have left it on)
	lib_vram (LIB_SPR_TILES, 0x0000);
	lib_vram (LIB_TEXTSCR_TILES, 0x2000);
	ul_attr = 1;				// the text screens font: tile 256
	cls ();
	pal_bg (textscr_pal_bg);
	pal_spr (sms_pal_spr);
	oam_index = 0;
}

const unsigned char level_name_0 [] = "BENNY HILL";
const unsigned char level_name_1 [] = "BROKEN FRIDGE";
const unsigned char level_name_2 [] = "BOSQUE BADAJOZ";
const unsigned char level_name_3 [] = "WET RUINS";
const unsigned char level_name_4 [] = "CRAP BRAIN";
const unsigned char level_name_5 [] = "OLA K ASE";

const unsigned char * const level_names [] = {
	level_name_0, level_name_1, level_name_2, level_name_3, level_name_4, level_name_5
};

void show_emeralds (void) {
	// Set rdy before calling!

	oam_index = 0; rdx = 128-32; for (gpit = 0; gpit < 6; ++ gpit) {
		oam_index = oam_meta_spr (
			rdx, rdy, oam_index, pemmeralds & bits [gpit] ? ssit_07 : ssit_03
		);
		rdx += 24; if (gpit == 2) { rdx = 128-32; rdy += 24; }
	}
}

unsigned char pres_buf [160];	// a cutscene text (from the texts bank), or a line

void pres (unsigned char what) BANKED {
	pres_text ();
	switch (what) {
		case PRES_LEVEL:
			// The zone banner: "]" draws a bar, "[" its end, "^" its start.
			// pr_str does not move _x: the name goes over the bar.
			_x =  8; _y = 12; pr_str ((unsigned char *) "]]]]]]]]]]]]]]]]");
			gp_gen = level_names [level_world]; gpit = 0;
			while (pres_buf [gpit] = gp_gen [gpit]) ++ gpit;
			pres_buf [gpit ++] = '['; pres_buf [gpit] = 0;
			pr_str (pres_buf);
			_y = 13; pr_str ((unsigned char *) "]]]]^ZONE, ACT ");
			_x = 23; pres_buf [0] = '1' + level_act; pres_buf [1] = 0; pr_str (pres_buf);
			rdy = 14*8; show_emeralds ();
			oam_hide_rest (oam_index);	// SMS: sprites in use
			break;

		case PRES_GAME_OVER:
			_x = 11; _y = 12; pr_str ((unsigned char *) "GAME OVER!");
			break;

		case PRES_THE_END:
			_x = 12; _y = 12; pr_str ((unsigned char *) "THE END");
			break;
	}

	ul_attr = FONT_FIRST >> 8;	// the game's font: tile 256
	bat_in ();
	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}
	bat_out ();
}

void title (void) BANKED {
	pres_picture (LIB_TITLE_TILES, LIB_TITLE_NT, title_pal_bg);
	if (first_game) {
		_x = 9; _y = 17; pr_str ((unsigned char *) "PRESS BUTTON 1!");
	} else {
		_x = 4; _y = 16; pr_str ((unsigned char *) "PRESS 1 TO BEGIN%%PRESS 2 TO CONTINUE");
	}
	_x = 5;  _y = 23; pr_str ((unsigned char *) "@ 2018 THE MOJON TWINS");

	bat_in ();
	music_play (MUSIC_TITLE);
	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_B|PAD_START)) {		// button 1 or Pause
			level = 0;
			pemmeralds = 0;
			free_play = 0;
			break;
		}
		if (!first_game && (pad_this_frame & PAD_A)) {	// button 2
			select_level = free_play;
			break;
		}
		ppu_waitnmi ();
	}
	music_stop ();
	sfx_play (SFX_START, 0);
	bat_out ();
	ul_attr = FONT_FIRST >> 8;
}

//	rdm:	0      1      2      3      4
const unsigned char cuts_tiles [] = {
	LIB_CUTS0_TILES, LIB_CUTS2_TILES, LIB_CUTS2_TILES, LIB_CUTS1_TILES, LIB_CUTS1_TILES
};
const unsigned char cuts_nt [] = {
	LIB_CUTS0_NT, LIB_CUTS2_NT, LIB_CUTS2_NT, LIB_CUTS1_NT, LIB_CUTS1_NT
};
const unsigned char * const cuts_pal [] = {
	cuts0_pal_bg, cuts2_pal_bg, cuts2_pal_bg, cuts1_pal_bg, cuts1_pal_bg
};

void cutscene (void) BANKED {
	// show cuts + text in rdm
	pres_picture (cuts_tiles [rdm], cuts_nt [rdm], cuts_pal [rdm]);
	bank_copy (TEXTS_BANK, cutscenes [rdm], pres_buf, 160);
	pres_buf [159] = 0;
	_x = 2; _y = 16; pr_str (pres_buf);

	ul_attr = FONT_FIRST >> 8;
	bat_in ();
	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}
	bat_out ();
}

void zone_select (void) BANKED {
	pres_text ();

	_x = 11; _y = 2; pr_str ((unsigned char *) "ZONE SELECT");
	for (gpjt = 0; gpjt < 6; ++ gpjt) {
		_y = 5 + (gpjt << 1); pr_str ((unsigned char *) level_names [gpjt]);
	}

	rdy = 18 * 8; show_emeralds ();
	rdb = oam_index;

	bat_in ();
	music_play (MUSIC_CUTS);
	while (1) {
		oam_hide_rest (oam_spr (72, 39 + (base_world [level] << 4), COCO_PATTERN, COCO_PALETTE, rdb));
		pad_read ();
		rda = level;
		if (pad_this_frame & PAD_DOWN) {
			level += 3; if (level >= 18) level = 0;
		}
		if (pad_this_frame & PAD_UP) {
			if (level > 2) level -= 3; else level = 15;
		}
		if (rda != level) sfx_play (SFX_HITTER, 1);
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}
	music_stop ();
	sfx_play (SFX_START, 1);
	bat_out ();

	ul_attr = FONT_FIRST >> 8;
	level = base_level [level];
}

#include "engine/bank_fixed.h"
