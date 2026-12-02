// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Change screen
// Very basic. Extend when needed.

void flickscreen_do_horizontal (void) {
	if (prx == 4 && 
		#if defined (PLAYER_TOP_DOWN) || !defined (ENABLE_CONVEYORS)
			pvx < 0
		#else
			(cfx + pvx) < 0
		#endif
	) {
		// SMS: not past the left edge of the map (column 0)
		rda = n_pant; while (rda >= c_map_w) rda -= c_map_w;
		if (rda) {
			-- n_pant;
			px = 244 << FIXBITS;
		} else {
			px = 4 << FIXBITS; pvx = 0;
		}
	} else if (prx == 244 && 
		#if defined (PLAYER_TOP_DOWN) || !defined (ENABLE_CONVEYORS)
			pvx > 0
		#else
			(cfx + pvx) > 0
		#endif
	) {
		// SMS: not past the right edge of the map (column c_map_w - 1)
		rda = n_pant; while (rda >= c_map_w) rda -= c_map_w;
		if (rda < c_map_w - 1) {
			++ n_pant;
			px = 4 << FIXBITS;
		} else {
			px = 244 << FIXBITS; pvx = 0;
		}
	}
}

void flickscreen_do_vertical (void) {
	#ifdef PLAYER_TOP_DOWN				

		// SMS: at the top or bottom edge of the map there is no screen to go
		// to: stay at the edge (without this, n_pant went out of the map and the
		// renderer read past the map data).
		if (pry <= 16 && pvy < 0) {
			if (n_pant >= c_map_w) {
				n_pant -= c_map_w;
				py = 192 << FIXBITS;
			} else {
				py = 16 << FIXBITS; pvy = 0;
			}
		} else if (pry >= 192 && pvy > 0) {
			if (n_pant < c_map_size - c_map_w) {
				n_pant += c_map_w;
				py = 16 << FIXBITS;
			} else {
				py = 192 << FIXBITS; pvy = 0;
			}
		}
			
	#else
		
		if (pry == 0 && pvy < 0 && n_pant >= c_map_w) {
			n_pant -= c_map_w;
			py = 192 << FIXBITS;
			#ifndef NO_V_BOOST_WHEN_FLICK
				if (pvy > -PLAYER_VY_JUMP_MAX) pvy = -PLAYER_VY_JUMP_MAX;
			#endif
		} else if (pry >= 192 && pvy > 0 && n_pant < c_map_size - c_map_w) {
			n_pant += c_map_w;
			py = 0;
		}
		
	#endif				
}
