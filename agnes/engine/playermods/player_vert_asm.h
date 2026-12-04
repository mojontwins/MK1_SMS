// MK1_SMS - player_move (): gravity, vertical move and vertical collision in
// Z80. Included by engine/player.h when PLAYER_MOVE_ASM is defined
// (config.h), in place of the C it replaces, which stays in player.h as the
// reference (build without PLAYER_MOVE_ASM to go back to it). The C is also
// kept next to each piece of asm as a ";" comment.
//
// For side view games with the MK2 jump: the #error below lists what it does
// not do yet. The engine functions it calls (cm_two_points, breakable_break)
// are the same the C calls, on the same globals.
// Comments must not contain apostrophes or double quotes (the C preprocessor
// reads #asm blocks too).

#if defined (PLAYER_MOVE_ASM) && ( \
	defined (PLAYER_TOP_DOWN) || !defined (PLAYER_JUMP_TYPE_MK2) || \
	defined (ENABLE_LADDERS) || defined (PLAYER_CAN_FLOAT) || \
	defined (PLAYER_HAS_JETPAC) || defined (PLAYER_SWIMS) || \
	defined (ENABLE_QUICKSANDS) || defined (ENABLE_SLIPPERY) || \
	FIXBITS != 6 || PLAYER_COLLISION_VSTRETCH_BG > 0 \
	)
	#error "PLAYER_MOVE_ASM: this configuration uses player features the asm player_move does not have yet. Remove PLAYER_MOVE_ASM from config.h (the C version is used), or extend engine/playermods/player_*_asm.h."
#endif

#ifdef ENABLE_TRAMPOLINES
	#asm
			defc PM_TRAMPOLINES = 1
	#endasm
#else
	#asm
			defc PM_TRAMPOLINES = 0
	#endasm
#endif
#ifdef ENABLE_CONVEYORS
	#asm
			defc PM_CONVEYORS = 1
	#endasm
#else
	#asm
			defc PM_CONVEYORS = 0
	#endasm
#endif
#if defined (ENABLE_BREAKABLE) && defined (BREAKABLE_WALKABLE)
	#asm
			defc PM_BREAK_WALK = 1
	#endasm
#else
	#asm
			defc PM_BREAK_WALK = 0
	#endasm
#endif
#ifdef PLAYER_SPINS
	#asm
			defc PM_SPINS = 1
	#endasm
#else
	#asm
			defc PM_SPINS = 0
	#endasm
#endif
#ifdef MAP_SCROLL
	#asm
			defc PM_SCROLL = 1
	#endasm
#else
	#asm
			defc PM_SCROLL = 0
	#endasm
#endif

#asm
		; Gravity
		; if (vertical_engine_type != ENGINE_TYPE_SWIM) {
		;	if (!pgotten) {
		;		if (!pj) {
		;			pvy += PLAYER_G;
		;		} else pvy += PLAYER_G_MK2_JUMPING;
		;		if (pvy > PLAYER_VY_FALLING_MAX) pvy = PLAYER_VY_FALLING_MAX;
		;	}
		; }
		ld	a, (_vertical_engine_type)
		cp	ENGINE_TYPE_SWIM
		jr	z, pmv_g2
		ld	a, (_pgotten)
		or	a
		jr	nz, pmv_g2
		ld	hl, (_pvy)
		ld	de, PLAYER_G
		ld	a, (_pj)
		or	a
		jr	z, pmv_g1
		ld	de, PLAYER_G_MK2_JUMPING
	.pmv_g1
		add	hl, de
		ld	de, PLAYER_VY_FALLING_MAX + 1
		call	pm_lt16
		jr	c, pmv_g11
		ld	hl, PLAYER_VY_FALLING_MAX
	.pmv_g11
		ld	(_pvy), hl
	.pmv_g2

		; Moving platforms invalidate pvy
		; if (pgotten) pvy = 0;
		ld	a, (_pgotten)
		or	a
		jr	z, pmv_g3
		ld	hl, 0
		ld	(_pvy), hl
	.pmv_g3

		; Move
		; py += pvy;
		; if (py < 0) py = 0;
		; pry = py >> FIXBITS;
		; Collision
		; player_to_pixels ();	(prx = px >> FIXBITS; pry = py >> FIXBITS;)
		ld	hl, (_py)
		ld	de, (_pvy)
		add	hl, de
		bit	7, h
		jr	z, pmv_m1
		ld	hl, 0
	.pmv_m1
		ld	(_py), hl
		add	hl, hl
		add	hl, hl
		ld	a, h
		ld	(_pry), a
		ld	hl, (_px)
		add	hl, hl
		add	hl, hl
		ld	a, h
		ld	(_prx), a

		; cx1 = prx >> 4;
		; cx2 = (prx + 7) >> 4;
		ld	b, a
		rrca
		rrca
		rrca
		rrca
		and	$0f
		ld	(_cx1), a
		ld	a, b
		add	a, 7
		rra
		rrca
		rrca
		rrca
		and	$1f
		ld	(_cx2), a

		; rds16 = pvy + pgtmy;
		; if (rds16 < 0) {
		ld	hl, (_pvy)
		ld	de, (_pgtmy)
		add	hl, de
		ld	(_rds16), hl
		ld	a, h
		or	l
		jp	z, pmv_end
		bit	7, h
		jp	z, pmv_down

		;	cy1 = cy2 = (pry - PLAYER_COLLISION_VSTRETCH_BG) >> 4;
		;	cm_two_points ();
		;	(VSTRETCH_BG <= 0: pry - it is 0 .. 255 + 16)
		ld	a, (_pry)
		ld	l, a
		ld	h, 0
		ld	de, -(PLAYER_COLLISION_VSTRETCH_BG)
		add	hl, de
		ld	a, l
		srl	h
		rra
		srl	h
		rra
		srl	h
		rra
		srl	h
		rra
		ld	(_cy1), a
		ld	(_cy2), a
		call	_cm_two_points

		;	if ((at1 & 8) || (at2 & 8)) {
		;		pry = ((cy1 + 1) << 4) + PLAYER_COLLISION_VSTRETCH_BG;
		;		pvy = 0; py = pry << FIXBITS;
		;		pgotten = 0;
		;		pfiring = 1;
		;	} else if ((at1 & 1) || (at2 & 1)) {
		;		hitv = 1;
		;	}
		ld	a, (_at1)
		ld	b, a
		ld	a, (_at2)
		or	b
		ld	b, a
		and	8
		jr	z, pmv_u2
		ld	a, (_cy1)
		inc	a
		add	a, a
		add	a, a
		add	a, a
		add	a, a
		add	a, PLAYER_COLLISION_VSTRETCH_BG
		ld	(_pry), a
		call	pm_set_py
		ld	hl, 0
		ld	(_pvy), hl
		xor	a
		ld	(_pgotten), a
		inc	a
		ld	(_pfiring), a
		jp	pmv_end
	.pmv_u2
		ld	a, b
		and	1
		jp	z, pmv_end
		ld	(_hitv), a
		jp	pmv_end

	.pmv_down
		; } else if (rds16 > 0) {
		;	cy1 = cy2 = (pry + 16) >> 4;
		;	cm_two_points ();
		ld	a, (_pry)
		add	a, 16
		rra
		rrca
		rrca
		rrca
		and	$1f
		ld	(_cy1), a
		ld	(_cy2), a
		call	_cm_two_points

		;	if (
		;		pry <= ((cy1 - 1) << 4) + (pvy >> 6) &&
		;		((at1 & 12) || (at2 & 12))
		;	) {
		;	(ints: cy1 - 1 can be -1, pvy >> 6 is signed)
		ld	a, (_at1)
		ld	b, a
		ld	a, (_at2)
		or	b
		and	12
		jp	z, pmv_d9
		ld	a, (_cy1)
		ld	l, a
		ld	h, 0
		dec	hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		push	hl
		ld	hl, (_pvy)
		call	pm_asr6
		pop	de
		add	hl, de			; ((cy1 - 1) << 4) + (pvy >> 6)
		ex	de, hl
		ld	a, (_pry)
		ld	l, a
		ld	h, 0
		inc	de			; pry <= X  <=>  pry < X + 1
		call	pm_lt16
		jp	nc, pmv_d9

		;		pvy = 0; pry = ((cy1 - 1) << 4); py = pry << FIXBITS;
		;		pgotten = 0;
		;		pfiring = 1;
		;		ppossee = 1;
		ld	hl, 0
		ld	(_pvy), hl
		ld	a, (_cy1)
		dec	a
		add	a, a
		add	a, a
		add	a, a
		add	a, a
		ld	(_pry), a
		call	pm_set_py
		xor	a
		ld	(_pgotten), a
		inc	a
		ld	(_pfiring), a
		ld	(_ppossee), a

	IF PM_TRAMPOLINES
			;		if (at1 == 74 || at2 == 74) {
			;			a_button = 1; ptrampoline = 1;
			;			pspin = 0;	(PLAYER_SPINS)
			;		}
			ld	a, (_at1)
			cp	74
			jr	z, pmv_tr1
			ld	a, (_at2)
			cp	74
			jr	nz, pmv_tr2
		.pmv_tr1
			ld	a, 1
			ld	(_a_button), a
			ld	(_ptrampoline), a
		IF PM_SPINS
				xor	a
				ld	(_pspin), a
		ENDIF
		.pmv_tr2
	ENDIF

	IF PM_CONVEYORS
			;		cfx = 0;
			;		if ((at1 & 40) == 40) { if (at1 & 1) cfx = pgtmx = PLAYER_VX_CONVEYORS; else cfx = pgtmx = -PLAYER_VX_CONVEYORS; pgotten = 1; }
			;		if (cx1 != cx2) if ((at2 & 40) == 40) { (the same with at2) }
			xor	a
			ld	(_cfx), a
			ld	a, (_at1)
			call	pm_conveyor
			ld	a, (_cx1)
			ld	b, a
			ld	a, (_cx2)
			cp	b
			jr	z, pmv_cv1
			ld	a, (_at2)
			call	pm_conveyor
		.pmv_cv1
	ENDIF

	IF PM_BREAK_WALK
			;		if (at1 & 16) { _x = cx1; _y = cy1 - 1; breakable_break (); pnotsafe = 1; }
			;		if (cx1 != cx2 && (at2 & 16)) { _x = cx2; _y = cy1 - 1; breakable_break (); pnotsafe = 1; }
			ld	a, (_at1)
			and	16
			jr	z, pmv_bw1
			ld	a, (_cx1)
			call	pm_break
		.pmv_bw1
			ld	a, (_cx1)
			ld	b, a
			ld	a, (_cx2)
			cp	b
			jr	z, pmv_bw2
			ld	a, (_at2)
			and	16
			jr	z, pmv_bw2
			ld	a, (_cx2)
			call	pm_break
		.pmv_bw2
	ENDIF

		;		if ((at1 & 1) || (at2 & 1)) pnotsafe = 1;
		ld	a, (_at1)
		ld	b, a
		ld	a, (_at2)
		or	b
		and	1
		jp	z, pmv_end
		ld	(_pnotsafe), a
		jp	pmv_end

	.pmv_d9
		;	} else if ((at1 & 1) || (at2 & 1)) {
		;		if ((pry & 15) > 4) hitv = 1;
		;	}
		ld	a, (_at1)
		ld	b, a
		ld	a, (_at2)
		or	b
		and	1
		jp	z, pmv_end
		ld	a, (_pry)
		and	15
		cp	5
		jp	c, pmv_end
		ld	a, 1
		ld	(_hitv), a
		; }
		jp	pmv_end

		; ------------------------------------------------------------------------
		; Helpers (player_vert_asm.h and player_horz_asm.h)
		; ------------------------------------------------------------------------

		; Signed HL < DE ? carry = yes. Keeps HL, DE.
	.pm_lt16
		ld	a, h
		xor	d
		jp	p, pm_lt1
		ld	a, h			; different signs: HL < DE if HL < 0
		rla
		ret
	.pm_lt1
		push	hl
		or	a
		sbc	hl, de
		pop	hl
		ret

		; HL = HL >> 6, arithmetic (int)
	.pm_asr6
		ld	a, h
		add	hl, hl
		add	hl, hl
		ld	l, h			; bits 6..13
		rlca
		rlca
		and	3			; bits 14, 15
		bit	1, a
		jr	z, pm_asr1
		or	$fc
	.pm_asr1
		ld	h, a
		ret

		; py = pry << FIXBITS
	.pm_set_py
		ld	a, (_pry)
		ld	l, a
		ld	h, 0
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		ld	(_py), hl
		ret

	IF PM_CONVEYORS
			; A = at: if ((at & 40) == 40) { cfx = pgtmx = at & 1 ? V : -V; pgotten = 1; }
		.pm_conveyor
			ld	b, a
			and	40
			cp	40
			ret	nz
			ld	hl, PLAYER_VX_CONVEYORS
			bit	0, b
			jr	nz, pm_cv1
			ld	hl, -(PLAYER_VX_CONVEYORS)
		.pm_cv1
			ld	(_pgtmx), hl
			ld	a, l
			ld	(_cfx), a
			ld	a, 1
			ld	(_pgotten), a
			ret
	ENDIF

	IF PM_BREAK_WALK
			; A = x: _x = x; _y = cy1 - 1; breakable_break (); pnotsafe = 1;
		.pm_break
			ld	(__x), a
			ld	a, (_cy1)
			dec	a
			ld	(__y), a
			call	_breakable_break
			ld	a, 1
			ld	(_pnotsafe), a
			ret
	ENDIF

	.pmv_end
#endasm
