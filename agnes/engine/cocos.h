// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Simple multidirectional fixed point cocos

void cocos_init (void) {
	coco_it = COCOS_MAX; while (coco_it --) {
		coco_slots [coco_it] = coco_it;
		coco_on [coco_it] = 0;
	}
	coco_slots_i = COCOS_MAX;
}

#ifdef COCOS_ENABLE_AIMED
	// Create a coco @ (rdx, rdy), shoot towards player

	void cocos_shoot_aimed (void) {		
		#ifdef COCOS_ROUGH_AIM
			if (coco_slots_i) {
				-- coco_slots_i; coco_it = coco_slots [coco_slots_i];

				coco_x [coco_it] = rdx << 6;
				coco_y [coco_it] = rdy << 6;

				// First prune: 8 directions.

				if (ROUGHLY_EQUAL (rdx, prx, 16)) {
					coco_vx [coco_it] = 0;
				} else if (rdx < prx) {
					coco_vx [coco_it] = COCO_V;
				} else {
					coco_vx [coco_it] = -COCO_V;
				}

				if (ROUGHLY_EQUAL (rdy, pry, 16)) {
					coco_vy [coco_it] = 0;
				} else if (rdy < pry) {
					coco_vy [coco_it] = COCO_V;
				} else {
					coco_vy [coco_it] = -COCO_V;
				}

				// Second prune: 16 directions

				// rda = dx; rdb = dy
				rda = DELTA (rdx, prx);
				rdb = DELTA (rdy, pry);
				if (ROUGHLY_EQUAL (rda, rdb, 8)) {

				} else if (rda > rdb) {
					coco_vy [coco_it] >>= 1;
				} else {
					coco_vx [coco_it] >>= 1;
				}

				coco_on [coco_it] = 1;
				sfx_play (SFX_COCO, 2);
			}


		#else
		#ifdef MAP_SCROLL
			// SMS scroller: (rdx, rdy) are in the shooter's room (cs_dx /
			// cs_dy away from the player's); the coco lives in the player's
			// room, where it can be past 0 or 255 on the section's axis. Too
			// far to aim (more than 200 px away): no shot. distance () as ints.
			coco_xi = rdx + cs_dx;
			coco_yi = rdy + cs_dy;
			rds16 = pry - coco_yi;
			if (rds16 < -200 || rds16 > 200) return;
			rdb = rds16 < 0 ? -rds16 : rds16;
			rds16 = prx - coco_xi;
			if (rds16 < -200 || rds16 > 200) return;
			rda = rds16 < 0 ? -rds16 : rds16;
			rdc = MIN (rda, rdb);
			rds16 = rda + rdb - (rdc >> 1) - (rdc >> 2) + (rdc >> 4);
			rdct = rds16 > 255 ? 255 : rds16;
		#else
			rdct = distance ();
		#endif
	
		#ifdef COCO_FAIR_D
			if (rdct > COCO_FAIR_D && coco_slots_i) 
		#else
			if (coco_slots_i)
		#endif
			{
				-- coco_slots_i; coco_it = coco_slots [coco_slots_i];
	
				#ifdef MAP_SCROLL
					coco_x [coco_it] = coco_xi << 6;
					coco_y [coco_it] = coco_yi << 6;
				#else
					coco_x [coco_it] = rdx << 6;
					coco_y [coco_it] = rdy << 6;
				#endif
	
				// Apply formula. Looks awkward but it's optimized for space and shitty compiler
				rds16 = COCO_V * rda / rdct; coco_vx [coco_it] = ADD_SIGN2 (px, coco_x [coco_it], rds16);
				rds16 = COCO_V * rdb / rdct; coco_vy [coco_it] = ADD_SIGN2 (py, coco_y [coco_it], rds16);
	
				coco_on [coco_it] = 1;
	
				sfx_play (SFX_COCO, 2);
			}	
		#endif
	}
#endif

#ifdef COCOS_ENABLE_LINEAR
	// Create a coco @ (rdx, rdy), direction rda. LEFT UP RIGHT DOWN

	void cocos_shoot_linear (void) {
		if (coco_slots_i == 0) return;

		-- coco_slots_i; coco_it = coco_slots [coco_slots_i];

		#ifdef MAP_SCROLL
			// From the shooter's room to the player's (cs_dx / cs_dy)
			coco_x [coco_it] = (rdx + cs_dx) << 6;
			coco_y [coco_it] = (rdy + cs_dy) << 6;
		#else
			coco_x [coco_it] = rdx << 6;
			coco_y [coco_it] = rdy << 6;
		#endif

		coco_vx [coco_it] = coco_dx [rda];
		coco_vy [coco_it] = coco_dy [rda];

		coco_on [coco_it] = 1;

		sfx_play (SFX_COCO, 2);
	}
#endif

void cocos_destroy (void) {
	coco_on [coco_it] = 0;
	coco_slots [coco_slots_i] = coco_it; ++ coco_slots_i;
	sfx_play (SFX_DUMMY1, 2);
}

#ifdef COCOS_DO_ASM
	#include "engine/cocos_do_asm.h"
#else
void cocos_do (void) {
	coco_it = COCOS_MAX; while (coco_it) {
		-- coco_it;
		if (coco_on [coco_it]) {
		// Move
		coco_x [coco_it] += coco_vx [coco_it];
		coco_y [coco_it] += coco_vy [coco_it];

		#ifndef MAP_SCROLL
			rdx = coco_x [coco_it] >> FIXBITS;
		#endif

		#ifdef MAP_SCROLL
			// SMS scroller: the position in the player's room, as ints. It may
			// be in the other room on screen: along the section's axis the
			// window, in the player's room, starts at 0 (V: 16) or one room
			// before.
			coco_xi = coco_x [coco_it] >> FIXBITS; rdx = coco_xi;
			coco_yi = coco_y [coco_it] >> FIXBITS;
			if (sec_axis) {
				rds16 = (n_pant == cam_room) ? 0 : -256;
				if (coco_xi < rds16 || coco_xi > rds16 + 496 || (unsigned int) coco_yi > 208) {
					cocos_destroy (); continue;
				}
			} else {
				rds16 = (n_pant == cam_room) ? 16 : 16 - 192;
				if ((unsigned int) coco_xi > 248 || coco_yi < rds16 || coco_yi > rds16 + 384 - 8) {
					cocos_destroy (); continue;
				}
			}

			// Render: X past 0..255 through the HAL's sprite offset
			scr_dx = pdx + (coco_xi & 0xff00); scr_dy = pdy;
			rdm = scr_yi (coco_yi);
			if (scr_vis) oam_index = oam_spr (
				coco_xi, rdm, 
				COCO_PATTERN, 
				COCO_PALETTE, 
				oam_index
			);
			scr_dx = pdx;

			#ifdef COCO_COLLIDES
				// The window: rows past the player's room (V) or columns (H)
				// are the other room
				if (sec_axis) {
					rds16 = (coco_xi + 4) >> 4;		// -16 .. 31
					rda = (n_pant == cam_room ? 0 : 1) + (rds16 >> 4);
					if (rda > 1 || (rda && cam_room2 == 0xff)) { cocos_destroy (); continue; }
					rdm = win_attr [16 + (rda ? 192 : 0) + ((((unsigned char) coco_yi + 4 - 16) >> 4) << 4) + (rds16 & 15)];
				} else {
					rdm = map_attr [((coco_xi + 4) >> 4) + (((coco_yi + 4 - 16) >> 4) << 4)];
				}
				if (rdm & 8) {
					cocos_destroy (); continue;
				}
			#endif

			// The player can only be hit inside his room 8-bit range
			if (coco_xi < 0 || coco_xi > 255 || coco_yi < 0 || coco_yi > 255) continue;
			rdy = coco_yi;
		#else
			rdy = coco_y [coco_it] >> FIXBITS;
			
			// Out of bounds?
			if (
				// Optimization: if rdx < 0, it will wrap around,
				// rdx < 0 ||
				rdx > 248 ||
				
				// Optimization: if rdy < 0, it will wrap around,
				// so this is more or less the same as doing
				// coco_y [coco_it] < 0 || coco_y [coco_it] > (200<<FIXBITS)
				rdy > 208
			) {
				cocos_destroy (); continue;
		}

		// Render
			rdm = scr_y (rdy);
			if (scr_vis) oam_index = oam_spr (
				rdx, rdm, 
				COCO_PATTERN, 
				COCO_PALETTE, 
				oam_index
			);

		#ifdef COCO_COLLIDES
			rdm = map_attr [((rdx + 4) >> 4) | ((rdy + 4 - 16) & 0xf0)];
			if (rdm & 8) {
				cocos_destroy (); continue;
			}
		#endif
		#endif

		// Collide w/player
		if (pflickering == 0 && 
			rdx + 7 >= prx && 
			rdx <= prx + 7 && 
			rdy + 7 + PLAYER_COLLISION_VSTRETCH_FG >= pry && 
			rdy <= pry + 12
		) {
			en_sg_2 = 1;
			#include "my/on_player_coco.h"
				pkill = en_sg_2;
			cocos_destroy ();
		}		
		}
	}
}
#endif
