// MK1_SMS - Espitene
// Super custom for Espinete Bad:
// Final boss somari implementation.

// Pretty simple. four states: idle / hit / dying / end level

// SMS: in the code bank (engine/banked.h), to keep room in the fixed 32 KB
#include "engine/bank_code.h"

void somari_do (void) BANKED {
	switch (somari_state) {
		case 0:
			en_spr = 42 + ((frame_counter >> 3) & 3);
			break;
		case 1:
			en_spr = half_life ? 46 : 44;	// SMS: was in 6502 (44 | half_life << 1)
			if (somari_ct) -- somari_ct; else somari_state = 0;
			break;
		case 2:
			en_spr = 46;
			if (somari_ct) -- somari_ct; else somari_state = 3;
			break;
	}
	oam_index = oam_meta_spr (
		232, scr_y (128), 
		oam_index, 
		spr_enems [en_spr]
	);
}

#include "engine/bank_fixed.h"
