// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// extra_modules.h: mission data and helpers (port of the CPC my/ci code).
//
// Coordinates are already moved by the map expansion (cpcmap2sms): every room
// got a copy of column 11 at 12 and an extra row on top and at the bottom, so
// y' = y + 1 and x' = x + 1 when x >= 12. Pixel checks use the map pixel y,
// which is pry - 16 (py has a 16 px offset, see LVL_INI_Y).

#define MAP_PY			(pry - 16)

// Decorations and decos_to_buff are in my/helmet_decos.h (the map renderer
// is compiled before this file).

// Level names and briefings (EN). 0 = no briefing: classic missions use
// the "set 5 bombs" text.

const unsigned char * const level_names [] = {
	"FIRST BOOT!",
	"GET'EM SAFE",
	"EVIL COMPUTER",
	"NIGHT MISSION",
	"PEACE MAKER",
	"GHOST ARMY!",
	"GHOST NIGHT",
	"BIKE RENEWAL!"
};

const unsigned char * const level_briefings [] = {
	"MAKE YOUR WAY TO THE GOAL!",
	"RESCUE 5 HOSTAGES",
	0,
	0,
	"REACH THE GOAL WITH NO AMMO!",
	0,
	0,
	"BLAST THE BIKE WITH A BOMB"
};

// Prototypes for things defined later (frame.h)
void hud_show (unsigned char icon, unsigned char val);

// In-game messages: a text box that stops the game until it is dismissed
// (CPC: ingame_text on the top line).
// ingame_text () only takes the message. At the end of the frame (my/effects.h,
// before the wait for the next frame) textbox_do () sees it and:
//   - hides the sprites and draws the box: 3 character rows in the middle of
//     the screen (blank, the text centred, blank), 2 characters wider than
//     the text on each side, through the update list;
//   - waits until no button is pressed, then for button 1 or 2;
//   - puts the map back under the box (whole metatile rows) and returns:
//     the game goes on, and the sprites come back on the next frame.
// In the scroller the box rows are rows of the name-table ring; they may be
// up to 7 px off the centre of the screen (cam_y is not a multiple of 8),
// which does not show while the game is stopped.

#define TBX_ROW			10		// first screen character row of the box (rows 10-12)

const unsigned char *ingame_msg;
unsigned char tb_len, tb_col, tb_w, tb_i, tb_j;
#ifdef MAP_SCROLL_VERTICAL
	unsigned int tb_cy;		// map character row of the box top
#endif

void ingame_text (const unsigned char *s) {
	// Skip leading spaces (the CPC strings are padded) and centre it
	while (*s == ' ') ++ s;
	ingame_msg = s;
	tb_len = 0; while (s [tb_len]) ++ tb_len;
	while (tb_len && s [tb_len - 1] == ' ') -- tb_len;
}

// Next frame: the update list goes to VRAM, then it is empty again
void tb_frame (void) {
	ppu_waitnmi (); clear_update_list ();
}

void textbox_do (void) {
	if (!ingame_msg) return;

	tb_w = tb_len + 4; if (tb_w > 32) tb_w = 32;
	tb_col = (32 - tb_w) >> 1;

	// Sprites off; what the main loop has queued goes out first
	oam_clear ();
	tb_frame ();

	// The box: one character row a frame (the update list takes 32)
	#ifdef MAP_SCROLL_VERTICAL
		tb_cy = (cam_y >> 3) + TBX_ROW;
	#endif
	for (tb_j = 0; tb_j < 3; ++ tb_j) {
		#ifdef MAP_SCROLL_VERTICAL
			gp_addr = 0x3800 + (((tb_cy + tb_j) % 28) << 6) + (tb_col << 1);
		#else
			gp_addr = 0x3800 + ((TBX_ROW + TOP_ADJUST + tb_j) << 6) + (tb_col << 1);
		#endif
		for (tb_i = 0; tb_i < tb_w; ++ tb_i) {
			rda = ' ';
			if (tb_j == 1 && tb_i >= 2 && tb_i - 2 < tb_len) rda = ingame_msg [tb_i - 2];
			_n = rda - 32; ul_putc ();
		}
		tb_frame ();
	}

	// Dismiss: all buttons up, then button 1 or 2
	while (pad_poll (0) & (PAD_A | PAD_B)) tb_frame ();
	while (!(pad_poll (0) & (PAD_A | PAD_B))) tb_frame ();

	// The map under the box: the metatile rows it covers, whole
	#ifdef MAP_SCROLL_VERTICAL
		// rows tb_cy .. tb_cy + 2 are in metatile rows tb_cy / 2 .. (tb_cy + 2) / 2
		for (tb_j = 0; tb_j < 2; ++ tb_j) {
			sr_row = (tb_cy >> 1) + tb_j;
			scroll_row_send ();
			tb_frame ();
		}
	#else
		// rows 10-12 are in map rows 5 and 6, 8 metatiles a frame
		for (tb_j = 5; tb_j < 7; ++ tb_j) {
			for (tb_i = 0; tb_i < 16; ++ tb_i) {
				_x = tb_i << 1; _y = (tb_j << 1) + TOP_ADJUST; _t = map_buff [(tb_j << 4) + tb_i];
				update_list_tile ();
				if ((tb_i & 7) == 7) tb_frame ();
			}
		}
	#endif

	ingame_msg = 0;
}

void level_won (void) {
	sfx_play (SFX_FANFARE, 1);
	win_level = 1;
}
