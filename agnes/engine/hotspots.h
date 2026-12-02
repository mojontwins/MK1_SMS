// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// hotspots.h
// Hotspot management

#include "engine/bank_code.h"

void hotspots_load (void) BANKED {
	// Copies hotspots from ROM to RAM and initializes them
#ifdef ENEMS_IN_CHRROM
	CHR_BANK (l_enems_chr_rombank [level]);
	CHR_SEEK (c_hotspots);
	CHR_SKIP_DUMMY ();	// Dummy read (NES only).
#else
	gp_gen = (unsigned char *) c_hotspots;
#endif

	for (gpit = 0; gpit < MAP_SIZE; ++ gpit) {
#ifdef ENEMS_IN_CHRROM
		ht [gpit] = CHR_READ;
		hyx [gpit] = CHR_READ;
#elif defined (HOTSPOTS_DYNAMIC)
		ht [gpit] = *gp_gen ++;
		hyx [gpit] = *gp_gen ++;
#endif
		hact [gpit] = 1;
	}
}

// Sprite frame for hotspot type t
#include "engine/bank_fixed.h"

unsigned char hotspot_frame (unsigned char t) {
#if defined (ENABLE_EASY_OBJECTS) && defined (HS_TYPE_A)
	if (t >= HS_OBJ_MIN + 2*HS_USE_OFFS && t <= HS_OBJ_MAX + 2*HS_USE_OFFS) 
		return t - 2*HS_USE_OFFS;
	else if (t >= HS_OBJ_MIN + HS_USE_OFFS && t <= HS_OBJ_MAX + HS_USE_OFFS) 
		return HS_OBJ_EMPTY;
#endif

#ifdef ENABLE_RESONATORS
	if (t == HOTSPOT_TYPE_RESONATOR && res_on) return HOTSPOT_TYPE_RESONATOR_ON;
#endif

	return t;
}

void hotspots_paint (void) {
	// The player's room
	if (hrt) {
		#ifdef MAP_SCROLL_VERTICAL
			scr_dy = pdy;
		#endif
		rdy = scr_y (hry);
		if (scr_vis) oam_index = oam_meta_spr (
			hrx, rdy, 
			oam_index, 
			spr_hs [hotspot_frame (hrt)]
		);
	}

	#ifdef MAP_SCROLL_VERTICAL
		// SMS scroller: the other room on screen shows its hotspot too. It is
		// only drawn: the player takes hotspots in his own room (hrt), and when
		// he changes room scroll_enter_room makes that room the active one.
		rdb = (n_pant == cam_room) ? cam_room + 1 : cam_room;
		if (rdb < c_map_size && ht [rdb] && hact [rdb]) {
			scr_dy = room_dy (rdb);
			rdy = scr_y (hyx [rdb] & 0xf0);
			if (scr_vis) oam_index = oam_meta_spr (
				hyx [rdb] << 4, rdy,
				oam_index,
				spr_hs [hotspot_frame (ht [rdb])]
			);
		}
	#endif
}

#include "engine/bank_code.h"

void hotspots_create (void) BANKED {
	
#if defined (HOTSPOTS_DYNAMIC) || defined (ENEMS_IN_CHRROM)

	if (ht [n_pant] && hact [n_pant]) {
		hrt = ht [n_pant];
		hrx = hyx [n_pant] << 4;
		hry = hyx [n_pant] & 0xf0;
	} else hrt = 0;

#else

	gp_gen = (unsigned char *) (c_hotspots + (n_pant << 1));
	//hrt = *gp_gen ++; rda = *gp_gen; 
	SET_FROM_PTR (hrt, gp_gen); ++ gp_gen;
	SET_FROM_PTR (rda, gp_gen);
	if (hrt && hact [n_pant]) {
		hry = rda & 0xf0; hrx = rda << 4;
	} else hrt = 0;

#endif
}

#include "engine/bank_fixed.h"
