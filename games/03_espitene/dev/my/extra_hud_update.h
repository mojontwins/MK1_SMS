// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Custom code to update the HUD. 
// SMS: the sprite HUD (engine/frame.h) shows the rings when they change

if (oprings != prings) {
	oprings = prings;
	hud_show (HUD_TILE_RINGS, prings);
}
