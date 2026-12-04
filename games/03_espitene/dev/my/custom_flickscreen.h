// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Add here your code. This gets run right before checking
// for screen boundaries. Do your custom screen flicking here.
// Set flick_override to invalidate normal behaviour

// SMS: levels 6 and 8 (Bosque de Badajoz act 1 and boss, one screen wide)
// stopped the player at the left / right edges and only flicked up / down.
// The SMS engine stops the player at the edges of the map by itself, and in
// a scroll build the room changes are the scroller's, so that part is gone.

// On world 5, get killed by the bottom of the map

if ((level == 15 && n_pant >= 15) ||
	(level == 16 && n_pant >= 24)) {
	if (pry >= 192 && pvy > 0) {
		pkill = 1;
		flick_override = 1;
	}
}
