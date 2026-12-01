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

// In-game messages. The text bar comes with plan step 7; for now the message
// is only remembered.
const unsigned char *ingame_msg;
void ingame_text (const unsigned char *s) {
	ingame_msg = s;
}

void level_won (void) {
	sfx_play (SFX_FANFARE, 1);
	win_level = 1;
}
