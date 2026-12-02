// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Cheril the Writer

// Cutscenes, title screen, etc.
// SMS: the NES screens were RLE'd 256x240 name tables (title, cuts0..3).
// Until they are redrawn for 256x192 these are text screens, in the font and
// colours of the first tileset (loaded by main).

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

void pres (void (*func) (void)) {
	cls ();
	pal_bg (ts1_pal_bg);
	pal_spr (sms_pal_spr);
	(*func) ();
	bat_in ();
	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}
	bat_out ();
}

void scr_title (void) {
	_x = 10; _y = 7; pr_str ((unsigned char *) "CHERIL THE");
	_x = 12; _y = 9; pr_str ((unsigned char *) "WRITER");
	#ifdef SPANISH
		_x = 10; _y = 15; pr_str ((unsigned char *) "PULSA START!");
	#else
		_x = 9; _y = 15; pr_str ((unsigned char *) "PRESS BUTTON 1!");
	#endif

	_x = 5;  _y = 21; pr_str ((unsigned char *) "@ 2018 THE MOJON TWINS");
}

void scr_game_over (void) {
	_x = 11; _y = 11; pr_str ((unsigned char *) "GAME OVER!");
}

void scr_the_end (void) {
	_x = 12; _y = 11; pr_str ((unsigned char *) "THE END");
}

const unsigned char * const level_names [] = {
	"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4", "LEVEL 5"
};

void scr_level (void) {
	_x = 12; _y = 11; pr_str ((unsigned char *) level_names [level]);
}

void scr_cutscene (void) {
	// show text in level (SMS: no picture yet)
	bankswitch (TEXTS_BANK);	// SMS: the strings are in a data bank
	_x = 2; _y = 8; pr_str ((unsigned char *) cutscenes [level]);
	music_play (MUSIC_CUTS);
}
