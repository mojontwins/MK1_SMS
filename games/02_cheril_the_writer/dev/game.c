// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Cheril the Writer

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

// Graphics (smsgfx): sprites, and one background set per tileset
#include "assets/gfx_spr.h"
#include "assets/gfx_font.h"
#include "assets/gfx_ts0.h"
#include "assets/gfx_ts1.h"
#include "assets/gfx_ts2.h"
#include "assets/gfx_ts3.h"
#include "assets/gfx_screens.h"

#include "assets/behs.h"
#include "assets/maps.h"
#include "assets/enems0.h"
#include "assets/enems1.h"
#include "assets/enems2.h"
#include "assets/enems3.h"
#include "assets/enems4.h"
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

// Custom backgrounds (levels 2 and 3): data banks (map/level*_bg.MAP)
#include "my/bgs.h"

// SMS: title and cutscene pictures are resources (my/pres.h)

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

void main (void) {
	// SMS: sprite patterns at $0000 (tiles 0..255), the common ones loaded
	// once; the background (font + tileset, tiles 256..) and the level's
	// sprite set are loaded per level (mainloop/asset_setup.h).
	spr_tiles_at (0);
	lib_vram (LIB_SPR_TILES, 0x0000);
	lib_vram (LIB_FONT_TILES, 0x2000);			// the font: tiles 256..319
	ul_attr = FONT_FIRST >> 8;					// text and propellers: tiles 256+

	ppu_off ();
	first_game = 1;
	ntsc = ppu_system ();

	scroll (0, SCROLL_Y);

	// Main loop

	while (1) {

		pres (PRES_TITLE);

		#ifdef MULTI_LEVEL
			level = 0;
		#endif
		plife = PLAYER_LIFE;

		// Game loop

		while (1) {
			pres (PRES_CUTSCENE);
			pres (PRES_LEVEL);
			// SMS: the pictures used the sprite tiles and the font's
			lib_vram (LIB_SPR_TILES, 0x0000);
			lib_vram (LIB_FONT_TILES, 0x2000);
			game_init ();
			game_loop ();

			if (game_over) {
				pres (PRES_GAME_OVER);
				break;
			} else {
				#ifdef MULTI_LEVEL
					level ++;
					if (level == MAX_LEVELS)
				#endif
				{
					pres (PRES_CUTSCENE);
					pres (PRES_THE_END);
					break;
				}
			}
		}

		first_game = 0;
	}
}
