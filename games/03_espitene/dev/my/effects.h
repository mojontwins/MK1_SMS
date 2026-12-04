// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Effects - This code gets included right before waiting for next NMI
// Add here palette cycles/etc, splits...

	// Do a palette cycle in the jungle
	// SMS: the three entries are pal_cyc_idx [] (my/extra_inits.h)
	if ((level_world == 2 || level_world == 4 || level == 17) && (real_frame_counter & 7) == 0) {
		rda = pal_cycle [2];
		pal_cycle [2] = pal_cycle [1]; pal_col (pal_cyc_idx [2], pal_cycle [2]);
		pal_cycle [1] = pal_cycle [0]; pal_col (pal_cyc_idx [1], pal_cycle [1]);
		pal_cycle [0] = rda;           pal_col (pal_cyc_idx [0], pal_cycle [0]);
	}

	// Do a split in the fridge
	// SMS: a line interrupt (hal_split) scrolls the water strip (the last row
	// of the room, lines 176..191) by the frame counter, as the NES split at
	// sprite 0 did. Not in vertical sections: the strip moves up and down
	// with the map there.
	if (water_strip
		#ifdef MAP_SCROLL
			&& (sec_axis == SCROLL_H || sec_len == 1)
		#endif
	) hal_split (176, real_frame_counter); else hal_split (0, 0);

	// Level 5 flashing should be 50Hz in PAL and 60Hz in NTSC
	// So we put it here.

	if (level == 15) {
		if (elec_state == 2) {
			pal_bg (half_life ? ts5_pal_bg : ts5_pal_bg_5a);
			if (real_frame_counter & 1) sfx_play (1, 2);
		}
		// SMS: the NES darkened everything (colour emphasis) but while the
		// rays are on. Here: one step down of pal_bright, on changes only.
		rda = (elec_state == 2) ? 4 : 3;
		if (rda != elec_tint) { elec_tint = rda; pal_bright (rda); }
	}
