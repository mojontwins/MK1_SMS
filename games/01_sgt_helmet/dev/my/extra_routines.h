// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// extra_routines.h (CPC my/ci/extra_routines.h). Runs every frame.

// Classic missions: set the bombs in the computer (room 0)

if (c_is_classic && n_pant == 0 && f_1 == 0 && MAP_PY < 112 && pobjs == 5) {
	f_1 = 1;
	gp_gen = (unsigned char *) decos_bombs;
	for (gpit = 0; gpit < 5; ++ gpit) {
		rda = *gp_gen; gp_gen += 2;
		_x = rda >> 4; _y = rda & 15; _t = 17; map_set ();
		sfx_play (SFX_ENHIT, 1);
		ppu_waitnmi (); clear_update_list ();
		delay (25);
	}
	ingame_text ("  DONE! NOW GO BACK TO BASE!");
}

// The motorbike gag

if (f_0 && prx < 64 && MAP_PY >= 32 && MAP_PY < 96) {
	f_0 = 0;
	sfx_play (SFX_START, 1);
	ingame_text (" HALF NEW MOTORBIKE FOR SALE!");
}

// Win conditions

switch (level) {
	case 0:
	case 4:
		// Reach the goal: top of rooms 18 or 6
		if ((n_pant == 18 || n_pant == 6) && MAP_PY < 64) level_won ();
		break;
	case 1:
		// All hostages rescued
		if (f_2 == 0) level_won ();
		break;
	case 7:
		// Carry the bomb to the bike (room 5, top left)
		if (n_pant == 5 && pobjs && MAP_PY < 64 && prx < 80) level_won ();
		break;
}

// The boulder pushed this frame has been checked against the enemies
boulder_on = 0;
