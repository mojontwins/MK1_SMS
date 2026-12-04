// MK1_SMS - Espitene
// bridge.h
// Bridge bits falling. Uses bridge_* vars defined in extra_vars.h
// SMS: positions are in the player's room (drawn through scr_y)

// SMS: in the code bank (engine/banked.h), to keep room in the fixed 32 KB
#include "engine/bank_code.h"

void bridge_create (void) BANKED {
	++ bridge_idx; bridge_idx = bridge_idx & 3;
	bridge_x [bridge_idx] = _x << 4;
	bridge_y [bridge_idx] = (_y+1) << 4;
	bridge_f [bridge_idx] = 1;
}

void bridge_do (void) BANKED {
	gpit = 4; while (gpit) { -- gpit;
		if (rdy = bridge_y [gpit]) {
			rdy += bridge_f [gpit];
			if (bridge_f [gpit] < 8) ++ bridge_f [gpit];
			if (rdy >= 208) rdy = 0;
			else oam_index = oam_meta_spr (
				bridge_x [gpit], scr_y (rdy),
				oam_index,
				ssbrk_00
			);
			bridge_y [gpit] = rdy;
		}
	}
}

#include "engine/bank_fixed.h"
