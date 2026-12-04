// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

	// Fanties, 8-bit (FANTY_PRECALC): the same motion as enem_fanty.h with no
	// 10.6 fixed point. The speeds, in 1/64 px per frame, are signed chars
	// (_en_mx, _en_my); the sub-pixel rests, 0..63, are in _en_x2, _en_y2
	// (fanties do not use them otherwise). The position is _en_x, _en_y.
	// Exactly the motion of the 10.6 version (FIXBITS 6).
	// SMS: the Z80 version is in engine/enems_move_asm.h.

	#ifdef ENABLE_TIMED_FANTY
		// Timed fanties wait _en_ct frames first (enem_timed_fanty.h)
		if (_en_ct) _en_ct --; else {
	#endif

	// Modify v (the player is behind if he is, with the sub-pixel rest)

	if (prx < _en_x || (prx == _en_x && ((unsigned char) px & 63) < _en_x2)) {
		_en_mx -= FANTY_A; if (_en_mx < -FANTY_MAXV) _en_mx = -FANTY_MAXV;
	} else {
		_en_mx += FANTY_A; if (_en_mx > FANTY_MAXV) _en_mx = FANTY_MAXV;
	}

	if (pry < _en_y || (pry == _en_y && ((unsigned char) py & 63) < _en_y2)) {
		_en_my -= FANTY_A; if (_en_my < -FANTY_MAXV) _en_my = -FANTY_MAXV;
	} else {
		_en_my += FANTY_A; if (_en_my > FANTY_MAXV) _en_my = FANTY_MAXV;
	}

	rdc = 0;	// Moved?

	// Horizontal: 0 .. 240

	rds16 = _en_x2 + _en_mx; _en_x2 = rds16 & 63;
	rds16 = _en_x + (rds16 >> 6);
	if (rds16 < 0) { rds16 = 0; _en_x2 = 0; }
	else if (rds16 >= 240) { if (rds16 > 240 || _en_x2) { rds16 = 240; _en_x2 = 0; } }

	if (rds16 != _en_x) {
		_en_x = rds16; rdc = 1;

		#ifdef FANTY_COLLIDES
			cy1 = (_en_y + 4) >> 4;
			cy2 = (_en_y + 11) >> 4;

			if (_en_mx > 0) {
				cx1 = cx2 = (_en_x + 11) >> 4;
				rda = ((cx2 - 1) << 4) + 4;
			} else {
				cx1 = cx2 = (_en_x + 4) >> 4;
				rda = ((cx1 + 1) << 4) - 4;
			}
			cm_two_points ();
			if ((at1 & 8) || (at2 & 8)) {
				_en_mx = -_en_mx;
				_en_x = rda; _en_x2 = 0;
			}
		#endif
	}

	// Vertical: 0 .. 176

	rds16 = _en_y2 + _en_my; _en_y2 = rds16 & 63;
	rds16 = _en_y + (rds16 >> 6);
	if (rds16 < 0) { rds16 = 0; _en_y2 = 0; }
	else if (rds16 >= 176) { if (rds16 > 176 || _en_y2) { rds16 = 176; _en_y2 = 0; } }

	if (rds16 != _en_y) {
		_en_y = rds16; rdc = 1;

		#ifdef FANTY_COLLIDES
			cx1 = (_en_x + 4) >> 4;
			cx2 = (_en_x + 11) >> 4;

			if (_en_my > 0) {
				rdb = 12;
				cy1 = cy2 = (_en_y + 11) >> 4;
				rda = ((cy2 - 1) << 4) + 4;
			} else {
				rdb = 8;
				cy1 = cy2 = (_en_y + 4) >> 4;
				rda = ((cy1 + 1) << 4) - 4;
			}

			cm_two_points ();
			if ((at1 & rdb) || (at2 & rdb)) {
				_en_my = -_en_my;
				_en_y = rda; _en_y2 = 0;
			}
		#endif
	}

	#ifdef FANTY_KILLED_BY_TILE
		// Only when it moved: the tile under it is the same otherwise
		if (rdc) {
			cx1 = (_en_x + 8) >> 4;
			cy1 = (_en_y + 8) >> 4;
			cm_two_points ();
			if (at1 & 1) {
				en_cttouched [gpit] = 8;
				enems_kill ();
			}
		}
	#endif

	#ifdef ENABLE_TIMED_FANTY
		}
	#endif

#ifdef FANTY_FAST_ANIM
	en_fr = half_life;
#else
	en_fr = (_en_x >> 3) & 1;
#endif

#ifdef FANTY_WITH_FACING
	rda = (prx < _en_x); enems_facing ();
	en_spr = _en_s + en_fr + _en_facing;
#else
	en_spr = _en_s + en_fr;
#endif
