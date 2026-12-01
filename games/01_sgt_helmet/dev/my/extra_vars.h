// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// extra_vars.h: mission state (BSS). Same names as the CPC version (my/ci).

unsigned char f_0;				// Room 21 on levels 2/5: the motorbike gag is pending
unsigned char f_1;				// Classic missions: bombs are set
unsigned char f_2;				// Level 1: hostages left
unsigned char f_3;				// Level 1: briefing pending (first entry to room 17)
unsigned char c_is_classic;		// Current level is a classic mission

#include "my/helmet_decos.h"

// Boulders vs enemies (my/on_tile_pushed.h, my/enems_custom.h)
unsigned char boulder_on, boulder_x, boulder_y, boulder_dx, boulder_dy;
