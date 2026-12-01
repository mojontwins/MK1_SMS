// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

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

// Librarian resources: music, SFX, graphics (assets/res.h, by agnes_lib)
#include "assets/res.h"

// **************
// * const data *
// **************

#include "engine/precalcs.h"
#include "assets/palettes.h"
#include "assets/behs.h"
#include "assets/maps.h"
#include "assets/enems0.h"
#include "assets/enems1.h"
#include "assets/enems2.h"
#include "assets/enems3.h"
#include "assets/enems4.h"
#include "assets/spritedata.h"
#include "assets/tiledata.h"
#include "assets/metasprites.h"
#include "assets/custom_texts.h"
#ifdef ENABLE_COMPILED_ENEMS
	#include "assets/compiled_enems.h"
#endif
#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
	#include "assets/interactives.h"
#endif
#ifdef MULTI_LEVEL
	#include "assets/levelset.h"
#endif

// SMS: title/frame/cuts screens are text for now (my/pres.h, my/game_frame.h)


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
#ifdef MAP_SCROLL_VERTICAL
	#include "engine/scroller.h"
#endif
#if (defined (ACTIVATE_SCRIPTING) && defined (ENABLE_EXTERN_CODE)) || defined (ENABLE_COMPILED_ENEMS)
	#include "my/extern.h"
#endif
#include "engine/frame.h"
#include "my/pres.h"
#ifdef ACTIVATE_SCRIPTING
	#include "assets/mscnes.h"
#endif
#include "mainloop/flickscreen.h"
#include "mainloop.h"

// *************
// Main function
// *************

void sms_load_graphics (void) {
	lib_vram (LIB_BG_TILES, 0x0000);		// background patterns: tiles 0..
	lib_vram (LIB_SPR_TILES, 0x2000);		// sprite patterns: tiles 256..
}

void main(void) {
	// SMS: graphics go to VRAM once (assets/gfx_sms.h); no CHR banks
	sms_load_graphics ();

	ppu_off ();
	first_game = 1;
	ntsc = ppu_system ();

	credits ();

	scroll (0, SCROLL_Y);
	
	// Main loop

	while (1) {	

		// Title. Levels always start at 0; the cheat (UP+1+2) skips levels.

#ifdef MULTI_LEVEL
		pres_title ();
		level = 0;
#endif

		// Levels loop

		while (1) {
			plife = PLAYER_LIFE;		// Per level (l_max_life)
			pres_level ();
			game_init (); 
			game_loop ();

			if (game_over) {
				pres_game_over ();
				// Continue? (CPC: offered from level 1 on)
				if (level && pres_continue ()) continue;
				break;
			} 

			++ level;
			if (level < MAX_LEVELS) pres_zone_clear ();
			if (level == MAX_LEVELS) {
				pres_ending ();
				break;
			}
		}

		first_game = 0;
	}
}
