// MK1_SMS - template
// Title screen, level screen, game over, the end: all text.
// Coordinates are characters (32 x 24). The font has ASCII 32..95: capital
// letters, digits and a few signs.

#define PRES_TITLE		0
#define PRES_LEVEL		1
#define PRES_GAME_OVER	2
#define PRES_THE_END	3

void pres (unsigned char what) {
	cls ();
	pal_bg (sms_pal_bg);
	pal_spr (sms_pal_spr);

	switch (what) {
		case PRES_TITLE:
			_x = 10; _y = 8;  pr_str ((unsigned char *) "LALA PROLOGUE");
			_x = 9;  _y = 14; pr_str ((unsigned char *) "PULSA BOTON 1!");
			_x = 5;  _y = 22; pr_str ((unsigned char *) "@ 2016 THE MOJON TWINS");
			music_play (MUSIC_TITLE);
			break;

		case PRES_LEVEL:
			_x = 12; _y = 11; pr_str (l_names [level]);		// assets/levelset.h
			break;

		case PRES_GAME_OVER:
			_x = 11; _y = 11; pr_str ((unsigned char *) "GAME OVER!");
			break;

		case PRES_THE_END:
			_x = 9; _y = 11; pr_str ((unsigned char *) "LO LOGRASTE!!!");
			break;
	}

	pal_bright (0);
	ppu_on_all ();
	while (pad_poll (0));
	fade_delay = 4;
	fade_in ();

	while (1) {
		pad_read ();
		if (pad_this_frame & (PAD_A|PAD_B|PAD_START)) break;
		ppu_waitnmi ();
	}

	music_stop ();
	fade_out ();
	oam_clear ();
	ppu_off ();
}
