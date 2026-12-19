// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - template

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

// Graphics (smsgfx, gfx/gfx.spt): palettes, metatiles, metasprites
#include "assets/gfx_sms.h"

#include "assets/behs.h"
#include "assets/maps.h"
#include "assets/enems0.h"
#include "assets/metasprites.h"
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
	#ifdef TEXT_BOX_DIALOGUES
		#include "assets/dialogues.h"
	#endif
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
	lib_vram (LIB_BG_TILES, 0x0000);			// background patterns: tiles 0..
	lib_vram (LIB_SPR_TILES, 0x2000);			// sprite patterns: tiles 256..

	ppu_off ();
	first_game = 1;
	ntsc = ppu_system ();

	scroll (0, SCROLL_Y);

	// Main loop

	while (1) {
		pres (PRES_TITLE);

		level = 0;
		plife = PLAYER_LIFE;

		while (1) {
			pres (PRES_LEVEL);
			game_init ();
			game_loop ();

			if (game_over) {
				pres (PRES_GAME_OVER);
				break;
			}

			// DIE_AND_REINIT (or your code) asked to start this level over
			if (level_reset) continue;

			++ level;
			if (level == MAX_LEVELS) {
				pres (PRES_THE_END);
				break;
			}
		}

		first_game = 0;
	}
}
