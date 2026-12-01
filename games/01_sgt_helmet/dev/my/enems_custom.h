// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// enems_custom.h: runs for every live enemy, before it moves. _en_* are the
// working copies. (CPC my/ci/on_tile_pushed.h)
//
// A boulder pushed onto an enemy of type 3+: type 3 dies; the rest are pushed
// one tile along, and die if that's off screen or into an obstacle.
// Types 1-2 can't be killed (as with bullets, PLAYER_BULLETS_MIN_KILLABLE).

if (boulder_on && (_en_t & 63) >= 3) {
	if (
		((_en_y & 0xf0) == boulder_y || ((_en_y + 15) & 0xf0) == boulder_y) &&
		((_en_x & 0xf0) == boulder_x || ((_en_x + 15) & 0xf0) == boulder_x)
	) {
		rdb = 1;
		if ((_en_t & 63) != 3) {
			rdb = 0;
			if (boulder_dx) {
				if (boulder_dx & 0x80) _en_x = (_en_x - 1) & 0xf0; else _en_x = (_en_x + 16) & 0xf0;
				if (_en_x >= 240) rdb = 1;
				else {
					rdx = _en_x >> 4; rdy = (_en_y - 16) >> 4; rdm = (_en_y - 1) >> 4;
					if ((ATTR (rdx, rdy) & 8) || (ATTR (rdx, rdm) & 8)) rdb = 1;
				}
			} else {
				if (boulder_dy & 0x80) _en_y = (_en_y - 1) & 0xf0; else _en_y = (_en_y + 16) & 0xf0;
				if (_en_y < 16 || _en_y > 192) rdb = 1;
				else {
					rdy = (_en_y - 16) >> 4; rdx = _en_x >> 4; rdm = (_en_x + 15) >> 4;
					if ((ATTR (rdx, rdy) & 8) || (ATTR (rdm, rdy) & 8)) rdb = 1;
				}
			}
			#ifdef ENEMS_NEED_FP
				_enf_x = _en_x << FIXBITS; _enf_y = _en_y << FIXBITS;
			#endif
		}
		if (rdb) {
			en_life [gpit] = 1;
			enems_hit ();
			sfx_play (SFX_STEPON, 1);
		}
	}
}
