// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Add here your code. Just entered n_pant.
// Background is rendered, everything initialized.
// Screen is ON.

// Turn off ring if it is on
ring_timer = 0;

// Invalidate emmeralds
if (
	hrt == HOTSPOT_TYPE_EMMERALD && 
	pemmeralds & bits [level_world]
) hrt = 0;

// Make bosses more resistant
// Boss is always enemy 0 on screen
rdc = P_SLOT0; if (EN_T (rdc) == 0x14) en_life [rdc] = 8;

if (level_world == 3) {
	// Set underwater screens
	rda = underwater;
	timer_on = underwater = (level_act == 2 || n_pant >= 10);
	if (!underwater) timer = 20;
	if (underwater != rda) sfx_play (SFX_FLOAT, 1);

	pal_bg (underwater ? ts3_pal_bg_3a : ts3_pal_bg);
	pal_spr (underwater ? sms_pal_spr_0a : sms_pal_spr);
}

// For the split effect in the fridge zone
// SMS: no sprite 0 hit here (the NES split): see my/effects.h
water_strip = (level_world == 1 && (level != 3 || n_pant > 14));

// Reset toggle timer
toggle_timer = 0;

// Clear bridge bits
memfill (bridge_y, 0, 4);

// SMS: the border colour (sprite palette entry 0, see assets/levelset.h)
pal_col (16, underwater ? 0x14 : l_backdrop [level]);
