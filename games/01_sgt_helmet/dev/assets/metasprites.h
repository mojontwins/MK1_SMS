// Sgt. Helmet SMS: metasprite tables

// Player: right, left, up, down x 3 cells (walk cycle 1 0 1 2, 1 = standing)
const unsigned char * const spr_player [] = {
	sspl_00, sspl_01, sspl_02,	// Right
	sspl_03, sspl_04, sspl_05,	// Left
	sspl_06, sspl_07, sspl_08,	// Up
	sspl_09, sspl_10, sspl_11	// Down
};

// Enemy metasprites
const unsigned char * const spr_enems0 [] = {
	// Linear enems (ids 1-4), 2 frames each, same frames for both facings
	ssen_00, ssen_01, 0, 0, ssen_00, ssen_01, 0, 0, // 1
	ssen_02, ssen_03, 0, 0, ssen_02, ssen_03, 0, 0, // 2
	ssen_04, ssen_05, 0, 0, ssen_04, ssen_05, 0, 0, // 3
	ssen_06, ssen_07, 0, 0, ssen_06, ssen_07, 0, 0,	// 4
	ssen_06, ssen_07, 0, 0, ssen_06, ssen_07, 0, 0,	// 5 (R1.0 had a 5th set; reuse 4 for now)

	// Ghosts = fanties (FANTY_BASE_SPRID 40), 2 frames, + 4 when facing left
	ssgh_00, ssgh_01, 0, 0, ssgh_00, ssgh_01, 0, 0,

	// Explosion (ENEMS_EXPLODING_CELL 48)
	ssexpl_00
};

// Item metasprites: nothing, object (bomb), key (keycard), refill (life), ammo
const unsigned char * const spr_hs [] = {
	0, ssit_01, ssit_02, ssit_00, ssit_03
};
