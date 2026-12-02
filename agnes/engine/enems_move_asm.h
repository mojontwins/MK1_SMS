// MK1_SMS - enems_move () in Z80.
// Included by engine/enengine.h when ENEMS_MOVE_ASM is defined (config.h).
//
// This is the C enems_move () of enengine.h, line by line, for the
// configuration Sgt. Helmet uses (see the #error list below). The C it
// replaces is kept next to each piece of asm as a ";" comment, so the two can
// be read side by side. The C version stays in enengine.h and is the
// reference: build without ENEMS_MOVE_ASM to go back to it.
//
// What is asm: the slot loop, the scroller room context, the type switch,
// the linear, fanty and pursuer movers, the player and bullet collision
// tests, and drawing the sprite. What stays in C (rare, called from here):
// enems_custom () (the game hook), enems_touched () (explosion + recoil),
// enems_player_collision (), enems_bullet_hit (), enems_hit (), enems_kill (),
// cocos_shoot_aimed (), rand8 (). They are the same functions the C version
// calls, and they work on the same globals (gpit, _en_*, rda...).
//
// The asm writes the same globals the C writes, in the same order, so the
// game state is the same, frame by frame. test/emu: the A/B test runs both
// builds with the same input and compares all of game RAM every frame.
//
// Notes for reading it:
// - Every C variable is the global of the same name, with a leading "_"
//   (_en_x is "__en_x"). Nothing is kept in registers across a call.
// - "(x + k) >> 4" in C is an int: for x + k > 255 it gives 16. em_sh4 does
//   the same, with the carry as bit 8.
// - Comments must not contain apostrophes or double quotes (the C
//   preprocessor reads #asm blocks too).

#if defined (ENEMS_MOVE_ASM) && ( \
	!defined (PLAYER_TOP_DOWN) || !defined (ENEMS_MAY_DIE) || \
	defined (ENABLE_RESONATORS) || defined (ENABLE_SIMPLE_WARPERS) || \
	defined (ENEMS_INVINCIBILITY) || defined (ENEMS_CAN_RESPAWN) || \
	defined (PLAYER_PUNCHES) || defined (PLAYER_KICKS) || \
	defined (ENABLE_SHOOTIES) || defined (ENABLE_PUNCHIES) || \
	defined (ENABLE_STEADY_SHOOTERS) || defined (ENABLE_HOMING_FANTY) || \
	defined (ENABLE_TIMED_FANTY) || defined (ENABLE_SAW) || \
	defined (ENABLE_PEZONS) || defined (ENABLE_CHAC_CHAC) || \
	defined (ENABLE_MONOCOCOS) || defined (ENABLE_CATACROCKS) || \
	defined (ENABLE_BOIOIONG) || defined (ENABLE_COMPILED_ENEMS) || \
	!defined (WALLS_STOP_ENEMIES) || defined (PLAYER_SAFE_LANDING) || \
	(defined (ENABLE_FANTY) && (!defined (FANTY_COLLIDES) || !defined (FANTY_WITH_FACING) || defined (FANTY_FAST_ANIM))) \
	)
	#error "ENEMS_MOVE_ASM: this configuration uses enemy features the asm enems_move does not have yet. Remove ENEMS_MOVE_ASM from config.h (the C version is used), or extend engine/enems_move_asm.h."
#endif

// Configuration, for the IF ... ENDIF of the asm
#ifdef MAP_SCROLL_VERTICAL
	#asm
			defc EM_SCROLL = 1
	#endasm
#else
	#asm
			defc EM_SCROLL = 0
	#endasm
#endif
#ifdef ENABLE_FANTY
	#asm
			defc EM_FANTY = 1
	#endasm
#else
	#asm
			defc EM_FANTY = 0
	#endasm
#endif
#ifdef FANTY_KILLED_BY_TILE
	#asm
			defc EM_FANTY_KILLED_BY_TILE = 1
	#endasm
#else
	#asm
			defc EM_FANTY_KILLED_BY_TILE = 0
	#endasm
#endif
#ifdef ENABLE_PURSUERS
	#asm
			defc EM_PURSUERS = 1
	#endasm
#else
	#asm
			defc EM_PURSUERS = 0
	#endasm
#endif
#ifdef PURSUERS_MAY_FIRE
	#asm
			defc EM_PURSUERS_MAY_FIRE = 1
	#endasm
#else
	#asm
			defc EM_PURSUERS_MAY_FIRE = 0
	#endasm
#endif
#ifdef PLAYER_CAN_FIRE
	#asm
			defc EM_FIRE = 1
	#endasm
#else
	#asm
			defc EM_FIRE = 0
	#endasm
#endif

void enems_move (void) {
	#asm
			; touched = 0;
			xor	a
			ld	(_touched), a

		IF EM_SCROLL
				; Scroller: 6 slots, two rooms. The HAL rotates the sprite order already.
				; en_far = 0;
				; for (gpit = 0; gpit < EN_SLOTS; ++ gpit) {
				ld	(_en_far), a
				ld	(_gpit), a
			.em_slot
				; Enemy room context: its half of the window, its offset on screen,
				; its persistence index. For an enemy in the other room, pry / py are
				; the player as seen from that room: the real place near the boundary
				; (en_far 2), else far above (pry 0) or far below (pry 255) (en_far 1).

				; scroll_en_player_ctx ();
				call	em_player_ctx

				; if (EN_T (gpit) == 0) continue;
				ld	a, (_gpit)
				call	en_rec_hl			; HL = &en_rec [gpit], type first
				ld	a, (hl)
				or	a
				jp	z, em_next

				; rdb = en_bank_room [gpit >= 3];
				ld	hl, _en_bank_room
				ld	a, (_gpit)
				cp	3
				jr	c, em_c1
				inc	hl
			.em_c1
				ld	a, (hl)
				ld	(_rdb), a

				; if (rdb >= MAP_H) continue;
				cp	MAP_H
				jp	nc, em_next

				; if (rdb == cam_room) { map_attr = win_attr + 16; en_dy = win_dy0; }
				; else { map_attr = win_attr + 16 + 192; en_dy = win_dy0 + 192; }
				ld	b, a
				ld	hl, (_win_dy0)
				ld	de, _win_attr + 16
				ld	a, (_cam_room)
				cp	b
				jr	z, em_c2
				ld	bc, 192
				add	hl, bc
				ex	de, hl
				add	hl, bc
				ex	de, hl
			.em_c2
				ld	(_map_attr), de
				ld	(_en_dy), hl

				; scr_dy = en_dy;
				ld	(_scr_dy), hl

				; en_offs = rdb * 3 - (gpit >= 3 ? 3 : 0);
				ld	a, (_rdb)
				ld	b, a
				add	a, a
				add	a, b
				ld	b, a
				ld	a, (_gpit)
				cp	3
				ld	a, b
				jr	c, em_c3
				sub	3
			.em_c3
				ld	(_en_offs), a

				; en_room = rdb;
				; if (rdb != n_pant) {
				;	sv_pry = pry; sv_py = py;
				;	rds16 = pry + pdy - en_dy;
				;	if (rds16 < 0) { pry = 0; en_far = 1; }
				;	else if (rds16 > 255) { pry = 255; en_far = 1; }
				;	else { pry = rds16; en_far = 2; }
				;	py = pry << FIXBITS;
				; }
				ld	a, (_rdb)
				ld	(_en_room), a
				ld	b, a
				ld	a, (_n_pant)
				cp	b
				jr	z, em_body
				ld	a, (_pry)
				ld	(_sv_pry), a
				ld	hl, (_py)
				ld	(_sv_py), hl
				ld	l, a
				ld	h, 0
				ld	de, (_pdy)
				add	hl, de
				ld	de, (_en_dy)
				or	a
				sbc	hl, de
				ld	(_rds16), hl
				ld	c, 1				; en_far
				bit	7, h
				jr	z, em_c4
				xor	a				; < 0: pry = 0
				jr	em_c6
			.em_c4
				ld	a, h
				or	a
				ld	a, 255
				jr	nz, em_c6			; > 255: pry = 255
				ld	a, l				; fits: the real place
				inc	c
			.em_c6
				ld	(_pry), a
				ld	b, a
				ld	a, c
				ld	(_en_far), a
				ld	l, b
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	(_py), hl
		ELSE
				; Flick screen: 3 slots, a different one first every frame.
				; ++ en_initial; if (en_initial >= 3) en_initial = 0;
				ld	a, (_en_initial)
				inc	a
				cp	3
				jr	c, em_f1
				xor	a
			.em_f1
				ld	(_en_initial), a

				; gpit = en_initial;
				ld	(_gpit), a

				; gpjt = 3; while (gpjt --) {
				ld	a, 3
				ld	(_gpjt), a
			.em_slot
				ld	a, (_gpjt)
				ld	b, a
				dec	a
				ld	(_gpjt), a
				ld	a, b
				or	a
				ret	z

				;	gpit += 2; if (gpit > 2) gpit -= 3;
				ld	a, (_gpit)
				add	a, 2
				cp	3
				jr	c, em_f2
				sub	3
			.em_f2
				ld	(_gpit), a
		ENDIF

		.em_body
			; Copy arrays -> temporal vars (asm)
			; if (EN_T (gpit) == 0) continue;
			ld	a, (_gpit)
			call	en_rec_hl			; HL = &en_rec [gpit], type first
			ld	a, (hl)
			or	a
			jp	z, em_next

			; enems_load_vars ();
			call	_enems_load_vars

			; if (_en_t == 0) continue;
			ld	a, (__en_t)
			or	a
			jp	z, em_next

			; en_is_alive = !(en_flags [gpit] & EN_STATE_DEAD);
			ld	hl, _en_flags
			call	em_idx
			ld	a, (hl)
			and	EN_STATE_DEAD
			ld	a, 0
			jr	nz, em_b1
			inc	a
		.em_b1
			ld	(_en_is_alive), a

			; Clear selected sprite. Means do not render (can/will be overwritten):
			; en_spr = 0xff;
			ld	a, 0xff
			ld	(_en_spr), a

			; touched state control
			; en_spr_x_mod = 0;
			xor	a
			ld	(_en_spr_x_mod), a

			; if (en_cttouched [gpit]) {
			;	enems_touched ();
			; } else
			ld	hl, _en_cttouched
			call	em_idx
			ld	a, (hl)
			or	a
			jr	z, em_b2
			call	_enems_touched
			jp	em_render
		.em_b2

			; Enemy is considered active if...
			; if (en_is_alive) {
			ld	a, (_en_is_alive)
			or	a
			jp	z, em_render

			; SMS: custom hook for live enemies, before they move (my/enems_custom.h).
			; enems_custom ();
			call	_enems_custom

			; Gotten preliminary:
			; pregotten = (prx + 7 >= _en_x && prx <= _en_x + 15);
			ld	c, 0
			ld	hl, __en_x
			ld	a, (_prx)
			add	a, 7
			jr	c, em_b3			; >= 256: true
			cp	(hl)
			jr	c, em_b4
		.em_b3
			ld	a, (hl)
			add	a, 15
			jr	c, em_b31
			ld	hl, _prx
			cp	(hl)
			jr	c, em_b4
		.em_b31
			inc	c
		.em_b4
			ld	a, c
			ld	(_pregotten), a

			; Select frame upon screen position:
			; en_fr = ((((_en_mx) ? _en_x : _en_y) + 4) >> 3) & 1;
			ld	a, (__en_mx)
			or	a
			ld	a, (__en_x)
			jr	nz, em_b5
			ld	a, (__en_y)
		.em_b5
			add	a, 4
			rrca
			rrca
			rrca
			and	1
			ld	(_en_fr), a

			; switch (_en_t & 63) {
			;	case 1: case 2: case 3: case 4: enem_linear.h
			;	case 6: enem_fanty.h
			;	case 7: enem_pursuers.h
			; }
			ld	a, (__en_t)
			and	63
			jr	z, em_switched
			cp	5
			jp	c, em_linear
		IF EM_FANTY
				cp	6
				jp	z, em_fanty
		ENDIF
		IF EM_PURSUERS
				cp	7
				jp	z, em_pursuer
		ENDIF

		.em_switched
			; Store corrent sprite frame as calculated
			; en_spr_id [gpit] = en_spr;
			ld	hl, _en_spr_id
			call	em_idx
			ld	a, (_en_spr)
			ld	(hl), a

			; If player is dead no interaction is possible
			; if (!pkill) {
			ld	a, (_pkill)
			or	a
			jr	nz, em_bullets

			; Is enemy collidable? If not, exit
			; if (en_is_alive == 0 || en_cttouched [gpit] || (_en_t == 7 && _en_state != 2)) goto skipdo;
			ld	a, (_en_is_alive)
			or	a
			jp	z, em_render
			ld	hl, _en_cttouched
			call	em_idx
			ld	a, (hl)
			or	a
			jp	nz, em_render
		IF EM_PURSUERS
				ld	a, (__en_t)
				cp	7
				jr	nz, em_k1
				ld	a, (__en_state)
				cp	2
				jp	nz, em_render
			.em_k1
		ENDIF

			; Collide with player
			; if (touched == 0 && en_far != 1 && collide ()) {
			;	enems_player_collision ();
			; }
			ld	a, (_touched)
			or	a
			jr	nz, em_k2
		IF EM_SCROLL
				ld	a, (_en_far)
				dec	a				; en_far 1: out of reach
				jr	z, em_k2
		ENDIF
			call	_collide
			ld	a, l
			or	a
			jr	z, em_k2
			call	_enems_player_collision
		.em_k2

			; Is enemy killable? If not, exit
			; if (touched) goto skipdo;
			ld	a, (_touched)
			or	a
			jp	nz, em_render
			; }

		.em_bullets
		IF EM_FIRE
				; Bullets
				; bi = MAX_BULLETS; while (bi --) if (bst [bi] && broom [bi] == en_room) {
				;	(broom: scroller only; bullets are local to their room)
				;	if (_en_t != 7 || _en_state == 2)
				;	if (collide_in (bx [bi] + 3, by [bi] + 3, _en_x, _en_y)) {
				;		(ints: bx + 3 in [_en_x, _en_x + 15] and the same for y)
				;		enems_bullet_hit ();
				;		break;
				;	}
				; }
				; Here B = bi + 1 and HL = &bst [bi]. bi is written when the loop ends,
				; with the value the C leaves in it: the bullet that hit, or 255.
				; The conditions that do not depend on the bullet are tested once.
			IF EM_PURSUERS
					ld	a, (__en_t)
					cp	7
					jr	nz, em_bl0
					ld	a, (__en_state)
					cp	2
					jr	nz, em_bl_none
				.em_bl0
			ENDIF
				ld	hl, _bst + MAX_BULLETS - 1
				ld	b, MAX_BULLETS
			.em_bl
				ld	a, (hl)
				or	a
				jr	nz, em_bl_test
			.em_bl_next
				dec	hl
				djnz	em_bl
			.em_bl_none
				ld	a, 255
				ld	(_bi), a
				jr	em_render
			.em_bl_test
			IF EM_SCROLL
					push	hl
					ld	de, _broom - _bst
					add	hl, de
					ld	a, (_en_room)
					cp	(hl)
					pop	hl
					jr	nz, em_bl_next
			ENDIF
				push	hl
				push	bc
				ld	de, _bx - _bst
				add	hl, de
				ld	a, (__en_x)
				call	em_in16
				jr	nc, em_bl_miss
				pop	bc
				pop	hl
				push	hl
				push	bc
				ld	de, _by - _bst
				add	hl, de
				ld	a, (__en_y)
				call	em_in16
				jr	nc, em_bl_miss
				pop	bc
				pop	hl
				dec	b
				ld	a, b
				ld	(_bi), a
				call	_enems_bullet_hit
				jr	em_render
			.em_bl_miss
				pop	bc
				pop	hl
				jr	em_bl_next
		ENDIF

		.em_render
			; skipdo:
			; Render enemy metasprite en_spr
			; if (en_spr != 0xff) {
			;	rdy = scr_y (_en_y);
			;	if (scr_vis) oam_index = oam_meta_spr (
			;		_en_x + en_spr_x_mod, rdy,
			;		oam_index,
			;		spr_enems [en_spr]
			;	);
			; }
			ld	a, (_en_spr)
			cp	0xff
			jr	z, em_store
		IF EM_SCROLL
				ld	a, (__en_y)
				ld	l, a
				call	_scr_y
				ld	a, l
				ld	(_rdy), a
				ld	a, (_scr_vis)
				or	a
				jr	z, em_store
		ELSE
				ld	a, (__en_y)
				add	a, 0 + SPRITE_ADJUST
				ld	(_rdy), a
		ENDIF
			ld	a, (_en_spr_x_mod)
			ld	b, a
			ld	a, (__en_x)
			add	a, b
			ld	l, a
			push	hl				; x
			ld	a, (_rdy)
			ld	l, a
			push	hl				; y
			ld	a, (_oam_index)
			ld	l, a
			push	hl				; sprid
			ld	a, (_en_spr)
			ld	l, a
			ld	h, 0
			add	hl, hl
			ld	de, (_spr_enems)
			add	hl, de
			ld	e, (hl)
			inc	hl
			ld	d, (hl)
			push	de				; data
			call	_oam_meta_spr
			ld	a, l
			ld	(_oam_index), a

		.em_store
			; Update arrays
			; enems_update_unsigned_char_arrays ();
			call	_enems_update_unsigned_char_arrays

		.em_next
		IF EM_SCROLL
				; ++ gpit (end of the for loop)
				ld	a, (_gpit)
				inc	a
				ld	(_gpit), a
				cp	EN_SLOTS
				jp	c, em_slot
				; }
				; scroll_en_player_ctx ();
				; scr_dy = pdy;
				call	em_player_ctx
				ld	hl, (_pdy)
				ld	(_scr_dy), hl
				ret
		ELSE
				jp	em_slot
		ENDIF

			; ----------------------------------------------------------------------------
			; enem_linear.h - Good ol patrollers (types 1 to 4)
			; ----------------------------------------------------------------------------
		.em_linear
			; if (!en_status [gpit] || half_life) {
			ld	hl, _en_status
			call	em_idx
			ld	a, (hl)
			or	a
			jr	z, em_l1
			ld	a, (_half_life)
			or	a
			jp	z, em_l_face
		.em_l1
			; Horizontal
			; _en_x += _en_mx;
			ld	a, (__en_mx)
			ld	b, a
			ld	a, (__en_x)
			add	a, b
			ld	(__en_x), a

			; cy1 = _en_y >> 4;
			; cy2 = (_en_y + 15) >> 4;
			ld	a, (__en_y)
			ld	b, 0
			call	em_sh4
			ld	(_cy1), a
			ld	a, (__en_y)
			ld	b, 15
			call	em_sh4
			ld	(_cy2), a

			; if (_en_mx < 0) {
			;	cx1 = cx2 = _en_x >> 4;
			; } else {
			;	cx1 = cx2 = (_en_x + 15) >> 4;
			; }
			ld	a, (__en_mx)
			ld	b, 0
			or	a
			jp	m, em_l2
			ld	b, 15
		.em_l2
			ld	a, (__en_x)
			call	em_sh4
			ld	(_cx1), a
			ld	(_cx2), a

			; cm_two_points ();
			; en_collx = at1 | at2;
			call	_cm_two_points
			ld	a, (_at1)
			ld	b, a
			ld	a, (_at2)
			or	b
			ld	(_en_collx), a

			; Vertical
			; _en_y += _en_my;
			ld	a, (__en_my)
			ld	b, a
			ld	a, (__en_y)
			add	a, b
			ld	(__en_y), a

			; cx1 = _en_x >> 4;
			; cx2 = (_en_x + 15) >> 4;
			ld	a, (__en_x)
			ld	b, 0
			call	em_sh4
			ld	(_cx1), a
			ld	a, (__en_x)
			ld	b, 15
			call	em_sh4
			ld	(_cx2), a

			; if (_en_my < 0) {
			;	cy1 = cy2 = _en_y >> 4;
			; } else {
			;	cy1 = cy2 = (_en_y + 15) >> 4;
			; }
			ld	a, (__en_my)
			ld	b, 0
			or	a
			jp	m, em_l3
			ld	b, 15
		.em_l3
			ld	a, (__en_y)
			call	em_sh4
			ld	(_cy1), a
			ld	(_cy2), a

			; cm_two_points ();
			; en_colly = at1 | at2;
			call	_cm_two_points
			ld	a, (_at1)
			ld	b, a
			ld	a, (_at2)
			or	b
			ld	(_en_colly), a

			; Change direction ?
			; if (_en_x == _en_x1 || _en_x == _en_x2 || en_collx) _en_mx = -_en_mx;
			ld	a, (__en_x)
			ld	hl, __en_x1
			cp	(hl)
			jr	z, em_l4
			ld	hl, __en_x2
			cp	(hl)
			jr	z, em_l4
			ld	a, (_en_collx)
			or	a
			jr	z, em_l5
		.em_l4
			ld	a, (__en_mx)
			neg
			ld	(__en_mx), a
		.em_l5
			; if (_en_y == _en_y1 || _en_y == _en_y2 || en_colly) _en_my = -_en_my;
			ld	a, (__en_y)
			ld	hl, __en_y1
			cp	(hl)
			jr	z, em_l6
			ld	hl, __en_y2
			cp	(hl)
			jr	z, em_l6
			ld	a, (_en_colly)
			or	a
			jr	z, em_l_face
		.em_l6
			ld	a, (__en_my)
			neg
			ld	(__en_my), a
			; }

		.em_l_face
			; rda = _en_mx ? (_en_mx < 0) : (_en_my < 0); enems_facing ();
			;	(enems_facing: _en_facing = rda << 2;)
			ld	a, (__en_mx)
			or	a
			jr	nz, em_l7
			ld	a, (__en_my)
		.em_l7
			rlca
			and	1
			ld	(_rda), a
			add	a, a
			add	a, a
			ld	(__en_facing), a

			; en_spr = _en_s + en_fr + _en_facing;
			ld	b, a
			ld	a, (_en_fr)
			add	a, b
			ld	b, a
			ld	a, (__en_s)
			add	a, b
			ld	(_en_spr), a
			jp	em_switched

		IF EM_FANTY
				; ----------------------------------------------------------------------------
				; enem_fanty.h - Fanties (type 6). _enf_* are 10.6 fixed point ints.
				; ----------------------------------------------------------------------------
			.em_fanty
				; Modify v
				; if (px < _enf_x) {
				;	_enf_vx -= FANTY_A; if (_enf_vx < -FANTY_MAXV) _enf_vx = -FANTY_MAXV;
				; } else {
				;	_enf_vx += FANTY_A; if (_enf_vx > FANTY_MAXV) _enf_vx = FANTY_MAXV;
				; }
				ld	hl, (_px)
				ld	de, (__enf_x)
				call	em_lt16
				ld	hl, (__enf_vx)
				call	em_fanty_v
				ld	(__enf_vx), hl

				; if (py < _enf_y) {
				;	_enf_vy -= FANTY_A; if (_enf_vy < -FANTY_MAXV) _enf_vy = -FANTY_MAXV;
				; } else {
				;	_enf_vy += FANTY_A; if (_enf_vy > FANTY_MAXV) _enf_vy = FANTY_MAXV;
				; }
				ld	hl, (_py)
				ld	de, (__enf_y)
				call	em_lt16
				ld	hl, (__enf_vy)
				call	em_fanty_v
				ld	(__enf_vy), hl

				; Horizontal
				; _enf_x += _enf_vx;
				; if (_enf_x < 0) _enf_x = 0;
				; if (_enf_x > 15360) _enf_x = 15360;
				; _en_x = _enf_x >> 6;
				ld	hl, (__enf_x)
				ld	de, (__enf_vx)
				ld	bc, 15360
				call	em_fanty_pos
				ld	(__enf_x), hl
				call	em_hl_shr6
				ld	(__en_x), a

				; if (_enf_vx) {
				ld	hl, (__enf_vx)
				ld	a, h
				or	l
				jp	z, em_fa_v

				;	cy1 = (_en_y + 4) >> 4;
				;	cy2 = (_en_y + 11) >> 4;
				ld	a, (__en_y)
				ld	b, 4
				call	em_sh4
				ld	(_cy1), a
				ld	a, (__en_y)
				ld	b, 11
				call	em_sh4
				ld	(_cy2), a

				;	if (_enf_vx > 0) {
				;		cx1 = cx2 = (_en_x + 11) >> 4;
				;		rda = ((cx2 - 1) << 4) + 4;
				;	} else {
				;		cx1 = cx2 = (_en_x + 4) >> 4;
				;		rda = ((cx1 + 1) << 4) - 4;
				;	}
				bit	7, h
				jr	nz, em_fa1
				ld	a, (__en_x)
				ld	b, 11
				call	em_sh4
				ld	(_cx1), a
				ld	(_cx2), a
				dec	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				add	a, 4
				jr	em_fa2
			.em_fa1
				ld	a, (__en_x)
				ld	b, 4
				call	em_sh4
				ld	(_cx1), a
				ld	(_cx2), a
				inc	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				sub	4
			.em_fa2
				ld	(_rda), a

				;	cm_two_points ();
				;	if ((at1 & 8) || (at2 & 8)) {
				;		_enf_vx = -_enf_vx;
				;		_en_x = rda;
				;		_enf_x = rda << FIXBITS;
				;	}
				; }
				call	_cm_two_points
				ld	a, (_at1)
				ld	b, a
				ld	a, (_at2)
				or	b
				and	8
				jr	z, em_fa_v
				ld	hl, (__enf_vx)
				call	em_neg_hl
				ld	(__enf_vx), hl
				ld	a, (_rda)
				ld	(__en_x), a
				call	em_a_shl6
				ld	(__enf_x), hl

			.em_fa_v
				; Vertical
				; _enf_y += _enf_vy;
				; if (_enf_y < 0) _enf_y = 0;
				; if (_enf_y > 11264) _enf_y = 11264;
				; _en_y = _enf_y >> 6;
				ld	hl, (__enf_y)
				ld	de, (__enf_vy)
				ld	bc, 11264
				call	em_fanty_pos
				ld	(__enf_y), hl
				call	em_hl_shr6
				ld	(__en_y), a

				; if (_enf_vy) {
				ld	hl, (__enf_vy)
				ld	a, h
				or	l
				jp	z, em_fa_tile

				;	cx1 = (_en_x + 4) >> 4;
				;	cx2 = (_en_x + 11) >> 4;
				ld	a, (__en_x)
				ld	b, 4
				call	em_sh4
				ld	(_cx1), a
				ld	a, (__en_x)
				ld	b, 11
				call	em_sh4
				ld	(_cx2), a

				;	if (_enf_vy > 0) {
				;		rdb = 12;
				;		cy1 = cy2 = (_en_y + 11) >> 4;
				;		rda = ((cy2 - 1) << 4) + 4;
				;	} else {
				;		rdb = 8;
				;		cy1 = cy2 = (_en_y + 4) >> 4;
				;		rda = ((cy1 + 1) << 4) - 4;
				;	}
				bit	7, h
				jr	nz, em_fa3
				ld	a, 12
				ld	(_rdb), a
				ld	a, (__en_y)
				ld	b, 11
				call	em_sh4
				ld	(_cy1), a
				ld	(_cy2), a
				dec	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				add	a, 4
				jr	em_fa4
			.em_fa3
				ld	a, 8
				ld	(_rdb), a
				ld	a, (__en_y)
				ld	b, 4
				call	em_sh4
				ld	(_cy1), a
				ld	(_cy2), a
				inc	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				sub	4
			.em_fa4
				ld	(_rda), a

				;	cm_two_points ();
				;	if ((at1 & rdb) || (at2 & rdb)) {
				;		_enf_vy = -_enf_vy;
				;		_en_y = rda;
				;		_enf_y = rda << FIXBITS;
				;	}
				; }
				call	_cm_two_points
				ld	a, (_at1)
				ld	b, a
				ld	a, (_at2)
				or	b
				ld	b, a
				ld	a, (_rdb)
				and	b
				jr	z, em_fa_tile
				ld	hl, (__enf_vy)
				call	em_neg_hl
				ld	(__enf_vy), hl
				ld	a, (_rda)
				ld	(__en_y), a
				call	em_a_shl6
				ld	(__enf_y), hl

			.em_fa_tile
			IF EM_FANTY_KILLED_BY_TILE
					; cx1 = (_en_x + 8) >> 4;
					; cy1 = (_en_y + 8) >> 4;
					; cm_two_points ();
					; if (at1 & 1) {
					;	en_cttouched [gpit] = 8;
					;	enems_kill ();
					; }
					ld	a, (__en_x)
					ld	b, 8
					call	em_sh4
					ld	(_cx1), a
					ld	a, (__en_y)
					ld	b, 8
					call	em_sh4
					ld	(_cy1), a
					call	_cm_two_points
					ld	a, (_at1)
					and	1
					jr	z, em_fa5
					ld	hl, _en_cttouched
					call	em_idx
					ld	(hl), 8
					call	_enems_kill
				.em_fa5
			ENDIF

				; en_fr = (_en_x >> 3) & 1;
				ld	a, (__en_x)
				rrca
				rrca
				rrca
				and	1
				ld	(_en_fr), a

				; rda = (prx < _en_x); enems_facing ();
				;	(enems_facing: _en_facing = rda << 2;)
				ld	a, (__en_x)
				ld	b, a
				ld	a, (_prx)
				cp	b
				ld	a, 0
				rla
				ld	(_rda), a
				add	a, a
				add	a, a
				ld	(__en_facing), a

				; en_spr = _en_s + en_fr + _en_facing;
				ld	b, a
				ld	a, (_en_fr)
				add	a, b
				ld	b, a
				ld	a, (__en_s)
				add	a, b
				ld	(_en_spr), a
				jp	em_switched

				; HL = v (_enf_vx or _enf_vy), carry = (p < _enf_p). Returns HL = new v:
				;   carry:    v -= FANTY_A; if (v < -FANTY_MAXV) v = -FANTY_MAXV;
				;   no carry: v += FANTY_A; if (v > FANTY_MAXV) v = FANTY_MAXV;
			.em_fanty_v
				jr	nc, em_fv1
				ld	de, -FANTY_A
				add	hl, de
				ld	de, -FANTY_MAXV
				call	em_lt16				; v < -MAXV ?
				ret	nc
				ex	de, hl
				ret
			.em_fv1
				ld	de, FANTY_A
				add	hl, de
				ex	de, hl
				ld	hl, FANTY_MAXV
				call	em_lt16				; MAXV < v ?
				ret	c				; HL = MAXV
				ex	de, hl
				ret

				; HL = p, DE = v, BC = max: HL = p + v, then 0 if < 0, max if > max
			.em_fanty_pos
				add	hl, de
				bit	7, h
				jr	z, em_fp1
				ld	hl, 0
				ret
			.em_fp1
				ld	d, b
				ld	e, c
				ex	de, hl				; HL = max, DE = p
				call	em_lt16				; max < p ?
				ret	c				; HL = max
				ex	de, hl
				ret

				; HL = -HL
			.em_neg_hl
				xor	a
				sub	l
				ld	l, a
				sbc	a, a
				sub	h
				ld	h, a
				ret

				; A = HL >> 6 (HL >= 0, low byte)
			.em_hl_shr6
				ld	a, l
				rlca
				rlca
				and	3
				ld	l, a
				ld	a, h
				add	a, a
				add	a, a
				or	l
				ret

				; HL = A << 6
			.em_a_shl6
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ret
		ENDIF

		IF EM_PURSUERS
				; ----------------------------------------------------------------------------
				; enem_pursuers.h - Pursuing enemies (type 7)
				; ----------------------------------------------------------------------------
			.em_pursuer
				; switch (_en_state) {
				ld	a, (__en_state)
				or	a
				jr	z, em_p0
				dec	a
				jr	z, em_p1
				dec	a
				jp	z, em_p2
				jp	em_p_end

			.em_p0
				; case 0:
				;	IDLE
				;	if (_en_ct) {
				;		-- _en_ct; _en_y = 240;
				;	} else {
				ld	a, (__en_ct)
				or	a
				jr	z, em_p01
				dec	a
				ld	(__en_ct), a
				ld	a, 240
				ld	(__en_y), a
				jp	em_p_end
			.em_p01
				;		_en_state = 1;
				;		_en_x = _en_x1;
				;		_en_y = _en_y1;
				ld	a, 1
				ld	(__en_state), a
				ld	a, (__en_x1)
				ld	(__en_x), a
				ld	a, (__en_y1)
				ld	(__en_y), a

				;		en_rawv [gpit] = 1 << (rand8 () % 5);
				call	_rand8
				ld	a, l
			.em_p02
				cp	5
				jr	c, em_p03
				sub	5
				jr	em_p02
			.em_p03
				ld	b, a
				ld	a, 1
				inc	b
				jr	em_p05
			.em_p04
				add	a, a
			.em_p05
				djnz	em_p04

				;		if (en_rawv [gpit] > 4) en_rawv [gpit] = 1;
				cp	5
				jr	c, em_p06
				ld	a, 1
			.em_p06
				;		if (en_rawv [gpit] == 1) en_status [gpit] = 1; else en_rawv [gpit] >>= 1;
				cp	1
				jr	nz, em_p07
				ld	hl, _en_status
				call	em_idx
				ld	(hl), 1
				ld	a, 1
				jr	em_p08
			.em_p07
				srl	a
			.em_p08
				ld	c, a
				ld	hl, _en_rawv
				call	em_idx
				ld	(hl), c

				;		_en_ct = 50 + (rand8 () & 31);
				;	}
				;	break;
				call	_rand8
				ld	a, l
				and	31
				add	a, 50
				ld	(__en_ct), a
				jp	em_p_end

			.em_p1
				; case 1:
				;	Appearing
				;	en_spr = ENEMS_EXPLODING_CELL;
				;	if (_en_ct) -- _en_ct; else _en_state = 2;
				;	break;
				ld	a, ENEMS_EXPLODING_CELL
				ld	(_en_spr), a
				ld	a, (__en_ct)
				or	a
				jr	z, em_p11
				dec	a
				ld	(__en_ct), a
				jp	em_p_end
			.em_p11
				ld	a, 2
				ld	(__en_state), a
				jp	em_p_end

			.em_p2
				; case 2:
				;	Pursuing
				;	if (pflickering == 0 && pbouncing == 0 && (!en_status [gpit] || half_life)) {
				ld	a, (_pflickering)
				or	a
				jp	nz, em_p2_spr
				ld	a, (_pbouncing)
				or	a
				jp	nz, em_p2_spr
				ld	hl, _en_status
				call	em_idx
				ld	a, (hl)
				or	a
				jr	z, em_p21
				ld	a, (_half_life)
				or	a
				jp	z, em_p2_spr
			.em_p21
				ld	hl, _en_rawv
				call	em_idx
				ld	c, (hl)				; C = en_rawv [gpit]

				;		_en_mx = add_sign (((prx >> 2) << 2) - _en_x, en_rawv [gpit]);
				ld	a, (__en_x)
				ld	b, a
				ld	a, (_prx)
				and	0xfc
				call	em_add_sign
				ld	(__en_mx), a

				;		_en_my = add_sign (((pry >> 2) << 2) - _en_y, en_rawv [gpit]);
				ld	a, (__en_y)
				ld	b, a
				ld	a, (_pry)
				and	0xfc
				call	em_add_sign
				ld	(__en_my), a

				;		Vertical
				;		_en_y += _en_my;
				ld	b, a
				ld	a, (__en_y)
				add	a, b
				ld	(__en_y), a

				;		Collision detection
				;		if (_en_my) {
				ld	a, b
				or	a
				jr	z, em_p2_h

				;			cx1 = (_en_x + 4) >> 4;
				;			cx2 = (_en_x + 11) >> 4;
				ld	a, (__en_x)
				ld	b, 4
				call	em_sh4
				ld	(_cx1), a
				ld	a, (__en_x)
				ld	b, 11
				call	em_sh4
				ld	(_cx2), a

				;			if (_en_my < 0) {
				;				cy1 = cy2 = (_en_y + 8) >> 4;
				;				rda = ((cy1 + 1) << 4) - 8;
				;			} else {
				;				cy1 = cy2 = (_en_y + 15) >> 4;
				;				rda = (cy1 - 1) << 4;
				;			}
				ld	a, (__en_my)
				or	a
				jp	p, em_p22
				ld	a, (__en_y)
				ld	b, 8
				call	em_sh4
				ld	(_cy1), a
				ld	(_cy2), a
				inc	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				sub	8
				jr	em_p23
			.em_p22
				ld	a, (__en_y)
				ld	b, 15
				call	em_sh4
				ld	(_cy1), a
				ld	(_cy2), a
				dec	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
			.em_p23
				ld	(_rda), a

				;			cm_two_points ();
				;			if (at1 || at2) {
				;				_en_y = rda;
				;			}
				;		}
				call	_cm_two_points
				ld	a, (_at1)
				ld	b, a
				ld	a, (_at2)
				or	b
				jr	z, em_p2_h
				ld	a, (_rda)
				ld	(__en_y), a

			.em_p2_h
				;		Horizontal
				;		_en_x += _en_mx;
				ld	a, (__en_mx)
				ld	b, a
				ld	a, (__en_x)
				add	a, b
				ld	(__en_x), a

				;		Collision detection
				;		if (_en_mx) {
				ld	a, b
				or	a
				jr	z, em_p2_fire

				;			cy1 = (_en_y + 8) >> 4;
				;			cy2 = (_en_y + 15) >> 4;
				ld	a, (__en_y)
				ld	b, 8
				call	em_sh4
				ld	(_cy1), a
				ld	a, (__en_y)
				ld	b, 15
				call	em_sh4
				ld	(_cy2), a

				;			if (_en_mx < 0) {
				;				cx1 = cx2 = (_en_x + 4) >> 4;
				;				rda = ((cx1 + 1) << 4) - 4;
				;			} else {
				;				cx1 = cx2 = (_en_x + 11) >> 4;
				;				rda = ((cx1 - 1) << 4) + 4;
				;			}
				ld	a, (__en_mx)
				or	a
				jp	p, em_p24
				ld	a, (__en_x)
				ld	b, 4
				call	em_sh4
				ld	(_cx1), a
				ld	(_cx2), a
				inc	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				sub	4
				jr	em_p25
			.em_p24
				ld	a, (__en_x)
				ld	b, 11
				call	em_sh4
				ld	(_cx1), a
				ld	(_cx2), a
				dec	a
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				add	a, 4
			.em_p25
				ld	(_rda), a

				;			cm_two_points ();
				;			if (at1 || at2) {
				;				_en_x = rda;
				;			}
				;		}
				call	_cm_two_points
				ld	a, (_at1)
				ld	b, a
				ld	a, (_at2)
				or	b
				jr	z, em_p2_fire
				ld	a, (_rda)
				ld	(__en_x), a

			.em_p2_fire
			IF EM_PURSUERS_MAY_FIRE
					;		Shoot
					;		if (_en_x2) {
					;			if ((rand8 () & _en_y2) == 1) {
					;				rdx = _en_x + 4;
					;				rdy = _en_y + 4;
					;				enems_shoot_aimed ();	(scroller: also from the other room)
					;				cocos_shoot_aimed ();	(flick screen)
					;			}
					;		}
					ld	a, (__en_x2)
					or	a
					jr	z, em_p2_spr
					call	_rand8
					ld	a, (__en_y2)
					and	l
					cp	1
					jr	nz, em_p2_spr
					ld	a, (__en_x)
					add	a, 4
					ld	(_rdx), a
					ld	a, (__en_y)
					add	a, 4
					ld	(_rdy), a
				IF EM_SCROLL
						call	_enems_shoot_aimed
				ELSE
						call	_cocos_shoot_aimed
				ENDIF
			ENDIF
				;	}

			.em_p2_spr
				;	en_spr = ((TYPE_7_FIXED_SPRITE - 1) << 3) + en_fr;
				;	break;
				;	(Helmet: TYPE_7_FIXED_SPRITE is (_en_x2 ? 5 : 4))
				ld	a, (__en_x2)
				or	a
				ld	a, 24				; (4 - 1) << 3
				jr	z, em_p26
				ld	a, 32				; (5 - 1) << 3
			.em_p26
				ld	b, a
				ld	a, (_en_fr)
				add	a, b
				ld	(_en_spr), a

			.em_p_end
				; }
				; _en_facing = 0;
				xor	a
				ld	(__en_facing), a
				jp	em_switched

				; A = (prx or pry) & 0xfc, B = _en_x or _en_y, C = v:
				; A = add_sign (A - B, v) as a signed char: 0 if equal, -v if A < B, else v
			.em_add_sign
				sub	b
				ret	z
				ld	a, c
				ret	nc
				neg
				ret
		ENDIF

			; ----------------------------------------------------------------------------
			; Helpers
			; ----------------------------------------------------------------------------

			; HL = HL + gpit (HL = an array of EN_SLOTS bytes)
		.em_idx
			ld	a, (_gpit)
			add	a, l
			ld	l, a
			ret	nc
			inc	h
			ret

			; A = (A + B) >> 4, as the C int: a carry out of the add is bit 8
		.em_sh4
			add	a, b
			rra
			rrca
			rrca
			rrca
			and	0x1f
			ret

			; Signed HL < DE ? carry = yes. Keeps HL, DE.
		.em_lt16
			ld	a, h
			xor	d
			jp	p, em_lt1
			ld	a, h				; different signs: HL < DE if HL < 0
			rla
			ret
		.em_lt1
			push	hl
			or	a
			sbc	hl, de
			pop	hl
			ret

			; HL = &bx [bi] or &by [bi], A = _en_x or _en_y:
			; carry = (*HL + 3) in [A, A + 15], the ints of collide_in ().
		.em_in16
			ld	c, a
			ld	a, (hl)
			ld	l, a
			ld	h, 0
			inc	hl
			inc	hl
			inc	hl
			ld	b, 0
			or	a
			sbc	hl, bc
			ld	a, h
			or	a
			ret	nz				; < 0 or > 255: no (carry clear)
			ld	a, l
			cp	16
			ret

		IF EM_SCROLL
				; scroll_en_player_ctx ():
				;	if (en_far) { pry = sv_pry; py = sv_py; en_far = 0; }
				;	map_attr = p_attr;
			.em_player_ctx
				ld	a, (_en_far)
				or	a
				jr	z, em_pc1
				ld	a, (_sv_pry)
				ld	(_pry), a
				ld	hl, (_sv_py)
				ld	(_py), hl
				xor	a
				ld	(_en_far), a
			.em_pc1
				ld	hl, (_p_attr)
				ld	(_map_attr), hl
				ret
		ENDIF
	#endasm
}
