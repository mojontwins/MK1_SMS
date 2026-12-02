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
	unrle_vram (lib_map (nt), 0x3800);
	pal_bg (scr_pal_bg);
	ul_attr = 0;				// their font is at tile 0
}

void pres_text (void) {
	lib_vram (LIB_FONT_TILES, 0x2000);
	ul_attr = FONT_FIRST >> 8;
	cls ();
	pal_bg (font_pal_bg);
}

void pres (void (*func) (void)) {
	pal_spr (sms_pal_spr);
	(*func) ();
	ul_attr = FONT_FIRST >> 8;	// the game's (and pres_text's) font: tile 256
	bat_in ();
	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}
	bat_out ();
}

void scr_title (void) {
	pres_picture (LIB_TITLE_NT);
	#ifdef SPANISH
		_x = 10; _y = 16; pr_str ((unsigned char *) "PULSA START!"); 
	#else
		_x = 9; _y = 16; pr_str ((unsigned char *) "PRESS BUTTON 1!"); 
	#endif
	
	_x = 5;  _y = 23; pr_str ((unsigned char *) "@ 2018 THE MOJON TWINS"); 
}

void scr_game_over (void) {
	pres_text ();
	_x = 11; _y = 11; pr_str ((unsigned char *) "GAME OVER!");
}

void scr_the_end (void) {
	pres_text ();
	_x = 12; _y = 11; pr_str ((unsigned char *) "THE END");
}

const unsigned char * const level_names [] = {
	"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4", "LEVEL 5"
};

void scr_level (void) {
	pres_text ();
	_x = 12; _y = 11; pr_str ((unsigned char *) level_names [level]);
}

//	level 0    level 1    level 2    level 3    level 4    ending
const unsigned char cuts_nt [] = {
	LIB_CUTS0_NT, LIB_CUTS0_NT, LIB_CUTS1_NT, LIB_CUTS2_NT, LIB_CUTS3_NT, LIB_CUTS3_NT
};

void scr_cutscene (void) {
	// show cuts + text in level;
	pres_picture (cuts_nt [level]);
	bankswitch (TEXTS_BANK);	// SMS: the strings are in a data bank
	_x = 2; _y = 15; pr_str ((unsigned char *) cutscenes [level]);
	music_play (MUSIC_CUTS);
}
