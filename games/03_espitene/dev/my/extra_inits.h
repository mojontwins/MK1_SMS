// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// extra_inits.h
// Extra stuff you have to initialize before the level starts

// Reordered to save some bytes.

oprings = 0xff;

// SMS: the cycling colours are entries PAL_CYC_0..2 of the background
// palette (my/extra_vars.h). The variant palettes (ts2 2a, ts4 4a / 5c) keep
// the entries, so the colours come from c_pal_bg.
if (level_world == 2 || level_world == 4 || level == 17) {
	pal_cycle [0] = c_pal_bg [PAL_CYC_0];
	pal_cycle [1] = c_pal_bg [PAL_CYC_1];
	pal_cycle [2] = c_pal_bg [PAL_CYC_2];
}

if (level == 15) elec_tint = 0xff;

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
