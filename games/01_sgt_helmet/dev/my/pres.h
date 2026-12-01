// MK1_SMS - Sgt. Helmet
// pres.h: title, game over, ending, credits.
// SMS: the NES screens were RLE'd 256x240 name tables (title_rle, cuts_rle,
// frame_rle). Until they are redrawn for 256x192 these are text screens.

void bat_in (void) {
	ppu_on_all ();
	while (pad_poll (0));
	fade_delay = 4;
	fade_in ();
}

void bat_out (void) {
	fade_out ();
	oam_clear ();
	ppu_off ();
}

unsigned char pres_title (void) {
	cls ();
	_x = 10; _y = 6; pr_str ("SGT. HELMET");
	_x = 9; _y = 8; pr_str ("TRAINING DAY");
	_x = 11; _y = 14; pr_str ("MISSION A");
	_x = 11; _y = 16; pr_str ("MISSION B");
	_x = 4; _y = 21; pr_str ("UP/DOWN + BUTTON 1 OR 2");
	bat_in ();
	music_play (MUSIC_TITLE);

	gpit = 0;
	while (1) {
		pad0 = pad_poll (0);
		if (pad0 & (PAD_A | PAD_B | PAD_START)) break;
		// SMS: no SELECT button, UP/DOWN choose the mission
		if (pad0 & (PAD_UP | PAD_DOWN)) {
			sfx_play (SFX_START, 1);
			gpit = 1 - gpit;
			while (pad_poll (0));
		}
		oam_index = oam_meta_spr (64, 112 + (gpit << 4) - 4, 0, spr_player [CELL_FACING_RIGHT + 1]);
		oam_hide_rest (oam_index);
		ppu_waitnmi ();
	}

	music_stop ();
	sfx_play (SFX_DUMMY2, 1);

	bat_out ();

	return gpit;
}

void pres_common (void) {
	bat_in ();
	music_play (MUSIC_GAME_OVER);
	while (!pad_poll (0));
	bat_out ();
}

void pres_game_over (void) {
	cls ();
	_x = 11; _y = 8; pr_str ("GAME OVER!");
	_x =  4; _y = 10; pr_str ("NICE TRY, BUT NO BANANA!");
	_x =  5; _y = 12; pr_str ("DO IT BETTER NEXT TIME");
	_x =  9; _y = 14; pr_str ("MISSION FAILED");
	pres_common ();
}

void pres_ending (void) {
	cls ();
	_x = 8; _y = 8; pr_str ("CONGRATULATIONS!");
	_x = 2; _y = 10; pr_str ("YOU MANAGED TO SET THE BOMBS");
	_x = 4; _y = 12; pr_str ("AND DESTROY THE COMPUTER");
	_x = 5; _y = 14; pr_str ("MISSION ACCOMPLISHED!!");	
	pres_common ();
}

void credits (void) {
	pal_bg (palts0);
	pal_spr (palss0);
	cls ();
	oam_clear (); scroll (0, 0);

	_x = 3; _y = 8; pr_str ("SGT. HELMET - TRAINING DAY");
	_x = 0; _y = 11; pr_str ("(C) 2013,2026 BY THE MOJON TWINS");
	_x = 4; _y = 13; pr_str ("DESIGN:ANJUEL");
	_x = 4; _y = 14; pr_str ("NES PORT:NA-TH-AN");
	_x = 4; _y = 15; pr_str ("SMS PORT:MK1_SMS");

	pal_bright (0);
	bat_in ();

	rdt = 0;
	while (!(pad_poll (0) & (PAD_START | PAD_A | PAD_B)) && rdt < 250) {
		ppu_waitnmi ();
		++ rdt;
	};

	bat_out ();
}
