// MK1_SMS - template
// player_frame_selector.h
// Selects the correct metasprite upon player state: use the player variables
// p* and end up with a correct index into spr_player (assets/metasprites.h)
// in psprid.

if (ppossee || pgotten) {
	if (pvx > PLAYER_VX_MIN || pvx < -PLAYER_VX_MIN) {
		psprid = CELL_WALK_CYCLE + ((prx >> 3) & 3);
	} else {
		psprid = CELL_IDLE;
	}
} else {
	psprid = CELL_AIRBORNE;
}

psprid += pfacing;
