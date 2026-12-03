// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Map renderer complex:

// 1. render everything to map_buff.
// 2. paint from map_buff

// Between 1 and 2 you can stuff whatever modifications you like.

#ifdef MAP_SCROLL
	void scroll_unrle (void);
	void scroll_blit (void);
#endif

// SMS: drawing a room is set-up code: in the code bank if there is one
#include "engine/bank_code.h"

void add_tile (void) BANKED {
	map_buff [rdm] = rda;
	++ rdm;
}

void draw_scr (void) BANKED {

	// Draw Map

	rdm = 0;

	#ifdef MAP_FORMAT_PACKED
		// Get pointer
		gp_gen = c_map + (n_pant << 6) + (n_pant << 5); 

		// Draw packed
		rdit = 96; while (rdit --) {
			rdt = *gp_gen ++;
			rda = rdt >> 4; add_tile ();
			rda = rdt & 15; add_tile ();
		}
	#endif

	#ifdef MAP_FORMAT_RLE16
		rdx = rdy = 0;

		// Get pointer
		gp_gen = c_map [n_pant];

		// Packed or RLE'd?
		if (rdit = *gp_gen ++) {
			while (rdit) {
				rdct = get_byte ();
				if (rdct & 0xf0) {
					// String
					rdct = 1 + (rdct & 0x0f);
					while (rdct --) {
						rdt = get_byte ();
						rda = rdt >> 4; add_tile ();
						if (rdy < 12) { rda = rdt & 15;	 add_tile (); }
					}
				} else {
					// Counter
					rda = rdct & 0x0f;
					rdct = get_byte ();
					while (rdct --) add_tile ();
				}
			}
		} else {
			rdit = 96; while (rdit --) {
				rdt = *gp_gen ++;
				rda = rdt >> 4; add_tile ();
				rda = rdt & 15; add_tile ();
			}
		}
	#endif

	#ifdef MAP_FORMAT_RLE53
		// Get pointer
		gp_gen = c_map [n_pant];

		while (rdm < 192) {
			// rdt = *gp_gen ++;
			SET_FROM_PTR (rdt, gp_gen); 
			gp_gen ++;
			rda = rdt & 0x1f;

			rdct = rdt;
			while (rdct >= 32) {
				add_tile (); rdct -= 32;
			} add_tile ();
		}
	#endif

	#ifdef MAP_FORMAT_RLE44
		// Get pointer
		gp_gen = c_map [n_pant];

		while (rdm < 192) {
			// rdt = *gp_gen ++;
			SET_FROM_PTR (rdt, gp_gen); 
			gp_gen ++;
			rda = rdt & 0x0f;

			rdct = rdt;
			while (rdct >= 16) {
				add_tile (); rdct -= 16;
			} add_tile ();
		}
	#endif

	#ifdef MAP_FORMAT_RLE53_CHRROM
		bankswitch (c_map_chr_rom_bank);
		CHR_SEEK (c_map [n_pant]);
		CHR_SKIP_DUMMY ();	// Dummy read (NES only).

		// UNRLE into scr_buff
		while (rdm < 192) {
			rdt = CHR_READ;
			rda = rdt & 0x1f;

			rdct = rdt;
			while (rdct >= 32) {
				add_tile (); rdct -= 32;
			} add_tile ();
		}
	#endif

	#if (defined (MAP_FORMAT_RLE44_CHRROM) || defined (MAP_FORMAT_RAW_CHRROM)) && defined (MAP_SCROLL)
		scroll_unrle ();			// asm, engine/scroller_early.h
	#elif defined (MAP_FORMAT_RAW_CHRROM)
		// SMS: the screen is stored unpacked: 192 bytes straight into map_buff
		// bank_copy (c_map_chr_rom_bank, c_map [n_pant], map_buff, 192);
		// (bank_copy maps the bank in slot 2 back: this may run from a code bank)
		#asm
				ld	a, (_c_map_chr_rom_bank)
				ld	l, a
				ld	h, 0
				push	hl				; bank
				ld	a, (_n_pant)
				ld	l, a
				ld	h, 0
				add	hl, hl
				ld	de, (_c_map)
				add	hl, de
				ld	a, (hl)
				inc	hl
				ld	h, (hl)
				ld	l, a
				push	hl				; c_map [n_pant]: the screen in the bank
				ld	hl, _map_buff
				push	hl
				ld	hl, 192
				push	hl
				call	_bank_copy		; callee
		#endasm
	#elif defined (MAP_FORMAT_RLE44_CHRROM)
		bankswitch (c_map_chr_rom_bank);
		CHR_SEEK (c_map [n_pant]);
		CHR_SKIP_DUMMY ();	// Dummy read (NES only).

		// UNRLE into scr_buff
		while (rdm < 192) {
			rdt = CHR_READ;
			rda = rdt & 0x0f;

			rdct = rdt;
			while (rdct >= 16) {
				add_tile (); rdct -= 16;
			} add_tile ();
		}
	#endif

	// Edit this file to alter map_buff the way you need:
	#include "my/map_renderer_customization.h"

	// Draw decorations

	#ifdef MAP_WITH_DECORATIONS
		// Draw decorations
		if (c_decos) {
			#if defined (MAP_FORMAT_PACKED) || defined (MAP_FORMAT_RLE16)
				if (c_decos [n_pant]) {
					gp_gen = c_decos [n_pant];
			# else 
				{
			#endif

				#if defined (MAP_FORMAT_RLE44_CHRROM) || defined (MAP_FORMAT_RLE53)
					while (rda = CHR_READ) {
						if (rda & 0x80) {
							rda &= 0x7F;
							rdct = 1;
						} else {
							rdct = CHR_READ;
						}
						while (rdct --) {
							rdm = CHR_READ;
							add_tile ();
						}
					}
				#else
					while (rda = *gp_gen ++) {
						if (rda & 0x80) {
							rda &= 0x7F;
							rdct = 1;
						} else {
							// rdct = *gp_gen ++;
							SET_FROM_PTR (rdct, gp_gen); 
							++ gp_gen;
						}
						while (rdct --) {
							// rdm = *gp_gen ++;
							SET_FROM_PTR (rdm, gp_gen); 
							++ gp_gen;
							add_tile ();
						}
					}
				#endif
			}
		}
	#endif

	// Clear open locks

	#ifndef DEACTIVATE_KEYS	
		gp_gen = c_locks; rda = 0;
		gpit = c_max_bolts; while (gpit --) {
			// rdb = *gp_gen ++;
			SET_FROM_PTR (rdb, gp_gen); ++ gp_gen;
			// rdm = *gp_gen ++;
			SET_FROM_PTR (rdm, gp_gen); ++ gp_gen;
			if (n_pant == rdb) {
				if (!lkact [gpit]) add_tile ();
			}
		}	
	#endif

	// Now blit the buffer

	#ifdef MAP_SCROLL
		// Behaviours, tile_got, breakable lives: asm (engine/scroller_early.h).
		scroll_blit ();
		// Map detectors: what changes the room's behaviours is done for
		// every room decoded (propellers: "floaty" above them); the lists of
		// things animated in the player's room (propellers, shines) are made
		// when he enters it (scroll_room_lists, engine/scroller.h).
		#ifdef ENABLE_PROPELLERS
			if (propellers_on) {
				rdm = 192; while (rdm --) if (map_buff [rdm] == PROPELLER_TILE) {
					rda = rdm;
					#ifdef PROPELLERS_MAX_LENGTH
						rdc = PROPELLERS_MAX_LENGTH;
						while (rda >= 16 && rdc --)
					#else
						while (rda >= 16)
					#endif
					{
						rda -= 16;
						if (map_attr [rda]) break; else map_attr [rda] = 64;
					}
				}
			}
		#endif
		#ifdef ENABLE_TILE_CHAC_CHAC
			#error "The scroller does not do tile chac-chacs yet"
		#endif
	#else
	#if defined (ENABLE_TILE_GET) && defined (PERSISTENT_TILE_GET)
		rdd = 0;
	#endif

	_x = 0; _y = TOP_ADJUST; gp_ram = map_buff;
	for (rdm = 0; rdm < 192; ++ rdm) {
		SET_FROM_PTR (rdt, gp_ram); ++ gp_ram;

		#if defined (ENABLE_TILE_GET) && defined (PERSISTENT_TILE_GET)			
			if (tile_got [rdd] & bits [rdm & 7]) {
				#ifdef PERSISTENT_BREAKABLE
					// SMS: the same bits keep broken walls broken
					rdt = (c_behs [rdt] & 16) ? BREAKABLE_ERASE : 0;
				#else
					rdt = 0;
				#endif
			}
			if ((rdm & 7) == 7) ++ rdd;
		#endif

		map_attr [rdm] = c_behs [rdt];
		#ifdef MAP_SCROLL
			map_buff [rdm] = rdt;		// the window keeps what is drawn (rows are built from it)
		#endif

		#if defined (ENABLE_BREAKABLE) && !defined (BREAKABLES_SOFT)
			brk_buff [rdm] = 1;
		#endif

		#include "engine/mapmods/map_detectors.h"

		#ifndef MAP_SCROLL
			_t = rdt; draw_tile ();
			_x = (_x + 2) & 0x1f; if (!_x) _y += 2;
		#endif
	}
	#endif

	#if defined (ENABLE_TILE_CHAC_CHAC) && defined (CHAC_CHACS_CLEAR)
		gpit = max_chac_chacs; while (gpit --) {
			_t = CHAC_CHAC_BASE_TILE + 6;
			_x = (chac_chacs_yx [gpit] & 0xf) << 1;
			_y = ((chac_chacs_yx [gpit] & 0xf0) >> 3) + TOP_ADJUST;
			draw_tile ();
			_y += 2;
			draw_tile ();
			_y += 2;
			draw_tile ();
		}
	#endif

	// SMS: no attribute table (palettes are in the name-table words)
}

#include "engine/bank_fixed.h"
