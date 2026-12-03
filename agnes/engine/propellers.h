// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Simple propellers

void propellers_add (void) {
	// Store YX for animation
	prp_yx [prp_idx ++] = rdm;
}

void propellers_do (void) {
	rdb = half_life << 1;
	gpit = prp_idx; while (gpit --) {
		rda = prp_yx [gpit];
		#ifdef MAP_SCROLL
			// The player's room, where the name table has it now (not
			// at all: it will be drawn from the window when it comes in)
			gp_addr = scroll_room_nt_addr ((rda & 0xf) << 1, (rda >> 3) & 0xfe);
			if (!gp_addr) continue;
		#else
		// SMS: NT_ADDR (sms_runtime/engine_sms.h), 2 bytes a cell
		gp_addr = NT_ADDR ((rda & 0xf) << 1, ((rda >> 3) & 0xfe) + TOP_ADJUST);
		#endif
		_n = rdb + PROPELLERS_BASE_PATTERN; ul_putc ();
		++ _n; ul_putc ();
	}
}

