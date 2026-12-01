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

// In-game messages: the text bar (CPC: ingame_text on the top line).
// It covers map row 11 (char rows 22-23, the bottom copy row of each room;
// the top would clash with the sprite HUD): row 22 blank, row 23 the text
// centred.
// Drawn through the update list, 16 chars a frame; shown TB_FRAMES frames,
// then the map row is restored from map_buff, 4 metatiles a frame.
// A room change redraws the map, so the bar is drawn again if still on.

#define TB_ROW			22
#define TB_FRAMES		150
#define TB_IDLE			0
#define TB_DRAW			1
#define TB_SHOW			2
#define TB_RESTORE		3

const unsigned char *ingame_msg;
unsigned char tb_phase, tb_i, tb_timer, tb_len, tb_col, tb_crow;
#ifdef MAP_SCROLL_VERTICAL
	unsigned int tb_cy;		// map character row of the bar, fixed while it is up
#endif

void ingame_text (const unsigned char *s) {
	// Skip leading spaces (the CPC strings are padded) and centre it
	while (*s == ' ') ++ s;
	ingame_msg = s;
	tb_len = 0; while (s [tb_len]) ++ tb_len;
	while (tb_len && s [tb_len - 1] == ' ') -- tb_len;
	tb_col = (32 - tb_len) >> 1;
	tb_phase = TB_DRAW; tb_i = 0; tb_timer = TB_FRAMES;
	#ifdef MAP_SCROLL_VERTICAL
		scroll_frozen = 1;	// from now on, so the bar is drawn and restored in one place
	#endif
}

void textbar_do (void) {
	switch (tb_phase) {
		case TB_DRAW:
			#ifdef MAP_SCROLL_VERTICAL
				// The two character rows at the bottom of the screen, in the
				// name-table ring (up to 7 px off when cam_y isn't a multiple of 8).
				// Taken once: the restore must use the same rows.
				if (tb_i == 0) tb_cy = (cam_y >> 3) + 22;
				tb_crow = tb_cy % 28;
			#endif
			rdb = 16; while (rdb --) {
				#ifdef MAP_SCROLL_VERTICAL
					gp_addr = 0x3800 + (((tb_i < 32 ? tb_crow : (tb_crow + 1) % 28)) << 6) + ((tb_i & 31) << 1);
				#else
					if ((tb_i & 15) == 0) gp_addr = 0x3800 + ((TB_ROW + TOP_ADJUST) << 6) + (tb_i << 1);
				#endif
				rda = ' ';
				if (tb_i >= 32) {
					rdc = tb_i - 32 - tb_col;	// position in the text
					if (rdc < tb_len) rda = ingame_msg [rdc];
				}
				_n = rda - 32; ul_putc ();
				++ tb_i;
			}
			if (tb_i == 64) tb_phase = TB_SHOW;
			break;
		case TB_SHOW:
			if (-- tb_timer == 0) { tb_phase = TB_RESTORE; tb_i = 0; }
			break;
		case TB_RESTORE:
			#ifdef MAP_SCROLL_VERTICAL
				// The one or two metatile rows under the bar, whole, from the window
				{
					unsigned int r = (tb_cy + tb_i) >> 1;
					if (tb_i == 0 || r != (tb_cy >> 1)) {
						sr_row = r;
						scroll_row_send ();
					}
				}
				if (++ tb_i == 2) tb_phase = TB_IDLE;
			#else
			rdb = 4; while (rdb --) {
				_x = tb_i << 1; _y = TB_ROW + TOP_ADJUST; _t = map_buff [176 + tb_i];
				update_list_tile ();
				++ tb_i;
			}
			if (tb_i == 16) tb_phase = TB_IDLE;
			#endif
			break;
	}
	#ifdef MAP_SCROLL_VERTICAL
		scroll_frozen = (tb_phase != TB_IDLE);
	#endif
}

// Room change: the map was redrawn under the bar
void textbar_on_new_screen (void) {
	#ifdef MAP_SCROLL_VERTICAL
		return;		// nothing is redrawn when the player changes room
	#endif
	if (tb_phase == TB_RESTORE) tb_phase = TB_IDLE;
	else if (tb_phase != TB_IDLE) { tb_phase = TB_DRAW; tb_i = 0; }
}

void level_won (void) {
	sfx_play (SFX_FANFARE, 1);
	win_level = 1;
}
