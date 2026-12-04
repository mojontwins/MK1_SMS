// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene: as the NES game, but each sprite set has its own
// labels (ssen1, ssplat1...: gfx/sprites.spt), and the bosses of worlds 0..4
// have a set of their own (spr_enems_boss). The offsets are the NES ones.

// spritesets

// Player metasprites
const unsigned char * const spr_player [] = {
	// Facing right (offset 0)
	sspl_01_a,										// Standing (offset 0)
	sspl_01_a, sspl_02_a, sspl_01_a, sspl_00_a,		// Walk cycle (offset 1)
	sspl_04, sspl_05, sspl_04, sspl_06,				// Spin
	sspl_03_a,										// Hit


	// Facing left (offset 10)
	sspl_01_b,										// Standing (offset 0)
	sspl_01_b, sspl_02_b, sspl_01_b, sspl_00_b,		// Walk cycle (offset 1)
	sspl_04, sspl_05, sspl_04, sspl_06,				// Spin
	sspl_03_b,										// Hit

};

// Enemy metasprites
// Framesets are right {anim1, anim2, attacking, dying}, right {anim1, anim2, attacking, dying}.
// Not every kind of enemy has every cell, just use 0 when N/A. dying cell will be used only if ENEMS_ENABLE_DYING_FRAME

// Benny Hill, Broken Fridge (set 1)
const unsigned char * const spr_enems1 [] = {
	// Linear enems and platforms (ids 1-4)
	ssen1_08_a, ssen1_09_a, 0, 0, ssen1_08_b, ssen1_09_b, 0, 0, // 1
	ssen1_02_a, ssen1_03_a, 0, 0, ssen1_02_b, ssen1_03_b, 0, 0, // 2
	ssen1_04_a, ssen1_05_a, 0, 0, ssen1_04_b, ssen1_05_b, 0, 0, // 3
	ssplat1_00, ssplat1_01, 0, 0, ssplat1_00, ssplat1_01, 0, 0, // Platform (4)

	// Explosion (offset 32)
	ssexpl_00,

	// Occluding (offset 33)
	ssoccl_00,

	// Monococo (type A) (offset 34)
	ssmc1_00_a, ssmc1_01_a, 0, 0, ssmc1_00_b, ssmc1_01_b, 0, 0,

	// Boss (offset 42): in spr_enems_boss
	0, 0, 0, 0, 0, 0, 0, 0,

	// Fanty (offset 50)
	ssfant1_00_a, ssfant1_01_a, 0, 0, ssfant1_00_b, ssfant1_01_b, 0, 0,

	// Pezon (offset 58)
	sspez1_00, sspez1_01
};

// Bosque de Badajoz (set 2)
const unsigned char * const spr_enems2 [] = {
	// Linear enems and platforms (ids 1-4)
	ssen2_00_a, ssen2_01_a, 0, 0, ssen2_00_b, ssen2_01_b, 0, 0, // 1
	ssen2_06_a, ssen2_07_a, 0, 0, ssen2_06_b, ssen2_07_b, 0, 0, // 2
	ssen2_04_a, ssen2_05_a, 0, 0, ssen2_04_b, ssen2_05_b, 0, 0, // 3
	ssplat2_02, ssplat2_03, 0, 0, ssplat2_02, ssplat2_03, 0, 0, // Platform (4)

	// Explosion (offset 32)
	ssexpl_00,

	// Occluding (offset 33)
	ssoccl_00,

	// Monococo (type A) (offset 34)
	ssmc2_00_a, ssmc2_01_a, 0, 0, ssmc2_00_b, ssmc2_01_b, 0, 0,

	// Boss (offset 42): in spr_enems_boss
	0, 0, 0, 0, 0, 0, 0, 0,

	// Catacrocks (offset 50)
	sstrunk2_00, sstrunk2_01, sstrunk2_02, 0,

	// Boioiongs (offset 54)
	ssbomb2_00, ssbomb2_01, 0, 0,

	// Pezon (offset 58)
	sspez2_00, sspez2_01
};

// Wet Ruins (set 3)
const unsigned char * const spr_enems3 [] = {
	// Linear enems and platforms (ids 1-4)
	ssen3_06_a, ssen3_07_a, 0, 0, ssen3_06_b, ssen3_07_b, 0, 0, // 1
	ssen3_08_a, ssen3_09_a, 0, 0, ssen3_08_b, ssen3_09_b, 0, 0, // 2
	ssen3_0A_a, ssen3_0B_a, 0, 0, ssen3_0A_b, ssen3_0B_b, 0, 0, // 3
	ssplat3_02, ssplat3_03, 0, 0, ssplat3_02, ssplat3_03, 0, 0, // Platform (4)

	// Explosion (offset 32)
	ssexpl_00,

	// Occluding (offset 33)
	ssoccl_00,

	// Steady Shooter (offset 34)
	sscan3_00, sscan3_01, sscan3_02, sscan3_03,
	0, 0, 0, 0,
};

// Crap Brain, Ola K Ase (set 4)
const unsigned char * const spr_enems4 [] = {
	// Linear enems and platforms (ids 1-4)
	ssen4_06_a, ssen4_07_a, 0, 0, ssen4_06_b, ssen4_07_b, 0, 0, // 1
	ssen4_02_a, ssen4_03_a, 0, 0, ssen4_02_b, ssen4_03_b, 0, 0, // 2
	ssen4_0A_a, ssen4_0B_a, 0, 0, ssen4_0A_b, ssen4_0B_b, 0, 0, // 3
	ssplat4_04, ssplat4_04, 0, 0, ssplat4_04, ssplat4_04, 0, 0, // Platform (4)

	// Explosion (offset 32)
	ssexpl_00,

	// Occluding (offset 33)
	ssoccl_00,

	// Steady Shooter (offset 34)
	sscan4_00, sscan4_01, sscan4_02, sscan4_03,
	0, 0, 0, 0,

	// Boss (offset 42): in spr_enems_boss
	0, 0, 0, 0, 0, 0, 0, 0,

	// Fanty (offset 50)
	ssfant4_00_a, ssfant4_01_a, 0, 0, ssfant4_00_b, ssfant4_01_b, 0, 0,
};

// The bosses of worlds 0..4 (set 5)
const unsigned char * const spr_enems_boss [] = {
	// Linear enems and platforms (ids 1-4): none
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,

	// Explosion (offset 32)
	ssexpl_00,

	// Occluding (offset 33)
	ssoccl_00,

	// (offset 34)
	0, 0, 0, 0, 0, 0, 0, 0,

	// Boss (offset 42)
	ssboss5_00_a, ssboss5_00_a, ssboss5_01_a, ssboss5_01_a,
	ssboss5_00_b, ssboss5_00_b, ssboss5_01_b, ssboss5_01_b,

	// (offset 50)
	0, 0, 0, 0,

	// Boioiongs (offset 54)
	ssbomb5_00, ssbomb5_01, 0, 0,
};

// Somari (set 6)
const unsigned char * const spr_enems5 [] = {
	ssray6_02, ssray6_02, 0, 0, ssray6_00, ssray6_01, 0, 0,		// Orb with rays
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,

	// Explosion (offset 32)
	ssexpl_00,

	// Occluding (offset 33)
	ssoccl_00,

	// Monococo (type A) (offset 34)
	ssmon6_00, ssmon6_01, 0, 0, ssmon6_00, ssmon6_01, 0, 0,

	// Boss (special) (offset 42)
	sssom6_00, sssom6_01, sssom6_02, sssom6_03,
	sssom6_04
};

// Item metasprites
// nothing, object, key, refill, emmerald, timer, toggle off, toggle on
const unsigned char * const spr_hs [] = {
	0, ssit_08, 0, ssit_02, ssit_07, ssit_01, ssit_09, ssit_0A
};
