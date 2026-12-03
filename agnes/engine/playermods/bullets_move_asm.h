// MK1_SMS - bullets_move () in Z80.
// Included by engine/playermods/bullets.h when BULLETS_MOVE_ASM is defined
// (config.h). The C version stays in bullets.h as the reference; the C each
// piece replaces is next to it as a ";" comment. Rare paths stay in C and are
// called: bullets_destroy (), breakable_break (), scroll_room_ctx () and
// scroll_room_back (). Same globals as the C (bi, cx1, cy1, rdm, rdy...).
// Checked against the C with test/emu/ab_test.py.
//
// Comments must not contain apostrophes or double quotes (the C
// preprocessor reads #asm blocks too).

#if defined (BULLETS_MOVE_ASM) && (defined (PLAYER_BULLET_FLICKERS) || defined (PLAYER_BULLET_LIFE))
	#error "BULLETS_MOVE_ASM: PLAYER_BULLET_FLICKERS and PLAYER_BULLET_LIFE are not in the asm bullets_move yet. Remove BULLETS_MOVE_ASM (the C version is used) or extend engine/playermods/bullets_move_asm.h."
#endif

#ifdef MAP_SCROLL
	#asm
			defc BM_SCROLL = 1
	#endasm
#else
	#asm
			defc BM_SCROLL = 0
	#endasm
#endif
#ifdef ENABLE_BREAKABLE
	#asm
			defc BM_BREAKABLE = 1
	#endasm
#else
	#asm
			defc BM_BREAKABLE = 0
	#endasm
#endif

void bullets_move (void) {
	#asm
			; for (bi = 0; bi < MAX_BULLETS; ++ bi) {
			xor	a
			ld	(_bi), a
		.bm_loop
			; if (bst [bi]) {
			ld	hl, _bst
			call	bm_idx
			ld	a, (hl)
			or	a
			jp	z, bm_next

			; bx [bi] += bmx [bi];
			ld	hl, _bmx
			call	bm_idx
			ld	b, (hl)
			ld	hl, _bx
			call	bm_idx
			ld	a, (hl)
			add	a, b
			ld	(hl), a

			; by [bi] += bmy [bi];
			ld	hl, _bmy
			call	bm_idx
			ld	b, (hl)
			ld	hl, _by
			call	bm_idx
			ld	a, (hl)
			add	a, b
			ld	(hl), a

		IF BM_SCROLL
				; by is local to the bullet room, broom. At the top or bottom of the
				; room it goes on in the next one; out of the two rooms on screen it
				; is gone. Rooms other than the player room: scroll_room_ctx ().
				; (vertical sections)
				; if (by [bi] < 16) { broom [bi] -= sec_step; by [bi] += 192; }
				; else if (by [bi] >= 208) { broom [bi] += sec_step; by [bi] -= 192; }
				ex	de, hl				; DE = &by [bi]
				ld	hl, _broom
				call	bm_idx				; HL = &broom [bi]
				ld	a, (_sec_step)
				ld	c, a
				ld	a, (de)
				cp	16
				jr	nc, bm_s1
				add	a, 192
				ld	(de), a
				ld	a, (hl)
				sub	c
				ld	(hl), a
				jr	bm_s2
			.bm_s1
				cp	208
				jr	c, bm_s2
				sub	192
				ld	(de), a
				ld	a, (hl)
				add	a, c
				ld	(hl), a
			.bm_s2
				; if (!ROOM_IN_WINDOW (broom [bi])) {
				;	bst [bi] = 0; b_slots [b_slots_i] = bi; ++ b_slots_i; continue;
				; }
				;	(ROOM_IN_WINDOW (r): r == cam_room || (r == cam_room2 && r != 0xff))
				ld	a, (hl)
				ld	b, a
				ld	a, (_cam_room)
				cp	b
				jr	z, bm_inwin
				ld	a, (_cam_room2)
				cp	b
				jr	nz, bm_gone
				inc	a
				jr	nz, bm_inwin
			.bm_gone
				ld	hl, _bst
				call	bm_idx
				ld	(hl), 0
				ld	a, (_b_slots_i)
				ld	e, a
				ld	d, 0
				inc	a
				ld	(_b_slots_i), a
				ld	hl, _b_slots
				add	hl, de
				ld	a, (_bi)
				ld	(hl), a
				jp	bm_next
			.bm_inwin
				; if (broom [bi] != n_pant) { ctx_room = broom [bi]; scroll_room_ctx (); }
				; else { scr_dx = pdx; scr_dy = pdy; }
				ld	a, (_n_pant)
				ld	b, a
				ld	a, (hl)
				cp	b
				jr	z, bm_here
				ld	(_ctx_room), a
				call	_scroll_room_ctx
				jr	bm_draw
			.bm_here
				ld	hl, (_pdx)
				ld	(_scr_dx), hl
				ld	hl, (_pdy)
				ld	(_scr_dy), hl
		ENDIF

		.bm_draw
			; rdy = scr_y (by [bi]);
			; if (scr_vis) oam_index = oam_spr (
			;	bx [bi], rdy,
			;	BULLET_PATTERN, BULLET_PALETTE,
			;	oam_index
			; );
			ld	hl, _by
			call	bm_idx
			ld	a, (hl)
		IF BM_SCROLL
				ld	l, a
				call	_scr_y
				ld	a, l
				ld	(_rdy), a
				ld	a, (_scr_vis)
				or	a
				jr	z, bm_map
		ELSE
				add	a, 0 + SPRITE_ADJUST
				ld	(_rdy), a
		ENDIF
			ld	hl, _bx
			call	bm_idx
			ld	l, (hl)
			ld	h, 0
			push	hl				; x
			ld	a, (_rdy)
			ld	l, a
			push	hl				; y
			ld	hl, 0 + BULLET_PATTERN
			push	hl				; chrnum
			ld	hl, 0 + BULLET_PALETTE
			push	hl				; attr
			ld	a, (_oam_index)
			ld	l, a
			push	hl				; sprid
			call	_oam_spr
			ld	a, l
			ld	(_oam_index), a

		.bm_map
			; cx1 = ((bx [bi] + 4) >> 4);
			ld	hl, _bx
			call	bm_idx
			ld	a, (hl)
			add	a, 4
			rra					; the carry is bit 8 of the int
			rrca
			rrca
			rrca
			and	0x1f
			ld	(_cx1), a

			; cy1 = ((by [bi] + 4 - 16) >> 4);
			;	(an int: below 0 it is -1, so cy1 = 255)
			ld	hl, _by
			call	bm_idx
			ld	a, (hl)
			sub	12
			jr	nc, bm_m1
			ld	a, 255
			jr	bm_m2
		.bm_m1
			rrca
			rrca
			rrca
			rrca
			and	0x0f
		.bm_m2
			ld	(_cy1), a

			; rdm = map_attr [COORDS (cx1, cy1)];
			;	(COORDS (x, y) is (x | (y << 4)), an int)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			ld	a, (_cx1)
			or	l
			ld	l, a
		IF BM_SCROLL
				ld	de, (_map_attr)			; a pointer (the window)
		ELSE
				ld	de, _map_attr			; an array
		ENDIF
			add	hl, de
			ld	a, (hl)
			ld	(_rdm), a

		IF BM_BREAKABLE
				; if (rdm & 16) {
				;	_x = cx1; _y = cy1; breakable_break ();
				;	bullets_destroy ();
				; } else
				and	16
				jr	z, bm_bounds
				ld	a, (_cx1)
				ld	(__x), a
				ld	a, (_cy1)
				ld	(__y), a
				call	_breakable_break
				call	_bullets_destroy
				jr	bm_back
		ENDIF

		.bm_bounds
			; if (
			;	bx [bi] < PLAYER_BULLET_SPEED ||
			;	bx [bi] > 255 - PLAYER_BULLET_SPEED ||
			;	by [bi] < PLAYER_BULLET_SPEED ||		(flick screen only)
			;	by [bi] > 207 - PLAYER_BULLET_SPEED ||		(flick screen only)
			;	(rdm & 8)
			; ) bullets_destroy ();
			ld	hl, _bx
			call	bm_idx
			ld	a, (hl)
			cp	PLAYER_BULLET_SPEED
			jr	c, bm_destroy
			cp	255 - PLAYER_BULLET_SPEED + 1
			jr	nc, bm_destroy
		IF BM_SCROLL = 0
				ld	hl, _by
				call	bm_idx
				ld	a, (hl)
				cp	PLAYER_BULLET_SPEED
				jr	c, bm_destroy
				cp	207 - PLAYER_BULLET_SPEED + 1
				jr	nc, bm_destroy
		ENDIF
			ld	a, (_rdm)
			and	8
			jr	z, bm_back
		.bm_destroy
			call	_bullets_destroy

		.bm_back
		IF BM_SCROLL
				; if (ctx_on) scroll_room_back ();
				ld	a, (_ctx_on)
				or	a
				call	nz, _scroll_room_back
		ENDIF
			; }

		.bm_next
			; ++ bi (end of the for loop)
			ld	hl, _bi
			inc	(hl)
			ld	a, (hl)
			cp	MAX_BULLETS
			jp	c, bm_loop
			ret

			; HL = HL + bi (HL = an array of MAX_BULLETS bytes)
		.bm_idx
			ld	a, (_bi)
			add	a, l
			ld	l, a
			ret	nc
			inc	h
			ret
	#endasm
}
