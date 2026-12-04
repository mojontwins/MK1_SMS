// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Uses neslib and related tools by Shiru

// Comment this when you are done
//#define DEBUG
#define DEBUG_LEVEL		0
#define DEBUG_SCR_INI	20
#define DEBUG_INI_X		14
#define DEBUG_INI_Y		5
//

#define MAX_BOLTS 16 // max 32, make it as small as possible.

#include "neslib_sms.h"
#include "engine_sms.h"

#include "definitions.h"
#include "config.h"
#include "autodefs.h"

// Librarian resources: music, SFX, graphics, maps, enemies (assets/res.h, by agnes_lib)
#include "assets/res.h"

// **************
// * const data *
// **************

#include "engine/precalcs.h"

// Graphics (smsgfx): sprites, the font, one background set per tileset, the
// pictures and the text screens' font
#include "assets/gfx_spr.h"
#include "assets/gfx_font.h"
#include "assets/gfx_ts0.h"
#include "assets/gfx_ts1.h"
#include "assets/gfx_ts2.h"
#include "assets/gfx_ts3.h"
#include "assets/gfx_ts4.h"
#include "assets/gfx_ts4b.h"
#include "assets/gfx_ts5.h"
#include "assets/gfx_ts5b.h"
#include "assets/gfx_title.h"
#include "assets/gfx_cuts0.h"
#include "assets/gfx_cuts1.h"
#include "assets/gfx_cuts2.h"
#include "assets/gfx_textscr.h"

#include "assets/behs.h"
#include "assets/maps.h"
#include "assets/enems00.h"
#include "assets/enems01.h"
#include "assets/enems02.h"
#include "assets/enems10.h"
#include "assets/enems11.h"
#include "assets/enems12.h"
#include "assets/enems20.h"
#include "assets/enems21.h"
#include "assets/enems22.h"
#include "assets/enems30.h"
#include "assets/enems31.h"
#include "assets/enems32.h"
#include "assets/enems40.h"
#include "assets/enems41.h"
#include "assets/enems42.h"
#include "assets/enems50.h"
#include "assets/enems51.h"
#include "assets/enems52.h"
#include "assets/metasprites.h"
#include "assets/custom_texts.h"
#ifdef ENABLE_COMPILED_ENEMS
	#include "assets/compiled_enems.h"
#endif
#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
	#include "assets/interactives.h"
#endif
#ifdef MULTI_LEVEL
	#ifdef MAP_SCROLL_SECTIONS
		#include "assets/sections.h"
	#endif
	#include "assets/levelset.h"
#endif

// RAM (no zero page on the SMS: everything is ordinary RAM)
#include "ram/zp.h"
#include "ram/bss.h"

// *************
// Main includes
// *************

#include "engine/prototypes.h"
#include "engine/printer.h"
#include "engine/general.h"
#include "engine/scroller_early.h"
#ifdef SPR_STREAM_RES
	#include "engine/spr_stream.h"
#endif
#ifdef ENABLE_TEXT_BOX
	#include "engine/textbox.h"
#endif
#include "my/extra_modules.h"
#ifdef ENABLE_BREAKABLE
	#include "engine/breakable.h"
#endif
#include "engine/hotspots.h"
#ifdef ENABLE_PROPELLERS
	#include "engine/propellers.h"
#endif
#ifdef ENABLE_TILE_CHAC_CHAC
	#include "engine/tile_chac_chac.h"
#endif
#ifdef ENABLE_SHINES
	#include "engine/shines.h"
#endif
#ifdef ENABLE_INTERACTIVES
	#include "engine/interactives.h"
#endif
#ifdef ENABLE_COCOS
	#include "engine/cocos.h"
#endif
#include "engine/player.h"
#include "engine/enengine.h"
#if (defined (ACTIVATE_SCRIPTING) && defined (ENABLE_EXTERN_CODE)) || defined (ENABLE_COMPILED_ENEMS)
	#include "my/extern.h"
#endif
#include "engine/frame.h"
#include "my/pres.h"
#ifdef ACTIVATE_SCRIPTING
	#include "assets/mscnes.h"
#endif
#include "mainloop/flickscreen.h"
#ifdef MAP_SCROLL
	#include "engine/scroller.h"
#endif
#include "mainloop.h"

// *************
// Main function
// *************

void game_do (void) {
	pres (PRES_LEVEL);
	// SMS: the pictures and text screens used the sprite tiles and the font's
	lib_vram (LIB_SPR_TILES, 0x0000);
	lib_vram (LIB_FONT_TILES, 0x2000);
	game_init ();
	game_loop ();
}

void game_ending (void) {
	rdm = 4; cutscene ();
	pres (PRES_THE_END);
	free_play = 1;
}

void main (void) {
	// SMS: sprite patterns at $0000 (tiles 0..255), the common ones loaded
	// once; the background (font + tileset, tiles 256..) and the level's
	// sprite set are loaded per level (mainloop/asset_setup.h).
	spr_tiles_at (0);
	lib_vram (LIB_SPR_TILES, 0x0000);
	lib_vram (LIB_FONT_TILES, 0x2000);			// the font: tiles 256..319
	ul_attr = FONT_FIRST >> 8;					// text: tiles 256+

	ppu_off ();
	ntsc = ppu_system ();

	// Main loop

	first_game = 1;
	while (1) {
		title ();	// level* vars are set there.

		plife = PLAYER_LIFE;

		if (free_play == 0) {
			if (level == 0) {
				music_play (MUSIC_CUTS);
				rdm = 0; cutscene ();
				rdm = 1; cutscene ();
				music_stop ();
			} else level = base_level [level];
		}

		#ifdef TEST_LEVEL
			// Test builds (build.sh -DTEST_LEVEL=n): start at level n
			level = TEST_LEVEL;
		#endif

		// Game loop

		while (1) {
			if (select_level) {
				zone_select ();
				select_level = 0;
			}

			scroll (0, SCROLL_Y);
			level_world = base_world [level];
			level_act = base_act [level];
			game_do ();

			if (game_over) {
				level_reset = 0;
				pres (PRES_GAME_OVER);
				break;
			} else if (level_reset) {
				// Do nothing
			} else {
				// Level was finished
				if (!free_play || level_act < 2) {
					++ level;
					if (level == MAX_LEVELS) {
						music_play (MUSIC_CUTS);
						rdm = 2; cutscene ();
						if (pemmeralds != 0x3f) {
							rdm = 3; cutscene ();
							free_play = select_level = 1;
							level = 0;
						} else {
							game_ending ();
						}
					}
				} else if (pemmeralds == 0x3f) {
					game_ending ();
				}
				if (free_play && level_act == 2) select_level = 1;
			}
		}

		first_game = 0;
	}
}
