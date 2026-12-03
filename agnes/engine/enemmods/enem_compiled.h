// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Compiled enemies!
// needs a const unsigned char *en_behptr [ENEMS_MAX];
// needs endx [8], endy [8] from precalcs.h

if (_en_ct) {
	switch (_en_state) {
		case 0:
			// Idling
			break;
		case 1:
			// Moving

			// TODO Add collision
			rdx = _en_x; _en_x += _en_mx;
			rdy = _en_y; _en_y += _en_my;

			break;
	}

	-- _en_ct;

} else {
	#include "engine/enemmods/enem_compiled_choose.h"
}

en_spr = en_rawv [gpit];
switch (_en_state) {
	case 0:
		en_spr += ((frame_counter >> 3) & 1); 
		break;
	case 1:
		en_spr += en_fr;
		break;
}
