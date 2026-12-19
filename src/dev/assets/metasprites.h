// MK1_SMS - template
// Sprite tables. The cells (sspl_*, ssen_*, ssit_*) come from gfx/gfx.spt:
// _a = as drawn (facing right), _b = mirrored (facing left).

// Player
const unsigned char * const spr_player [] = {
	// Facing right (offset 0)
	sspl_01_a,										// Standing (offset 0)
	sspl_02_a, sspl_01_a, sspl_00_a, sspl_01_a,		// Walk cycle (offset 1)
	sspl_00_a,										// Airborne (offset 5)

	// Facing left (offset 6)
	sspl_01_b,
	sspl_02_b, sspl_01_b, sspl_00_b, sspl_01_b,
	sspl_00_b
};

// Enemies. 8 cells each: facing right {anim1, anim2, attacking, dying},
// facing left {anim1, anim2, attacking, dying}. 0 = not used.
const unsigned char * const spr_enems0 [] = {
	ssen_00_a, ssen_01_a, 0, 0, ssen_00_b, ssen_01_b, 0, 0,		// 1
	ssen_02_a, ssen_03_a, 0, 0, ssen_02_b, ssen_03_b, 0, 0,		// 2
	ssen_04_a, ssen_05_a, 0, 0, ssen_04_b, ssen_05_b, 0, 0,		// 3
	ssen_06_a, ssen_07_a, 0, 0, ssen_06_b, ssen_07_b, 0, 0		// 4 (platform)
};

// Hotspots, by type: nothing, object, key, refill (HOTSPOT_TYPE_* in config.h)
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00
};
