// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// extra_inits.h
// Extra stuff you have to initialize before the level starts

// Reordered to save some bytes.

oprings = 0xff;

// SMS: the cycling colours have palette entries of their own: find them by
// colour in the tileset's base palette. The variant palettes (ts2 2a, ts4
// 4a / 5c) keep the same entries, so the colours come from c_pal_bg.
if (level_world == 2 || level_world == 4 || level == 17) {
	if (level_world == 2) {
		gp_gen = ts2_pal_bg; gp_tmap = pal_cyc_ts2;
	} else {
		gp_gen = (level == 13 ? ts4b_pal_bg : ts4_pal_bg); gp_tmap = pal_cyc_ts4;
	}
	gpit = 3; while (gpit --) {
		rda = 16; while (rda --) if (gp_gen [rda] == gp_tmap [gpit]) break;
		pal_cyc_idx [gpit] = rda;
		pal_cycle [gpit] = c_pal_bg [rda];
	}
}

// The colour that flashes in Ola K Ase (NES entry 11): 0x31 in ts5
if (level == 15) {
	rda = 16; while (rda --) if (c_pal_bg [rda] == 0x31) break;
	pal_elec_idx = rda;
	elec_tint = 0xff;
}

timer = 20;
elec_state_ct = 5;
somari_life = 8;

// Group all zeroes:
prings = 0; 
underwater = 0;
toggle_switch = 0;
elec_state = 0;
somari_state = somari_ct = 0;
pdying = 0;
pkill = 0;
