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
	!defined (ENEMS_MAY_DIE) || \
	defined (ENEMS_CAN_RESPAWN) || \
	defined (PLAYER_PUNCHES) || defined (PLAYER_KICKS) || \
	defined (ENABLE_SHOOTIES) || defined (ENABLE_PUNCHIES) || \
	defined (ENABLE_HOMING_FANTY) || \
	(defined (ENABLE_TIMED_FANTY) && !defined (FANTY_PRECALC)) || \
	defined (ENABLE_CHAC_CHAC) || \
	defined (BOIOIONG_AUTO_RESPAWN) || defined (SPR_STREAM_ENEMS) || \
	defined (PLAYER_SAFE_LANDING) || \
	(!defined (PLAYER_TOP_DOWN) && ( \
		!defined (PLAYER_HAS_JUMP) || defined (PLAYER_AUTO_JUMP) || \
		defined (PLAYER_STEPS_STRICT) || \
		defined (PLAYER_STEPS_MIN_KILLABLE))) || \
	(defined (PLAYER_STEPS_ON_ENEMS) && ENEMS_COLLISION_VSTRETCH_FG < 0) || \
	((defined (ENABLE_FANTY) || defined (ENABLE_TIMED_FANTY)) && (!defined (FANTY_COLLIDES) || !defined (FANTY_WITH_FACING))) \
	)
	#error "ENEMS_MOVE_ASM: this configuration uses enemy features the asm enems_move does not have yet. Remove ENEMS_MOVE_ASM from config.h (the C version is used), or extend engine/enems_move_asm.h."
#endif

// Configuration, for the IF ... ENDIF of the asm
#ifdef MAP_SCROLL
	#asm
			defc EM_SCROLL = 1
	#endasm
#else
	#asm
			defc EM_SCROLL = 0
	#endasm
#endif
#if defined (ENABLE_FANTY) || defined (ENABLE_TIMED_FANTY)
	#asm
			defc EM_FANTY = 1
	#endasm
#else
	#asm
			defc EM_FANTY = 0
	#endasm
#endif
#ifdef ENABLE_TIMED_FANTY
	#asm
			defc EM_TIMED_FANTY = 1
	#endasm
#else
	#asm
			defc EM_TIMED_FANTY = 0
	#endasm
#endif
#ifdef FANTY_FAST_ANIM
	#asm
			defc EM_FANTY_FAST_ANIM = 1
	#endasm
#else
	#asm
			defc EM_FANTY_FAST_ANIM = 0
	#endasm
#endif
#ifdef ENEMS_INVINCIBILITY
	#asm
			defc EM_INVINCIBILITY = 1
	#endasm
#else
	#asm
			defc EM_INVINCIBILITY = 0
	#endasm
#endif
#ifdef PLAYER_SPINS
	#asm
			defc EM_SPINS = 1
	#endasm
#else
	#asm
			defc EM_SPINS = 0
	#endasm
#endif
#ifdef ENABLE_SIMPLE_WARPERS
	#asm
			defc EM_WARPERS = 1
	#endasm
#else
	#asm
			defc EM_WARPERS = 0
	#endasm
#endif
#ifdef SIMPLE_WARPERS_FIRE_BUTTON
	#asm
			defc EM_WARPERS_FIRE = 1
	#endasm
#else
	#asm
			defc EM_WARPERS_FIRE = 0
	#endasm
#endif
#ifdef ENABLE_PEZONS
	#asm
			defc EM_PEZONS = 1
	#endasm
#else
	#asm
			defc EM_PEZONS = 0
	#endasm
#endif
#ifdef ENABLE_MONOCOCOS
	#asm
			defc EM_MONOCOCOS = 1
	#endasm
#else
	#asm
			defc EM_MONOCOCOS = 0
	#endasm
#endif
#ifdef MONOCOCO_TYPE_A
	#asm
			defc EM_MONOCOCO_A = 1
	#endasm
#else
	#asm
			defc EM_MONOCOCO_A = 0
	#endasm
#endif
#ifdef ENABLE_CATACROCKS
	#asm
			defc EM_CATACROCKS = 1
	#endasm
#else
	#asm
			defc EM_CATACROCKS = 0
	#endasm
#endif
#ifdef ENABLE_BOIOIONG
	#asm
			defc EM_BOIOIONG = 1
	#endasm
#else
	#asm
			defc EM_BOIOIONG = 0
	#endasm
#endif
#ifdef FANTY_COLLIDES
	#asm
			defc EM_FANTY_COLLIDES = 1
	#endasm
#else
	#asm
			defc EM_FANTY_COLLIDES = 0
	#endasm
#endif
#ifdef FANTY_PRECALC
	#asm
			defc EM_FANTY_PRECALC = 1
	#endasm
#else
	#asm
			defc EM_FANTY_PRECALC = 0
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

#if defined (PLAYER_TOP_DOWN)
	#asm
			defc EM_TOP_DOWN = 1
	#endasm
#else
	#asm
			defc EM_TOP_DOWN = 0
	#endasm
#endif
#if defined (WALLS_STOP_ENEMIES)
	#asm
			defc EM_WALLS = 1
	#endasm
#else
	#asm
			defc EM_WALLS = 0
	#endasm
#endif
#if defined (ENABLE_RESONATORS)
	#asm
			defc EM_RESONATORS = 1
	#endasm
#else
	#asm
			defc EM_RESONATORS = 0
	#endasm
#endif
#if !defined (PLAYER_TOP_DOWN) && defined (PLAYER_STEPS_ON_ENEMS)
	#asm
			defc EM_STEPS = 1
	#endasm
#else
	#asm
			defc EM_STEPS = 0
	#endasm
#endif
#if defined (ENABLE_STEADY_SHOOTERS)
	#asm
			defc EM_STEADY = 1
	#endasm
#else
	#asm
			defc EM_STEADY = 0
	#endasm
#endif
#if defined (ENABLE_STEADY_SHOOTERS) && defined (STEADY_SHOOTERS_HARMLESS)
	#asm
			defc EM_STEADY_HARMLESS = 1
	#endasm
#else
	#asm
			defc EM_STEADY_HARMLESS = 0
	#endasm
#endif
#if defined (STEADY_SHOOTER_KILLABLE)
	#asm
			defc EM_STEADY_KILLABLE = 1
	#endasm
#else
	#asm
			defc EM_STEADY_KILLABLE = 0
	#endasm
#endif
#if defined (ENABLE_SAW)
	#asm
			defc EM_SAW = 1
	#endasm
#else
	#asm
			defc EM_SAW = 0
	#endasm
#endif
#if defined (ENABLE_COMPILED_ENEMS)
	#asm
			defc EM_COMPILED = 1
	#endasm
#else
	#asm
			defc EM_COMPILED = 0
	#endasm
#endif

void enems_move (void) {
	#asm
		IF !EM_TOP_DOWN
				; pgotten = pgtmx = pgtmy = 0;
				xor	a
				ld	(_pgotten), a
				ld	h, a
				ld	l, a
				ld	(_pgtmx), hl
				ld	(_pgtmy), hl
		ENDIF

		IF EM_SCROLL
				; sxc_room = 0xfe;  (scroll_en_ctx: no room offsets yet this frame)
				ld	a, $fe
				ld	(_sxc_room), a
		ENDIF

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

				; if (rdb == 0xff) continue;
				inc	a
				jp	z, em_next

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

				; scroll_en_ctx (): its half of the window, its offsets (en_dx /
				; en_dy, scr_*, cs_d*), en_room, and the player as seen from
				; its room (en_far). C, enengine.h: both axes.
				call	_scroll_en_ctx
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
		IF EM_SCROLL
				; if (en_far == 1) pregotten = 0;  (the other room, out of reach)
				ld	a, (_en_far)
				dec	a
				jr	nz, em_b41
				ld	c, a
			.em_b41
		ENDIF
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

		IF EM_RESONATORS
				; if (res_on && _en_t != 4 && _en_t != 5 && _en_t != 8) {
				;	(4: not top-down only; 5: steady shooters only; 8: saws only)
				;	en_spr = en_spr_id [gpit];
				; } else {
				ld	a, (_res_on)
				or	a
				jr	z, em_rs1
				ld	a, (__en_t)
			IF !EM_TOP_DOWN
					cp	4
					jr	z, em_rs1
			ENDIF
			IF EM_STEADY
					cp	5
					jr	z, em_rs1
			ENDIF
			IF EM_SAW
					cp	8
					jr	z, em_rs1
			ENDIF
				ld	hl, _en_spr_id
				call	em_idx
				ld	a, (hl)
				ld	(_en_spr), a
				jp	em_stored
			.em_rs1
		ENDIF

			; switch (_en_t & 63) {
			;	case 1: case 2: case 3: case 4: enem_linear.h
			;	case 5: enem_steady_shooter.h
			;	case 6: enem_fanty.h (enem_timed_fanty.h)
			;	case 7: enem_pursuers.h
			;	case 8: enem_saw.h
			;	case 9: enem_pezon.h
			;	case 11: enem_monococo.h
			;	case 12: enem_catacrock.h
			;	case 13: enem_boioiong.h
			;	case 20: enem_compiled.h
			;	case 0x3f: simple warpers
			; }
			ld	a, (__en_t)
			and	63
			jr	z, em_switched
			cp	5
			jp	c, em_linear
		IF EM_STEADY
				jp	z, em_steady
		ENDIF
		IF EM_FANTY
				cp	6
				jp	z, em_fanty
		ENDIF
		IF EM_PURSUERS
				cp	7
				jp	z, em_pursuer
		ENDIF
		IF EM_SAW
				cp	8
				jp	z, em_saw
		ENDIF
		IF EM_COMPILED
				cp	20
				jp	z, em_compiled
		ENDIF
		IF EM_PEZONS
				cp	9
				jp	z, em_pezon
		ENDIF
		IF EM_MONOCOCOS
				cp	11
				jp	z, em_monococo
		ENDIF
		IF EM_CATACROCKS
				cp	12
				jp	z, em_catacrock
		ENDIF
		IF EM_BOIOIONG
				cp	13
				jp	z, em_boioiong
		ENDIF
		IF EM_WARPERS
				;	case 0x3f: en_spr = SIMPLE_WARPERS_BASE_SPRID; break;
				cp	0x3f
				jr	nz, em_switched
				ld	a, SIMPLE_WARPERS_BASE_SPRID
				ld	(_en_spr), a
		ENDIF

		.em_switched
			; Store corrent sprite frame as calculated
			; en_spr_id [gpit] = en_spr;
			ld	hl, _en_spr_id
			call	em_idx
			ld	a, (_en_spr)
			ld	(hl), a
			; }

		.em_stored

			; If player is dead no interaction is possible
			; if (!pkill) {
			ld	a, (_pkill)
			or	a
			jp	nz, em_bullets

		IF EM_WARPERS
				; Warp player?
				; if (_en_t == 0xff) {
				;	if (collide () && (pad_this_frame & PAD_B)) {	(PAD_B: SIMPLE_WARPERS_FIRE_BUTTON)
				;		(enems_warp (): n_pant, player position, player_stop, b_button = 0)
				;		break;
				;	}
				;	goto skipdo;
				; }
				ld	a, (__en_t)
				inc	a
				jr	nz, em_wp_no
				call	_collide
				ld	a, l
				or	a
				jp	z, em_render
			IF EM_WARPERS_FIRE
					ld	a, (_pad_this_frame)
					and	PAD_B
					jp	z, em_render
			ENDIF
				call	_enems_warp
				jp	em_done
			.em_wp_no
		ENDIF

		IF !EM_TOP_DOWN
				; Moving platforms
				; if (_en_t == 4 && pregotten && !pgotten && !pj) {
				ld	a, (__en_t)
				cp	4
				jp	nz, em_pl_end
				ld	a, (_pregotten)
				or	a
				jp	z, em_pl_end
				ld	a, (_pgotten)
				or	a
				jp	nz, em_pl_end
				ld	a, (_pj)
				or	a
				jp	nz, em_pl_end

				;	Horizontal moving platforms
				;	if (_en_mx) {
				;		if (pry + 16 >= _en_y && pry + 12 <= _en_y) {
				;			pgotten = 1;
				;			pgtmx = _en_mx << (6 - en_status [gpit]);
				;			py = (_en_y - 16) << 6; pry = py >> 6;
				;		}
				;	}
				ld	a, (__en_mx)
				or	a
				jr	z, em_pl_v
				ld	b, 16
				call	em_pl_ge			; pry + 16 >= _en_y ?
				jr	nc, em_pl_v
				call	em_pl_le12			; pry + 12 <= _en_y ?
				jr	nc, em_pl_v
				ld	a, (__en_mx)
				call	em_pl_vel
				ld	(_pgtmx), hl
				call	em_pl_snap

			.em_pl_v
				;	Vertical moving platforms
				;	if (
				;		(_en_my < 0 && pry + 17 >= _en_y && pry + 12 <= _en_y) ||
				;		(_en_my > 0 && pry + 16 + _en_my >= _en_y && pry + 12 <= _en_y)
				;	) {
				;		pgotten = 1;
				;		pgtmy = _en_my << (6 - en_status [gpit]);
				;		py = (_en_y - 16) << 6; pry = py >> 6;
				;		pvy = 0;
				;	}
				; }
				ld	a, (__en_my)
				or	a
				jr	z, em_pl_end
				jp	p, em_pl_v1
				ld	b, 17
				jr	em_pl_v2
			.em_pl_v1
				add	a, 16
				ld	b, a				; 16 + _en_my (positive, fits)
			.em_pl_v2
				call	em_pl_ge
				jr	nc, em_pl_end
				call	em_pl_le12
				jr	nc, em_pl_end
				ld	a, (__en_my)
				call	em_pl_vel
				ld	(_pgtmy), hl
				call	em_pl_snap
				ld	hl, 0
				ld	(_pvy), hl
			.em_pl_end

			IF EM_SPINS
					; if (pgotten) pspin = 0;
					ld	a, (_pgotten)
					or	a
					jr	z, em_spin1
					xor	a
					ld	(_pspin), a
				.em_spin1
			ENDIF
		ENDIF

		IF EM_INVINCIBILITY
				; Invincible
				; if (en_invincible [gpit]) {
				;	-- en_invincible [gpit];
				;	if (half_life) en_spr = 0xff;
				; }
				ld	hl, _en_invincible
				call	em_idx
				ld	a, (hl)
				or	a
				jr	z, em_inv1
				dec	(hl)
				ld	a, (_half_life)
				or	a
				jr	z, em_inv1
				ld	a, 0xff
				ld	(_en_spr), a
			.em_inv1
		ENDIF

			; Is enemy collidable? If not, exit
			; if (en_is_alive == 0 || en_cttouched [gpit] || _en_t == 4 (not top-down) ||
			;	(_en_t == 7 && _en_state != 2) || (_en_t == 8 && _en_state != 2)) goto skipdo;
			ld	a, (_en_is_alive)
			or	a
			jp	z, em_render
			ld	hl, _en_cttouched
			call	em_idx
			ld	a, (hl)
			or	a
			jp	nz, em_render
		IF !EM_TOP_DOWN
				ld	a, (__en_t)
				cp	4
				jp	z, em_render
		ENDIF
		IF EM_PURSUERS
				ld	a, (__en_t)
				cp	7
				jr	nz, em_k1
				ld	a, (__en_state)
				cp	2
				jp	nz, em_render
			.em_k1
		ENDIF
		IF EM_SAW
				ld	a, (__en_t)
				cp	8
				jr	nz, em_k1s
				ld	a, (__en_state)
				cp	2
				jp	nz, em_render
			.em_k1s
		ENDIF
		IF EM_PEZONS
				; || (_en_t == 9 && _en_state == 0)
				ld	a, (__en_t)
				cp	9
				jr	nz, em_k1p
				ld	a, (__en_state)
				or	a
				jp	z, em_render
			.em_k1p
		ENDIF
		IF EM_MONOCOCOS
				; || (_en_t == 11 && _en_state != 2)
				;	(only while out: the NES engine tested _en_mx by mistake)
				ld	a, (__en_t)
				cp	11
				jr	nz, em_k1m
				ld	a, (__en_state)
				cp	2
				jp	nz, em_render
			.em_k1m
		ENDIF
		IF EM_CATACROCKS
				; || (_en_t == 12 && _en_state != 1)
				ld	a, (__en_t)
				cp	12
				jr	nz, em_k1c
				ld	a, (__en_state)
				dec	a
				jp	nz, em_render
			.em_k1c
		ENDIF
		IF EM_BOIOIONG
				; || (_en_t == 13 && _en_ct == 0)
				ld	a, (__en_t)
				cp	13
				jr	nz, em_k1b
				ld	a, (__en_ct)
				or	a
				jp	z, em_render
			.em_k1b
		ENDIF

		IF EM_STEPS
				; Step over enemy?
				; if (
				;	pregotten && pry < _en_y &&
				;	pry + 15 + ENEMS_COLLISION_VSTRETCH_FG >= _en_y &&
				;	pgotten == 0 && ppossee == 0
				;	&& pvy > 0 (resonators)
				;	&& _en_t != 5 (unless STEADY_SHOOTER_KILLABLE) && _en_t != 8 (saws)
				; ) {
				ld	a, (_pregotten)
				or	a
				jp	z, em_st_no
				ld	a, (__en_y)
				ld	b, a
				ld	a, (_pry)
				cp	b
				jp	nc, em_st_no			; pry >= _en_y
				ld	b, 15 + ENEMS_COLLISION_VSTRETCH_FG
				call	em_pl_ge
				jp	nc, em_st_no
				ld	a, (_pgotten)
				or	a
				jp	nz, em_st_no
				ld	a, (_ppossee)
				or	a
				jp	nz, em_st_no
			IF EM_RESONATORS
					ld	hl, (_pvy)		; pvy > 0
					bit	7, h
					jp	nz, em_st_no
					ld	a, h
					or	l
					jp	z, em_st_no
			ENDIF
			IF !EM_STEADY_KILLABLE
					ld	a, (__en_t)
					cp	5
					jp	z, em_st_no
			ENDIF
			IF EM_SAW
					ld	a, (__en_t)
					cp	8
					jp	z, em_st_no
			ENDIF
			IF EM_INVINCIBILITY
					;	&& en_invincible [gpit] == 0
					ld	hl, _en_invincible
					call	em_idx
					ld	a, (hl)
					or	a
					jp	nz, em_st_no
			ENDIF

				;	if (res_on || res_disable) (resonators)
				;	enems_hit ();
			IF EM_RESONATORS
					ld	a, (_res_on)
					ld	b, a
					ld	a, (_res_disable)
					or	b
					jr	z, em_st1
			ENDIF
				call	_enems_hit
			.em_st1

				;	if (pad0 & PAD_A) {
				;		jump_start ();
				;	} else {
				;		pvy = -PLAYER_VY_JUMP_INITIAL << 1;
				;	}
				ld	a, (_pad0)
				and	PAD_A
				jr	z, em_st2
				call	_jump_start
				jr	em_st3
			.em_st2
				ld	hl, -PLAYER_VY_JUMP_INITIAL * 2
				ld	(_pvy), hl
			.em_st3

				;	sfx_play (SFX_STEPON, 1);
				ld	hl, SFX_STEPON
				push	hl
				ld	hl, 1
				push	hl
				call	_sfx_play

				;	if (pry > _en_y - ENEMS_UPPER_COLLISION_BOUND) {
				;		pry = _en_y - ENEMS_UPPER_COLLISION_BOUND; py = pry << FIXBITS;
				;	}
				;	(ints: _en_y - BOUND can be negative, then pry is always above)
				ld	a, (__en_y)
				sub	ENEMS_UPPER_COLLISION_BOUND
				jr	c, em_st4			; negative: pry > it
				ld	b, a
				ld	a, (_pry)
				cp	b
				jr	z, em_st5
				jr	c, em_st5
			.em_st4
				ld	a, (__en_y)
				sub	ENEMS_UPPER_COLLISION_BOUND
				ld	(_pry), a
				ld	l, a
				ld	h, 0
				ld	b, FIXBITS
			.em_st6
				add	hl, hl
				djnz	em_st6
				ld	(_py), hl
			.em_st5

				;	touched = 1;
				; } else
				ld	a, 1
				ld	(_touched), a
				jp	em_k2
			.em_st_no
		ENDIF

			; Collide with player
			; if (_en_t != 5 (harmless steady shooters) && touched == 0 && en_far != 1 && collide ()) {
			;	enems_player_collision ();
			; }
		IF EM_STEADY_HARMLESS
				ld	a, (__en_t)
				cp	5
				jr	z, em_k2
		ENDIF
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
			; if (touched || _en_t == 5 (unless STEADY_SHOOTER_KILLABLE) || _en_t == 8 (saws)) goto skipdo;
			ld	a, (_touched)
			or	a
			jp	nz, em_render
		IF !EM_STEADY_KILLABLE
				ld	a, (__en_t)
				cp	5
				jp	z, em_render
		ENDIF
		IF EM_SAW
				ld	a, (__en_t)
				cp	8
				jp	z, em_render
		ENDIF
		IF EM_INVINCIBILITY
				; || en_invincible [gpit]
				ld	hl, _en_invincible
				call	em_idx
				ld	a, (hl)
				or	a
				jp	nz, em_render
		ENDIF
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
			.em_done
				; scroll_en_player_ctx ();
				; scr_dx = pdx; scr_dy = pdy; cs_dx = cs_dy = 0;
				call	em_player_ctx
				ld	hl, (_pdx)
				ld	(_scr_dx), hl
				ld	hl, (_pdy)
				ld	(_scr_dy), hl
				ld	hl, 0
				ld	(_cs_dx), hl
				ld	(_cs_dy), hl
				ret
		ELSE
				jp	em_slot
			.em_done
				ret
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
		IF !EM_WALLS
				; Vertical
				; _en_y += _en_my;
				ld	a, (__en_my)
				ld	b, a
				ld	a, (__en_y)
				add	a, b
				ld	(__en_y), a

				; Change direction ?
				; if (_en_x == _en_x1 || _en_x == _en_x2) _en_mx = -_en_mx;
				ld	a, (__en_x)
				ld	hl, __en_x1
				cp	(hl)
				jr	z, em_ln1
				ld	hl, __en_x2
				cp	(hl)
				jr	nz, em_ln2
			.em_ln1
				ld	a, (__en_mx)
				neg
				ld	(__en_mx), a
			.em_ln2
				; if (_en_y == _en_y1 || _en_y == _en_y2) _en_my = -_en_my;
				ld	a, (__en_y)
				ld	hl, __en_y1
				cp	(hl)
				jr	z, em_ln3
				ld	hl, __en_y2
				cp	(hl)
				jr	nz, em_l_face
			.em_ln3
				ld	a, (__en_my)
				neg
				ld	(__en_my), a
		ELSE
				; WALLS_STOP_ENEMIES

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
		ENDIF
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
			IF EM_FANTY_PRECALC
					; ----------------------------------------------------------------------------
					; enem_fanty_precalc.h - Fanties (type 6), 8-bit: speeds in 1/64 px per
					; frame in _en_mx / _en_my, sub-pixel rests (0..63) in _en_x2 / _en_y2.
					; ----------------------------------------------------------------------------
				.em_fanty
				IF EM_TIMED_FANTY
						; Timed fanties wait: if (_en_ct) -- _en_ct; else { (the motion) }
						ld	a, (__en_ct)
						or	a
						jr	z, em_ft_go
						dec	a
						ld	(__en_ct), a
						jp	em_fanty_spr
					.em_ft_go
				ENDIF
					; Modify v
					; if (prx < _en_x || (prx == _en_x && ((unsigned char) px & 63) < _en_x2)) {
					;	_en_mx -= FANTY_A; if (_en_mx < -FANTY_MAXV) _en_mx = -FANTY_MAXV;
					; } else {
					;	_en_mx += FANTY_A; if (_en_mx > FANTY_MAXV) _en_mx = FANTY_MAXV;
					; }
					ld	a, (__en_x)
					ld	b, a
					ld	a, (__en_x2)
					ld	c, a
					ld	a, (_px)
					ld	e, a
					ld	a, (_prx)
					call	em_fp_cmp
					ld	a, (__en_mx)
					call	em_fp_v
					ld	(__en_mx), a

					; (the same with pry, py, _en_y, _en_y2, _en_my)
					ld	a, (__en_y)
					ld	b, a
					ld	a, (__en_y2)
					ld	c, a
					ld	a, (_py)
					ld	e, a
					ld	a, (_pry)
					call	em_fp_cmp
					ld	a, (__en_my)
					call	em_fp_v
					ld	(__en_my), a

					; rdc = 0;	Moved?
					xor	a
					ld	(_rdc), a

					; Horizontal: 0 .. 240
					; rds16 = _en_x2 + _en_mx; _en_x2 = rds16 & 63;
					; rds16 = _en_x + (rds16 >> 6);
					; if (rds16 < 0) { rds16 = 0; _en_x2 = 0; }
					; else if (rds16 >= 240) { if (rds16 > 240 || _en_x2) { rds16 = 240; _en_x2 = 0; } }
					; if (rds16 != _en_x) {
					;	_en_x = rds16; rdc = 1;
					ld	a, (__en_mx)
					ld	c, a
					ld	hl, __en_x2
					ld	de, __en_x
					ld	b, 240
					call	em_fp_move
					jp	z, em_fpr_v
					ld	a, 1
					ld	(_rdc), a

				IF EM_FANTY_COLLIDES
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

						;	if (_en_mx > 0) {
						;		cx1 = cx2 = (_en_x + 11) >> 4;
						;		rda = ((cx2 - 1) << 4) + 4;
						;	} else {
						;		cx1 = cx2 = (_en_x + 4) >> 4;
						;		rda = ((cx1 + 1) << 4) - 4;
						;	}
						;	(it moved, so _en_mx is not 0)
						ld	a, (__en_mx)
						bit	7, a
						jr	nz, em_fpr1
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
						jr	em_fpr2
					.em_fpr1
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
					.em_fpr2
						ld	(_rda), a

						;	cm_two_points ();
						;	if ((at1 & 8) || (at2 & 8)) {
						;		_en_mx = -_en_mx;
						;		_en_x = rda; _en_x2 = 0;
						;	}
						call	_cm_two_points
						ld	a, (_at1)
						ld	b, a
						ld	a, (_at2)
						or	b
						and	8
						jr	z, em_fpr_v
						ld	a, (__en_mx)
						neg
						ld	(__en_mx), a
						ld	a, (_rda)
						ld	(__en_x), a
						xor	a
						ld	(__en_x2), a
				ENDIF
					; }

				.em_fpr_v
					; Vertical: 0 .. 176 (as above, _en_y2, _en_my)
					ld	a, (__en_my)
					ld	c, a
					ld	hl, __en_y2
					ld	de, __en_y
					ld	b, 176
					call	em_fp_move
					jp	z, em_fpr_tile
					ld	a, 1
					ld	(_rdc), a

				IF EM_FANTY_COLLIDES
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

						;	if (_en_my > 0) {
						;		rdb = 12;
						;		cy1 = cy2 = (_en_y + 11) >> 4;
						;		rda = ((cy2 - 1) << 4) + 4;
						;	} else {
						;		rdb = 8;
						;		cy1 = cy2 = (_en_y + 4) >> 4;
						;		rda = ((cy1 + 1) << 4) - 4;
						;	}
						ld	a, (__en_my)
						bit	7, a
						jr	nz, em_fpr3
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
						jr	em_fpr4
					.em_fpr3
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
					.em_fpr4
						ld	(_rda), a

						;	cm_two_points ();
						;	if ((at1 & rdb) || (at2 & rdb)) {
						;		_en_my = -_en_my;
						;		_en_y = rda; _en_y2 = 0;
						;	}
						call	_cm_two_points
						ld	a, (_at1)
						ld	b, a
						ld	a, (_at2)
						or	b
						ld	b, a
						ld	a, (_rdb)
						and	b
						jr	z, em_fpr_tile
						ld	a, (__en_my)
						neg
						ld	(__en_my), a
						ld	a, (_rda)
						ld	(__en_y), a
						xor	a
						ld	(__en_y2), a
				ENDIF
					; }

				.em_fpr_tile
				IF EM_FANTY_KILLED_BY_TILE
						; Only when it moved
						; if (rdc) {
						;	cx1 = (_en_x + 8) >> 4;
						;	cy1 = (_en_y + 8) >> 4;
						;	cm_two_points ();
						;	if (at1 & 1) {
						;		en_cttouched [gpit] = 8;
						;		enems_kill ();
						;	}
						; }
						ld	a, (_rdc)
						or	a
						jr	z, em_fpr5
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
						jr	z, em_fpr5
						ld	hl, _en_cttouched
						call	em_idx
						ld	(hl), 8
						call	_enems_kill
					.em_fpr5
				ENDIF
					jp	em_fanty_spr

					; A = p, B = pos, E = the low byte of p in fixed point, C = rest:
					; carry = (p < pos || (p == pos && (E & 63) < rest))
				.em_fp_cmp
					cp	b
					ret	nz
					ld	a, e
					and	63
					cp	c
					ret

					; A = v, carry = (p < pos). Returns A = new v:
					;   carry:    v -= FANTY_A; if (v < -FANTY_MAXV) v = -FANTY_MAXV;
					;   no carry: v += FANTY_A; if (v > FANTY_MAXV) v = FANTY_MAXV;
					;   (signed chars; FANTY_MAXV + FANTY_A fits)
				.em_fp_v
					jr	nc, em_fpv1
					sub	FANTY_A
					ld	b, a
					xor	$80
					cp	((-FANTY_MAXV) & $ff) ^ $80
					ld	a, b
					ret	nc
					ld	a, -FANTY_MAXV
					ret
				.em_fpv1
					add	a, FANTY_A
					ld	b, a
					xor	$80
					cp	(FANTY_MAXV + 1) ^ $80
					ld	a, b
					ret	c
					ld	a, FANTY_MAXV
					ret

					; C = v, HL = &rest, DE = &pos, B = max:
					;   t = rest + v; rest = t & 63; pos += t >> 6, 0 .. max (at max
					;   with a rest: max, rest 0). Z if pos did not change.
				.em_fp_move
					ld	a, c
					or	a
					ld	a, (hl)
					jp	m, em_fpm_neg
					add	a, c				; t = 0 .. 190
					ld	c, a
					and	63
					ld	(hl), a
					ld	a, c
					rlca
					rlca
					and	3				; t >> 6: 0 .. 2
					jr	nz, em_fpm_mv
					ld	a, (de)				; no move: at max, no rest
					cp	b
					jr	nz, em_fpm_0
					ld	(hl), 0
					jr	em_fpm_0
				.em_fpm_mv
					push	hl
					ex	de, hl				; HL = &pos
					add	a, (hl)
					cp	b
					jr	c, em_fpm_set			; < max
					jr	nz, em_fpm_max			; > max
					ex	(sp), hl			; = max: max only with no rest
					ld	c, a
					ld	a, (hl)
					or	a
					ld	a, c
					ex	(sp), hl
					jr	z, em_fpm_set
				.em_fpm_max
					ex	(sp), hl
					ld	(hl), 0
					ex	(sp), hl
					ld	a, b
					jr	em_fpm_set
				.em_fpm_neg
					add	a, c				; t = -127 .. 62
					ld	c, a
					and	63
					ld	(hl), a
					ld	a, c
					or	a
					jp	p, em_fpm_0			; t >= 0: no move
					rlca
					rlca
					and	3
					or	$fc				; t >> 6: -1 or -2
					push	hl
					ex	de, hl
					add	a, (hl)
					jr	c, em_fpm_set			; still >= 0
					ex	(sp), hl
					ld	(hl), 0
					ex	(sp), hl
					xor	a
				.em_fpm_set
					pop	de
					cp	(hl)				; Z: the same as before
					ld	(hl), a
					ret
				.em_fpm_0
					xor	a
					ret
			ELSE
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
					jp	em_fanty_spr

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

			.em_fanty_spr
			IF EM_FANTY_FAST_ANIM
					; en_fr = half_life;
					ld	a, (_half_life)
			ELSE
					; en_fr = (_en_x >> 3) & 1;
					ld	a, (__en_x)
					rrca
					rrca
					rrca
					and	1
			ENDIF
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

		IF EM_STEADY
				; ----------------------------------------------------------------------------
				; enem_steady_shooter.h - Steady shooters (type 5)
				; ----------------------------------------------------------------------------
			.em_steady
				; if (ticker == 0) {
				;	if (_en_ct) -- _en_ct; else {
				;		_en_ct = _en_mx;	reset counter
				;		rda = _en_my; 		direction
				;		rdx = _en_x + 4;
				;		rdy = _en_y + 4;
				;		cocos_shoot_linear ();
				;	}
				; }
				ld	a, (_ticker)
				or	a
				jr	nz, em_ss2
				ld	a, (__en_ct)
				or	a
				jr	z, em_ss1
				dec	a
				ld	(__en_ct), a
				jr	em_ss2
			.em_ss1
				ld	a, (__en_mx)
				ld	(__en_ct), a
				ld	a, (__en_my)
				ld	(_rda), a
				ld	a, (__en_x)
				add	a, 4
				ld	(_rdx), a
				ld	a, (__en_y)
				add	a, 4
				ld	(_rdy), a
				call	_cocos_shoot_linear
			.em_ss2
				; en_spr = _en_s;
				ld	a, (__en_s)
				ld	(_en_spr), a
				jp	em_switched
		ENDIF

		IF EM_SAW
				; ----------------------------------------------------------------------------
				; enem_saw.h - Saws (type 8). mx: moving sense, my: emerging sense.
				; ----------------------------------------------------------------------------
			.em_saw
				; rda = (_en_x1 == _en_x2);
				ld	a, (__en_x2)
				ld	b, a
				ld	a, (__en_x1)
				cp	b
				ld	a, 0
				jr	nz, em_sw0
				inc	a
			.em_sw0
				ld	(_rda), a
				ld	c, a				; C = rda

				; switch (_en_state) {
				ld	a, (__en_state)
				or	a
				jr	z, em_sw_s0
				dec	a
				jr	z, em_sw_s1
				dec	a
				jr	z, em_sw_s2
				dec	a
				jr	z, em_sw_s3
				jp	em_sw_occ

			.em_sw_s0
				; case 0: Idling. Goes from 2->1 (backwards).
				;	if (rda) {
				;		_en_y -= _en_mx;
				;		if (_en_y == _en_y1) { _en_state = 1; _en_ct = SAW_EMERGING_STEPS; }
				;	} else {
				;		_en_x -= _en_mx;
				;		if (_en_x == _en_x1) { _en_state = 1; _en_ct = SAW_EMERGING_STEPS; }
				;	}
				ld	a, (__en_mx)
				neg
				ld	b, 1
				ld	hl, __en_y1
				ld	de, __en_x1
				jr	em_sw_move

			.em_sw_s2
				; case 2: Moving 1->2 (onwards)
				;	if (rda) {
				;		_en_y += _en_mx;
				;		if (_en_y == _en_y2) { _en_state = 3; _en_ct = SAW_EMERGING_STEPS; }
				;	} else {
				;		_en_x += _en_mx;
				;		if (_en_x == _en_x2) { _en_state = 3; _en_ct = SAW_EMERGING_STEPS; }
				;	}
				ld	a, (__en_mx)
				ld	b, 3
				ld	hl, __en_y2
				ld	de, __en_x2

				; A = step, B = next state, HL = the y end, DE = the x end
			.em_sw_move
				inc	c
				dec	c
				jr	nz, em_sw_m1
				ex	de, hl				; horizontal: the x end
				push	hl
				ld	hl, __en_x
				jr	em_sw_m2
			.em_sw_m1
				push	hl
				ld	hl, __en_y
			.em_sw_m2
				add	a, (hl)
				ld	(hl), a
				pop	hl
				cp	(hl)
				jr	nz, em_sw_occ
				ld	a, b
				ld	(__en_state), a
				ld	a, SAW_EMERGING_STEPS
				ld	(__en_ct), a
				jr	em_sw_occ

			.em_sw_s1
				; case 1: Emerging.
				;	if (half_life) {
				;		if (_en_ct --) {
				;			if (rda) _en_x += _en_my; else _en_y += _en_my;
				;		} else _en_state = 2;
				;	}
				ld	a, (__en_my)
				ld	b, 2
				jr	em_sw_em

			.em_sw_s3
				; case 3: Sinking
				;	if (half_life) {
				;		if (_en_ct --) {
				;			if (rda) _en_x -= _en_my; else _en_y -= _en_my;
				;		} else _en_state = 0;
				;	}
				ld	a, (__en_my)
				neg
				ld	b, 0

				; A = step, B = state when done
			.em_sw_em
				ld	e, a
				ld	a, (_half_life)
				or	a
				jr	z, em_sw_occ
				ld	hl, __en_ct
				ld	a, (hl)
				dec	(hl)				; post-decrement: always
				or	a
				jr	nz, em_sw_e1
				ld	a, b
				ld	(__en_state), a
				jr	em_sw_occ
			.em_sw_e1
				ld	hl, __en_x
				inc	c
				dec	c
				jr	nz, em_sw_e2
				ld	hl, __en_y
			.em_sw_e2
				ld	a, e
				add	a, (hl)
				ld	(hl), a

			.em_sw_occ
				; Occlusion
				; if (rda) { rdx = _en_x1; rdy = _en_y; } else { rdx = _en_x; rdy = _en_y1; }
				; oam_index = oam_meta_spr (rdx, scr_y (rdy), oam_index, spr_enems [ENEMS_OCCLUDING_CELL]);
				ld	a, (_rda)
				or	a
				jr	z, em_sw_o1
				ld	a, (__en_x1)
				ld	(_rdx), a
				ld	a, (__en_y)
				jr	em_sw_o2
			.em_sw_o1
				ld	a, (__en_x)
				ld	(_rdx), a
				ld	a, (__en_y1)
			.em_sw_o2
				ld	(_rdy), a
				ld	a, (_rdx)
				ld	l, a
				ld	h, 0
				push	hl				; x
				ld	a, (_rdy)
			IF EM_SCROLL
					ld	l, a
					call	_scr_y
			ELSE
					add	a, 0 + SPRITE_ADJUST
					ld	l, a
			ENDIF
				ld	h, 0
				push	hl				; y
				ld	a, (_oam_index)
				ld	l, a
				push	hl				; sprid
				ld	hl, (_spr_enems)
				ld	de, ENEMS_OCCLUDING_CELL * 2
				add	hl, de
				ld	e, (hl)
				inc	hl
				ld	d, (hl)
				push	de				; data
				call	_oam_meta_spr
				ld	a, l
				ld	(_oam_index), a

				; Frame selection
				; en_spr = SAW_BASE_SPRID + half_life;
				; _en_facing = 0;
				ld	a, (_half_life)
				add	a, SAW_BASE_SPRID
				ld	(_en_spr), a
				xor	a
				ld	(__en_facing), a
				jp	em_switched
		ENDIF

		IF EM_COMPILED
				; ----------------------------------------------------------------------------
				; enem_compiled.h - Compiled enemies (type 20). Choosing the next
				; command is C (enems_compiled_choose (), enem_compiled_choose.h).
				; ----------------------------------------------------------------------------
			.em_compiled
				; if (_en_ct) {
				;	switch (_en_state) {
				;		case 0: Idling
				;		case 1: Moving
				;			rdx = _en_x; _en_x += _en_mx;
				;			rdy = _en_y; _en_y += _en_my;
				;	}
				;	-- _en_ct;
				; } else {
				;	(choose)
				; }
				ld	a, (__en_ct)
				or	a
				jr	z, em_cp_choose
				dec	a
				ld	(__en_ct), a
				ld	a, (__en_state)
				dec	a
				jr	nz, em_cp_spr
				ld	a, (__en_x)
				ld	(_rdx), a
				ld	b, a
				ld	a, (__en_mx)
				add	a, b
				ld	(__en_x), a
				ld	a, (__en_y)
				ld	(_rdy), a
				ld	b, a
				ld	a, (__en_my)
				add	a, b
				ld	(__en_y), a
				jr	em_cp_spr
			.em_cp_choose
				call	_enems_compiled_choose
			.em_cp_spr
				; en_spr = en_rawv [gpit];
				; switch (_en_state) {
				;	case 0: en_spr += ((frame_counter >> 3) & 1); break;
				;	case 1: en_spr += en_fr; break;
				; }
				ld	hl, _en_rawv
				call	em_idx
				ld	b, (hl)
				ld	a, (__en_state)
				or	a
				jr	nz, em_cp1
				ld	a, (_frame_counter)
				rrca
				rrca
				rrca
				and	1
				jr	em_cp3
			.em_cp1
				dec	a
				ld	a, 0
				jr	nz, em_cp3
				ld	a, (_en_fr)
			.em_cp3
				add	a, b
				ld	(_en_spr), a
				jp	em_switched
		ENDIF

		IF EM_PEZONS
				; ----------------------------------------------------------------------------
				; enem_pezon.h - Jumpin pezons (type 9). _enf_y, _enf_vy: 10.6 ints.
				; ----------------------------------------------------------------------------
			.em_pezon
				; Set occluding sprite @ origin
				; oam_index = oam_meta_spr (_en_x1, scr_y (_en_y1), oam_index, spr_enems [ENEMS_OCCLUDING_CELL]);
				ld	a, (__en_x1)
				ld	l, a
				push	hl				; x
			IF EM_SCROLL
					ld	a, (__en_y1)
					ld	l, a
					call	_scr_y
			ELSE
					ld	a, (__en_y1)
					add	a, 0 + SPRITE_ADJUST
					ld	l, a
			ENDIF
				push	hl				; y
				ld	a, (_oam_index)
				ld	l, a
				push	hl				; sprid
				ld	hl, (_spr_enems)
				ld	de, ENEMS_OCCLUDING_CELL * 2
				add	hl, de
				ld	e, (hl)
				inc	hl
				ld	d, (hl)
				push	de				; data
				call	_oam_meta_spr
				ld	a, l
				ld	(_oam_index), a

				; switch (_en_state) {
				ld	a, (__en_state)
				or	a
				jr	z, em_pz0
				dec	a
				jr	z, em_pz1
				jp	em_pz_end

			.em_pz0
				;	case 0:	Idling
				;		if (_en_mx) {
				;			-- _en_mx;
				;		} else {
				;			_en_state = 1;
				;			_enf_y = _en_y1 << 6;
				;			_enf_vy = -PEZON_THRUST;
				;			sfx_play (SFX_FLOAT, 1);
				;		}
				;		break;
				ld	a, (__en_mx)
				or	a
				jr	z, em_pz01
				dec	a
				ld	(__en_mx), a
				jp	em_pz_end
			.em_pz01
				ld	a, 1
				ld	(__en_state), a
				ld	a, (__en_y1)
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	(__enf_y), hl
				ld	hl, -PEZON_THRUST
				ld	(__enf_vy), hl
				ld	hl, SFX_FLOAT
				push	hl
				ld	hl, 1
				push	hl
				call	_sfx_play
				jp	em_pz_end

			.em_pz1
				;	case 1: on air
				;		_enf_vy += PEZON_G;
				;		if (_enf_vy > PEZON_VY_FALLING_MAX) _enf_vy = PEZON_VY_FALLING_MAX;
				ld	hl, (__enf_vy)
				ld	de, PEZON_G
				add	hl, de
				ld	de, PEZON_VY_FALLING_MAX + 1
				call	em_lt16
				jr	c, em_pz11
				ld	hl, PEZON_VY_FALLING_MAX
			.em_pz11
				ld	(__enf_vy), hl
				;		_enf_y += _enf_vy;
				;		_en_y = _enf_y >> 6;
				ex	de, hl
				ld	hl, (__enf_y)
				add	hl, de
				ld	(__enf_y), hl
				call	em_asr6
				ld	a, l
				ld	(__en_y), a
				;		if (_en_y >= _en_y1) {
				;			_en_state = 0;
				;			_en_mx = _en_my;
				;		} else {
				;			en_spr = PEZONS_BASE_SPRID + (_enf_vy >= -64);
				;		}
				ld	b, a
				ld	a, (__en_y1)
				ld	c, a
				ld	a, b
				cp	c
				jr	c, em_pz12
				xor	a
				ld	(__en_state), a
				ld	a, (__en_my)
				ld	(__en_mx), a
				jr	em_pz_end
			.em_pz12
				ld	hl, (__enf_vy)
				ld	de, -64
				call	em_lt16				; carry: _enf_vy < -64
				ld	a, PEZONS_BASE_SPRID + 1
				sbc	a, 0
				ld	(_en_spr), a
				; }

			.em_pz_end
				; _en_facing = 0;
				xor	a
				ld	(__en_facing), a
				jp	em_switched
		ENDIF

		IF EM_MONOCOCOS
				; ----------------------------------------------------------------------------
				; enem_monococo.h - All hail the monococo! (type 11)
				; ----------------------------------------------------------------------------
			.em_monococo
				; Counter & state change
				; -- _en_ct; if (!_en_ct) {
				;	_en_state = (_en_state + 1) & 3;
				;	_en_ct = monococo_state_times [_en_state] - (rand8 () & 0x15);
				; }
				ld	hl, __en_ct
				dec	(hl)
				jr	nz, em_mc1
				ld	a, (__en_state)
				inc	a
				and	3
				ld	(__en_state), a
				call	_rand8
				ld	a, l
				and	0x15
				ld	b, a
				ld	a, (__en_state)
				ld	e, a
				ld	d, 0
				ld	hl, _monococo_state_times
				add	hl, de
				ld	a, (hl)
				sub	b
				ld	(__en_ct), a
			.em_mc1

				; Shoot
				; if (_en_state == 2 && _en_ct == MONOCOCO_FIRE_COCO_AT) {
				;	rdx = _en_x + 4; rdy = _en_y + 4;
				;	enems_shoot_aimed ();	(scroller: also from the other room)
				;	cocos_shoot_aimed ();	(flick screen)
				; }
				ld	a, (__en_state)
				cp	2
				jr	nz, em_mc2
				ld	a, (__en_ct)
				cp	MONOCOCO_FIRE_COCO_AT
				jr	nz, em_mc2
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
			.em_mc2

				; Sprite
				; rda = (prx < rdx); enems_facing ();
				;	(rdx: as the NES engine, set when it last shot)
				ld	a, (_rdx)
				ld	b, a
				ld	a, (_prx)
				cp	b
				ld	a, 0
				rla
				ld	(_rda), a
				add	a, a
				add	a, a
				ld	(__en_facing), a
				ld	c, a

				; frame_counter >> 5 & 1, for case 2
				ld	a, (_frame_counter)
				rlca
				rlca
				rlca
				and	1
				ld	b, a

			IF EM_MONOCOCO_A
					; if (((_en_state == 1 || _en_state == 3) && half_life) || _en_state == 2) {
					;	en_spr = MONOCOCO_BASE_SPRID + _en_facing + ((frame_counter >> 5) & 1);
					; }
					ld	a, (__en_state)
					cp	2
					jr	z, em_mc3
					and	1
					jp	z, em_switched
					ld	a, (_half_life)
					or	a
					jp	z, em_switched
				.em_mc3
					ld	a, MONOCOCO_BASE_SPRID
					add	a, c
					add	a, b
					ld	(_en_spr), a
			ELSE
					; en_spr = MONOCOCO_BASE_SPRID + _en_facing;
					; switch (_en_state) {
					;	case 0: en_spr += 9; break;
					;	case 1: case 3: en_spr += 8; break;
					;	case 2: en_spr += ((frame_counter >> 5) & 1); break;
					; }
					ld	a, (__en_state)
					or	a
					jr	nz, em_mc4
					ld	b, 9
					jr	em_mc5
				.em_mc4
					cp	2
					jr	z, em_mc5
					ld	b, 8
				.em_mc5
					ld	a, MONOCOCO_BASE_SPRID
					add	a, c
					add	a, b
					ld	(_en_spr), a
			ENDIF
				jp	em_switched
		ENDIF

		IF EM_CATACROCKS
				; ----------------------------------------------------------------------------
				; enem_catacrock.h - Appear, fall, and catacrock (type 12). _enf_y, _enf_vy.
				; ----------------------------------------------------------------------------
			.em_catacrock
				; switch (_en_state) {
				ld	a, (__en_state)
				or	a
				jr	z, em_cc0
				dec	a
				jr	z, em_cc1
				dec	a
				jr	z, em_cc2
				jp	em_cc_end

			.em_cc0
				;	case 0: Idling.
				;		if (_en_ct) _en_ct --; else {
				;			_en_state = 1;
				;			_enf_y = _en_y << FIXBITS; _enf_vy = 0;
				;		}
				;		break;
				ld	hl, __en_ct
				ld	a, (hl)
				or	a
				jr	z, em_cc01
				dec	(hl)
				jp	em_cc_end
			.em_cc01
				ld	a, 1
				ld	(__en_state), a
				ld	a, (__en_y)
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	(__enf_y), hl
				ld	hl, 0
				ld	(__enf_vy), hl
				jp	em_cc_end

			.em_cc1
				;	case 1: Falling
				;		_enf_vy += CATACROCK_G; if (_enf_vy > CATACROCK_MAX_V) _enf_vy = CATACROCK_MAX_V;
				;		_enf_y += _enf_vy; _en_y = _enf_y >> FIXBITS;
				ld	hl, (__enf_vy)
				ld	de, CATACROCK_G
				add	hl, de
				ld	de, CATACROCK_MAX_V + 1
				call	em_lt16
				jr	c, em_cc11
				ld	hl, CATACROCK_MAX_V
			.em_cc11
				ld	(__enf_vy), hl
				ex	de, hl
				ld	hl, (__enf_y)
				add	hl, de
				ld	(__enf_y), hl
				call	em_asr6
				ld	a, l
				ld	(__en_y), a
				;		if (_en_y > _en_y2) {
				;			_en_state = 2;
				;			_en_ct = CATACROCK_CROCK_FRAMES;
				;			_en_y = _en_y2;
				;		}
				;		break;
				ld	b, a
				ld	a, (__en_y2)
				cp	b
				jr	nc, em_cc_end			; _en_y2 >= _en_y
				ld	(__en_y), a
				ld	a, 2
				ld	(__en_state), a
				ld	a, CATACROCK_CROCK_FRAMES
				ld	(__en_ct), a
				jr	em_cc_end

			.em_cc2
				;	case 2: Catacrock
				;		if (_en_ct) _en_ct --; else {
				;			_en_state = 0;
				;			_en_ct = CATACROCK_WAIT;	(_en_mx)
				;			_en_y = _en_y1;
				;		}
				ld	hl, __en_ct
				ld	a, (hl)
				or	a
				jr	z, em_cc21
				dec	(hl)
				jr	em_cc_end
			.em_cc21
				ld	(__en_state), a
				ld	a, (__en_mx)
				ld	(hl), a
				ld	a, (__en_y1)
				ld	(__en_y), a
				; }

			.em_cc_end
				; en_spr = _en_state + CATACROCK_BASE_SPRID;
				ld	a, (__en_state)
				add	a, CATACROCK_BASE_SPRID
				ld	(_en_spr), a
				jp	em_switched
		ENDIF

		IF EM_BOIOIONG
				; ----------------------------------------------------------------------------
				; enem_boioiong.h - Boioiongs bounce around until a timer runs out (type
				; 13). _enf_x, _enf_y, _enf_vx, _enf_vy: 10.6 ints.
				; ----------------------------------------------------------------------------
			.em_boioiong
				; if (_en_ct) {
				;	_en_ct --;
				ld	hl, __en_ct
				ld	a, (hl)
				or	a
				jp	z, em_switched
				dec	(hl)

				; Vertical movement & collision
				; _enf_vy += BOIOIONG_G; if (_enf_vy > BOIOIONG_VY_MAX) _enf_vy = BOIOIONG_VY_MAX;
				ld	hl, (__enf_vy)
				ld	de, BOIOIONG_G
				add	hl, de
				ld	de, BOIOIONG_VY_MAX + 1
				call	em_lt16
				jr	c, em_bo1
				ld	hl, BOIOIONG_VY_MAX
			.em_bo1
				ld	(__enf_vy), hl
				; _enf_y += _enf_vy;
				; if (_enf_y < 0) _enf_y = 0;
				; if (_enf_y > (192 << FIXBITS)) _enf_y = (192 << FIXBITS);
				ex	de, hl
				ld	hl, (__enf_y)
				add	hl, de
				ld	de, 192 << FIXBITS
				call	em_clamp16
				ld	(__enf_y), hl

				; _en_y = _enf_y >> FIXBITS; _en_x = _enf_x >> FIXBITS;
				call	em_asr6
				ld	a, l
				ld	(__en_y), a
				ld	hl, (__enf_x)
				call	em_asr6
				ld	a, l
				ld	(__en_x), a

				; cx1 = _en_x >> 4; cx2 = (_en_x + 15) >> 4; rda = 0;
				ld	b, 0
				call	em_sh4
				ld	(_cx1), a
				ld	a, (__en_x)
				ld	b, 15
				call	em_sh4
				ld	(_cx2), a
				xor	a
				ld	(_rda), a

				; if (_enf_vy > 0) {
				;	cy1 = cy2 = (_en_y + 15) >> 4;
				;	rda = 13; rds = -16;
				; } else if (_enf_vy < 0) {
				;	cy1 = cy2 = _en_y >> 4;
				;	rda = 9; rds = 16;
				; }
				ld	hl, (__enf_vy)
				ld	a, h
				or	l
				jr	z, em_bo_h0
				bit	7, h
				jr	nz, em_bo2
				ld	a, (__en_y)
				ld	b, 15
				call	em_sh4
				ld	c, 13
				ld	b, -16
				jr	em_bo3
			.em_bo2
				ld	a, (__en_y)
				ld	b, 0
				call	em_sh4
				ld	c, 9
				ld	b, 16
			.em_bo3
				ld	(_cy1), a
				ld	(_cy2), a
				ld	a, c
				ld	(_rda), a
				ld	a, b
				ld	(_rds), a

				; if (rda) {
				;	cm_two_points ();
				;	if ((at1 & rda) || (at2 & rda)) {
				;		_en_y = rds + (cy1 << 4);
				;		_enf_vy = -_enf_vy;
				;	}
				; }
				call	_cm_two_points
				ld	a, (_at1)
				ld	b, a
				ld	a, (_at2)
				or	b
				ld	b, a
				ld	a, (_rda)
				and	b
				jr	z, em_bo_h0
				ld	a, (_cy1)
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				ld	b, a
				ld	a, (_rds)
				add	a, b
				ld	(__en_y), a
				ld	hl, (__enf_vy)
				call	em_neg16
				ld	(__enf_vy), hl
			.em_bo_h0

				; _enf_y = _en_y << FIXBITS;
				ld	a, (__en_y)
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	(__enf_y), hl

				; Horizontal movement & collision
				; _enf_x += _enf_vx;
				; _en_x = _enf_x >> FIXBITS;		(before the clamp, as the C)
				; if (_enf_x < 0) _enf_x = 0;
				; if (_enf_x > (240 << FIXBITS)) _enf_x = (240 << FIXBITS);
				ld	hl, (__enf_x)
				ld	de, (__enf_vx)
				add	hl, de
				push	hl
				call	em_asr6
				ld	a, l
				ld	(__en_x), a
				pop	hl
				ld	de, 240 << FIXBITS
				call	em_clamp16
				ld	(__enf_x), hl

				; cy1 = _en_y >> 4; cy2 = (_en_y + 15) >> 4; rda = 0;
				ld	a, (__en_y)
				ld	b, 0
				call	em_sh4
				ld	(_cy1), a
				ld	a, (__en_y)
				ld	b, 15
				call	em_sh4
				ld	(_cy2), a
				xor	a
				ld	(_rda), a

				; if (_enf_vx) {
				;	if (_enf_vx > 0) {
				;		cx1 = cx2 = (_en_x + 15) >> 4; rds = -16;
				;	} else {
				;		cx1 = cx2 = _en_x >> 4; rds = 16;
				;	}
				;	cm_two_points ();
				;	if ((at1 | at2) & 9) {
				;		_en_x = rds + (cx1 << 4);
				;		_enf_vx = -_enf_vx;
				;	}
				; }
				ld	hl, (__enf_vx)
				ld	a, h
				or	l
				jr	z, em_bo_spr0
				bit	7, h
				jr	nz, em_bo4
				ld	a, (__en_x)
				ld	b, 15
				call	em_sh4
				ld	b, -16
				jr	em_bo5
			.em_bo4
				ld	a, (__en_x)
				ld	b, 0
				call	em_sh4
				ld	b, 16
			.em_bo5
				ld	(_cx1), a
				ld	(_cx2), a
				ld	a, b
				ld	(_rds), a
				call	_cm_two_points
				ld	a, (_at1)
				ld	b, a
				ld	a, (_at2)
				or	b
				and	9
				jr	z, em_bo_spr0
				ld	a, (_cx1)
				add	a, a
				add	a, a
				add	a, a
				add	a, a
				ld	b, a
				ld	a, (_rds)
				add	a, b
				ld	(__en_x), a
				ld	hl, (__enf_vx)
				call	em_neg16
				ld	(__enf_vx), hl
			.em_bo_spr0

				; _enf_x = _en_x << FIXBITS;
				ld	a, (__en_x)
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	(__enf_x), hl

				; Sprite
				; if (_en_ct > 50 || half_life) {
				;	en_spr = _en_s + ((frame_counter >> 2) & 1);
				; }
				ld	a, (__en_ct)
				cp	51
				jr	nc, em_bo6
				ld	a, (_half_life)
				or	a
				jp	z, em_switched
			.em_bo6
				ld	a, (_frame_counter)
				rrca
				rrca
				and	1
				ld	b, a
				ld	a, (__en_s)
				add	a, b
				ld	(_en_spr), a
				; }
				jp	em_switched
		ENDIF

		IF EM_PEZONS | EM_CATACROCKS | EM_BOIOIONG
				; L = the low byte of HL >> 6 (a 10.6 int to pixels; H is not set):
				; bits 6..13 of HL are bits 8..15 of HL << 2
			.em_asr6
				add	hl, hl
				add	hl, hl
				ld	l, h
				ret
		ENDIF

		IF EM_BOIOIONG
				; HL = -HL
			.em_neg16
				xor	a
				sub	l
				ld	l, a
				sbc	a, a
				sub	h
				ld	h, a
				ret

				; HL = HL clamped to 0 .. DE (signed HL, DE > 0)
			.em_clamp16
				bit	7, h
				jr	z, em_cl1
				ld	hl, 0
				ret
			.em_cl1
				push	hl
				or	a
				sbc	hl, de
				pop	hl
				ret	c
				ret	z
				ex	de, hl
				ret
		ENDIF

		IF !EM_TOP_DOWN
				; Helpers for the platforms and stepping on enemies.
				; B = k: carry = (pry + k >= _en_y), ints
			.em_pl_ge
				ld	a, (_pry)
				add	a, b
				ret	c				; >= 256
				ld	b, a
				ld	a, (__en_y)
				cp	b				; carry: _en_y < pry + k
				ret	c
				scf
				ret	z				; equal
				ccf
				ret
				; carry = (pry + 12 <= _en_y), ints
			.em_pl_le12
				ld	a, (_pry)
				add	a, 12
				ccf
				ret	nc				; >= 256: no
				ld	b, a
				ld	a, (__en_y)
				cp	b				; carry if _en_y < pry + 12
				ccf
				ret
				; A = _en_mx or _en_my: HL = A << (6 - en_status [gpit]), int
			.em_pl_vel
				ld	l, a
				add	a, a
				sbc	a, a
				ld	h, a
				push	hl
				ld	hl, _en_status
				call	em_idx
				ld	a, 6
				sub	(hl)
				pop	hl
				ret	z
				ld	b, a
			.em_pl_vel1
				add	hl, hl
				djnz	em_pl_vel1
				ret
				; pgotten = 1; py = (_en_y - 16) << 6; pry = py >> 6;
			.em_pl_snap
				ld	a, 1
				ld	(_pgotten), a
				ld	a, (__en_y)
				sub	16
				ld	(_pry), a
				ld	l, a
				sbc	a, a				; borrow: negative
				ld	h, a
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	(_py), hl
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
				; scroll_en_player_ctx () (enengine.h)
			.em_player_ctx
				jp	_scroll_en_player_ctx
		ENDIF
	#endasm
}
