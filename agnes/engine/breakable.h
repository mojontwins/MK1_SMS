// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// breakable.h
// Manages breakable blocks and animations

#ifdef BREAKABLE_ANIM
	void breakable_do_anim (void) {
		do_process_breakable = 0;
		gpit = BREAKABLE_MAX; while (gpit --) {
			if (brkf [gpit]) {
				++ brkf [gpit];
				if (brkf [gpit] == BREAKABLE_MAX_FRAMES) {
					brkf [gpit] = 0;
					_x = brkx [gpit]; _y = brky [gpit]; _t = BREAKABLE_ERASE;
					#ifdef MAP_SCROLL_VERTICAL
						// SMS scroller: finish it in the room where it broke
						if (brkr [gpit] != n_pant) {
							if (ROOM_IN_WINDOW (brkr [gpit])) {
								ctx_room = brkr [gpit]; scroll_room_ctx ();
							} else {
								// That room left the screen: it will be decoded
								// broken when it comes back
								#ifdef PERSISTENT_BREAKABLE
									tg_all [(brkr [gpit] << 4) + (brkr [gpit] << 3) + ((_y << 1) | (_x > 7))] |= bits [_x & 7];
								#endif
								continue;
							}
						}
					#endif
					#include "my/on_tile_break.h"
					#ifdef PERSISTENT_BREAKABLE
						tile_got [(_y << 1) | (_x > 7)] |= bits [_x & 7];
					#endif
					map_set ();
					#ifdef MAP_SCROLL_VERTICAL
						if (ctx_on) scroll_room_back ();
					#endif
				} else {
					do_process_breakable = 1;
				}
			}
		}
	}
#endif

// Break _x, _y
void breakable_break (void) {
	gpaux = COORDS (_x, _y);
	#ifndef BREAKABLES_SOFT
		if (brk_buff [gpaux] < BREAKABLE_LIFE) {
			++ brk_buff [gpaux];
		} else 
	#endif
	{
		sfx_play (SFX_BREAKH, 1);
#ifdef BREAKABLE_ANIM
		// Unsafe but short & fast. Adjust BREAKABLE_MAX if this breaks your game
		gpit = BREAKABLE_MAX; while (gpit --) {
			if (!brkf [gpit]) {
				do_process_breakable = 1;
				brkf [gpit] = 1;
				brkx [gpit] = _x;
				brky [gpit] = _y;
				#ifdef MAP_SCROLL_VERTICAL
					brkr [gpit] = n_pant;	// the room being worked on (scroll_room_ctx)
				#endif
				_t = BREAKABLE_BREAKING;
				map_set ();					// Break tile!
				sfx_play (SFX_BREAKB, 1);
				break;						// HA HA HA
			}
		}
#else
		_t = BREAKABLE_ERASE;
		#include "my/on_tile_break.h"
					#ifdef PERSISTENT_BREAKABLE
						tile_got [(_y << 1) | (_x > 7)] |= bits [_x & 7];
					#endif
		map_set ();
#endif		
	}
}
