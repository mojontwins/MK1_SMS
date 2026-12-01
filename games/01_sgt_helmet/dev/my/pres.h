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

// Centered string on row y
void pr_centered (unsigned char y, const unsigned char *str) {
	gp_gen = (unsigned char *) str; rda = 0; while (*gp_gen ++) ++ rda;
	_x = (32 - rda) >> 1; _y = y; pr_str ((unsigned char *) str);
}

unsigned char pres_title (void) {
	cls ();
	pr_centered (6, "SGT. HELMET");
	pr_centered (8, "TRAINING DAY");
	pr_centered (10, "EDICION DEFINITIVA");
	pr_centered (16, "PRESS BUTTON 1 OR 2");
	bat_in ();
	music_play (MUSIC_TITLE);

	while (1) {
		pad0 = pad_poll (0);
		if (pad0 & (PAD_A | PAD_B | PAD_START)) break;
		oam_index = oam_meta_spr (124, 112, 0, spr_player [CELL_FACING_RIGHT + 1]);
		oam_hide_rest (oam_index);
		ppu_waitnmi ();
	}

	music_stop ();
	sfx_play (SFX_DUMMY2, 1);

	bat_out ();

	return 0;
}

const unsigned char * const level_numbers [] = {
	"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4", "LEVEL 5", "LEVEL 6", "LEVEL 7", "LEVEL 8"
};

// Level intro: number, name, briefing (CPC: level_screen.h)
void pres_level (void) {
	pal_bg (palts0);
	pal_spr (palss0);
	cls ();
	pr_centered (8, level_numbers [level]);
	pr_centered (11, level_names [level]);
	if (level_briefings [level]) pr_centered (14, level_briefings [level]);
	else pr_centered (14, "SET 5 BOMBS IN EVIL COMPUTER");

	bat_in ();
	rdt = 0;
	while (!(pad_poll (0) & (PAD_A | PAD_B | PAD_START)) && rdt < 150) {
		ppu_waitnmi ();
		++ rdt;
	}
	bat_out ();
}

// Continue? Button 1 = yes, button 2 = no
unsigned char pres_continue (void) {
	cls ();
	pr_centered (10, "CONTINUE?");
	pr_centered (12, "BUTTON 1: YES");
	pr_centered (13, "BUTTON 2: NO ");
	bat_in ();
	while (1) {
		pad0 = pad_poll (0);
		if (pad0 & PAD_B) { rda = 1; break; }
		if (pad0 & PAD_A) { rda = 0; break; }
		ppu_waitnmi ();
	}
	bat_out ();
	return rda;
}

void pres_common_m (unsigned char m) {
	bat_in ();
	music_play (m);
	while (!pad_poll (0));
	music_stop ();
	bat_out ();
}

#define pres_common() pres_common_m (MUSIC_GAME_OVER)

// Level won (CPC: zone_clear, with the stage clear tune)
void pres_zone_clear (void) {
	cls ();
	pr_centered (11, "ZONE CLEAR!");
	bat_in ();
	music_play (MUSIC_CLEAR);
	rdt = 0;
	while (!(pad_poll (0) & (PAD_A | PAD_B | PAD_START)) && rdt < 250) {
		ppu_waitnmi ();
		++ rdt;
	}
	music_stop ();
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
	pr_centered (10, "ALL 8 MISSIONS COMPLETE.");
	pr_centered (12, "YOU ARE NOW A REAL SOLDIER!");
	pr_centered (14, "MISSION ACCOMPLISHED!!");
	pres_common_m (MUSIC_TITLE);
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
