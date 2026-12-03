// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Interactives definition

void interactives_paint (void) {
	#ifdef MAP_SCROLL
		scr_dx = pdx; scr_dy = pdy;
	#endif
	gpit = interactives_index; while (gpit --) {
		rda = interactives_f [gpit];
		#ifdef MAP_SCROLL
			rdy = scr_y (interactives_yx [gpit] & 0xf0);
			if (scr_vis)
		#endif
		oam_index = oam_meta_spr (
			interactives_yx [gpit] << 4, 
			#ifdef MAP_SCROLL
				rdy,
			#else
				(interactives_yx [gpit] & 0xf0) + SPRITE_ADJUST,
			#endif
			oam_index,
			spr_hs [rda & 0x80 ? flags [rda & 0x7f] : rda]
		);
	}
	#if defined (MAP_SCROLL) && defined (INTERACTIVES_FROM_CODE)
		// The other room on screen shows its interactives too (only drawn:
		// the player deals with his room's, interactives_create on entering)
		rdb = (n_pant == cam_room) ? cam_room2 : cam_room;
		if (rdb != 0xff && (gp_gen = c_interactives)) {
			scroll_scr_room (rdb);
			while ((rda = *gp_gen ++) != 0xff) {
				if (rda == rdb) {
					rdm = 16 + *gp_gen ++; rda = *gp_gen ++;
					rdy = scr_y (rdm & 0xf0);
					if (scr_vis) oam_index = oam_meta_spr (
						rdm << 4, rdy,
						oam_index,
						spr_hs [rda & 0x80 ? flags [rda & 0x7f] : rda]
					);
				} else gp_gen += 2;
			}
			scr_dx = pdx; scr_dy = pdy;
		}
	#endif
}

#include "engine/bank_code.h"

#ifdef INTERACTIVES_FROM_CODE
	void interactives_create (void) BANKED {
		gp_gen = c_interactives; if (!gp_gen) return;
		interactives_index = 0;
		while ((rda = *gp_gen ++) != 0xff) {
			if (rda == n_pant) {
				interactives_yx [interactives_index] = 16 + *gp_gen ++;
				interactives_f [interactives_index ++] = *gp_gen ++;
			} else gp_gen += 2;
		}
	}
#else
	void interactives_add (void) BANKED {
		interactives_yx [interactives_index] = sc_x;
		interactives_f [interactives_index ++] = sc_y;
	}
#endif

#include "engine/bank_fixed.h"
