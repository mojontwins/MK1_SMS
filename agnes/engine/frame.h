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

// The 4 sprites, written straight into the HAL's SAT shadow (page
// hal_sat_hi: Y of sprite n at n, X/tile at $80 + 2n), like oam_spr does.
// ~180 cycles instead of 4 oam_spr calls from C. Values 0..99.
void hud_draw (void) {
	#asm
			EXTERN	hal_sat_hi
			ld	a, (_hud_val)
			ld	b, HUD_TILE_DIGITS - 1		; tens tile
		.hud_draw_tens
			inc	b
			sub	10
			jr	nc, hud_draw_tens
			add	10 + HUD_TILE_DIGITS
			ld	c, a						; units tile

			ld	a, (_oam_index)
			rrca
			rrca
			and	$3f
			ld	l, a						; first sprite #
			ld	h, hal_sat_hi
			ld	a, HUD_Y - 1				; the SMS draws sprites one line lower
			ld	(hl), a
			inc	l
			ld	(hl), a
			inc	l
			ld	(hl), a
			inc	l
			ld	(hl), a

			ld	a, l
			sub	3
			add	a, a
			or	$80
			ld	l, a
			ld	(hl), HUD_X
			inc	l
			ld	a, (_hud_icon)
			ld	(hl), a
			inc	l
			ld	(hl), HUD_X + 8
			inc	l
			ld	(hl), 0 + HUD_TILE_EQUAL
			inc	l
			ld	(hl), HUD_X + 16
			inc	l
			ld	(hl), b
			inc	l
			ld	(hl), HUD_X + 24
			inc	l
			ld	(hl), c

			ld	a, (_oam_index)
			add	16
			ld	(_oam_index), a
	#endasm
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

#if defined (KILLED_X) && defined (HUD_TILE_KILLED)
	if (okilled != pkilled) {
		okilled = pkilled;
		hud_show (HUD_TILE_KILLED, pkilled);
	}
#endif

#if defined (LIFE_X)			
	if (olife != plife) {
		olife = plife;
		hud_show (HUD_TILE_LIFE, plife);
	}
#endif

	// Draw

	#ifdef MAP_SCROLL
		// The HUD is fixed on screen: no sprite X offset (the last object
		// drawn left hal_spr_dx set to its room)
		hal_spr_dx = 0;
	#endif

	if (hud_ct) {
		-- hud_ct;
		hud_draw ();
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
