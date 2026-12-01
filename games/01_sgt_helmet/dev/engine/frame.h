// MK1_SMS
// frame.h
// Game frame and HUD.
//
// SMS: the whole screen is play area, so the HUD is a "dynamic HUD" made of
// 4 sprites: [icon] [=] [tens] [units]. It shows the value that changed last
// (life, ammo, objects, keys...) for HUD_SHOW_FRAMES game frames; a new change
// replaces what is on. Sprites, so it also works over a scrolling map.
// Config (config.h): HUD_X, HUD_Y (screen pixels), HUD_SHOW_FRAMES and the
// sprite tiles HUD_TILE_LIFE/AMMO/OBJECTS/KEYS/EQUAL/DIGITS (from smsgfx's
// SPRCHARSET). The *_X defines of the NES HUD still enable each counter.

#include "my/game_frame.h"

unsigned char hud_ct, hud_icon, hud_val;

void hud_show (unsigned char icon, unsigned char val) {
	hud_icon = icon; hud_val = val; hud_ct = HUD_SHOW_FRAMES;
}

void hud_update (void) {
	// Detect changes. The last one detected wins, so the order is the
	// priority when several change at once (life last: shown at level start).

#if !defined (DEACTIVATE_OBJECTS) && defined (OBJECTS_X)
	if (oobjs != pobjs) {
		oobjs = pobjs;
		#ifdef OBJECTS_REMAINING
			hud_show (HUD_TILE_OBJECTS, PLAYER_MAX_OBJECTS - pobjs);
		#else
			hud_show (HUD_TILE_OBJECTS, pobjs);
		#endif
	}
#endif

#if !defined (DEACTIVATE_KEYS) && defined (KEYS_X)
	if (okeys != pkeys) {
		okeys = pkeys;
		hud_show (HUD_TILE_KEYS, pkeys);
	}
#endif

#if defined (MAX_AMMO) && defined (AMMO_X)
	if (oammo != pammo) {
		oammo = pammo;
		hud_show (HUD_TILE_AMMO, pammo);
	}
#endif

#if defined (LIFE_X)			
	if (olife != plife) {
		olife = plife;
		hud_show (HUD_TILE_LIFE, plife);
	}
#endif

	// Draw

	if (hud_ct) {
		-- hud_ct;
		rda = hud_val; rdb = 0;
		while (rda >= 10) { rda -= 10; ++ rdb; }
		oam_index = oam_spr (HUD_X, HUD_Y, hud_icon, 0, oam_index);
		oam_index = oam_spr (HUD_X + 8, HUD_Y, HUD_TILE_EQUAL, 0, oam_index);
		oam_index = oam_spr (HUD_X + 16, HUD_Y, HUD_TILE_DIGITS + rdb, 0, oam_index);
		oam_index = oam_spr (HUD_X + 24, HUD_Y, HUD_TILE_DIGITS + rda, 0, oam_index);
	}

#if defined (HS_INV_X)
	#if (defined (ENABLE_INTERACTIVES) && defined (FLAG_INVENTORY)) || (defined (ENABLE_ONLY_ONE_OBJECT) && defined (ONLY_ONE_OBJECT_FLAG))
		oam_index = oam_meta_spr (
			HS_INV_X, HS_INV_Y,
			oam_index,
			spr_hs [flags [FLAG_INVENTORY]]
		);
	#else
		oam_index = oam_meta_spr (
			HS_INV_X, HS_INV_Y,
			oam_index,
			spr_hs [pinv]
		);
	#endif
#endif

#include "my/extra_hud_update.h"
}
