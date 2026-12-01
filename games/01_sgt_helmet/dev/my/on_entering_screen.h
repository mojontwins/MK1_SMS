// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// on_entering_screen.h (CPC my/ci/entering_screen.h). Screen is on.

textbar_on_new_screen ();

// Back to base with the bombs set: mission accomplished
if (n_pant == 23 && f_1) level_won ();

// Messages

gp_gen = (unsigned char *) level_briefings [level];
if (c_is_classic) {
	gp_gen = (unsigned char *) " SET 5 BOMBS IN EVIL COMPUTER";
	if (n_pant == 0) {
		gp_gen = f_1 ? 
			(unsigned char *) "BOMBS ARE SET! RETURN TO BASE!" :
			(unsigned char *) "  SET BOMBS IN EVIL COMPUTER";
	} else if (level > 4 && n_pant < 23) {
		gp_gen = (unsigned char *) " KILL GHOSTS TO COLLECT KEYS!";
	}
}
if (gp_gen && (level != 1 || (n_pant == 17 && f_3))) ingame_text (gp_gen);
f_3 = 0;

// The motorbike gag, levels 2 and 5
f_0 = (n_pant == 21 && (level == 2 || level == 5));
