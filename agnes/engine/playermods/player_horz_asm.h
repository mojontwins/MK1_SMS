// MK1_SMS - player_move (): pad, horizontal move and horizontal collision in
// Z80. Included by engine/player.h when PLAYER_MOVE_ASM is defined, after
// player_vert_asm.h (its helpers and the PM_* switches). The C it replaces
// stays in player.h; it is also next to each piece of asm as a ";" comment.

#if defined (PLAYER_MOVE_ASM) && (defined (PLAYER_PUSH_BOXES) || !defined (DEACTIVATE_KEYS))
	#error "PLAYER_MOVE_ASM: pushing boxes and opening locks from the side are not in the asm player_move yet."
#endif

#asm
		; Poll pad
		; if (!(pad0 & PAD_LEFT || pad0 & PAD_RIGHT)) {
		;	if (!pspin)	(PLAYER_SPINS)
		;	{
		;		if (pvx > 0) {
		;			pvx -= PLAYER_RX;
		;			if (pvx < 0) pvx = 0;
		;		} else if (pvx < 0) {
		;			pvx += PLAYER_RX;
		;			if (pvx > 0) pvx = 0;
		;		}
		;	}
		; }
		ld	a, (_pad0)
		and	PAD_LEFT | PAD_RIGHT
		jr	nz, pmh_pad
	IF PM_SPINS
			ld	a, (_pspin)
			or	a
			jr	nz, pmh_pad
	ENDIF
		ld	hl, (_pvx)
		ld	a, h
		or	l
		jr	z, pmh_pad
		bit	7, h
		jr	nz, pmh_fn
		ld	de, -(PLAYER_RX)
		add	hl, de
		bit	7, h
		jr	z, pmh_fs
		ld	hl, 0
		jr	pmh_fs
	.pmh_fn
		ld	de, PLAYER_RX
		add	hl, de
		bit	7, h
		jr	nz, pmh_fs
		ld	hl, 0			; >= 0: 0
	.pmh_fs
		ld	(_pvx), hl
	.pmh_pad

		; if (pad0 & PAD_LEFT) {
		;	pfacing = CELL_FACING_LEFT;
		;	if (pvx > -PLAYER_VX_MAX) pvx -= PLAYER_AX;
		; }
		ld	a, (_pad0)
		and	PAD_LEFT
		jr	z, pmh_r
		ld	a, CELL_FACING_LEFT
		ld	(_pfacing), a
		ld	hl, (_pvx)
		ld	de, -(PLAYER_VX_MAX) + 1
		call	pm_lt16
		jr	c, pmh_r
		ld	de, -(PLAYER_AX)
		add	hl, de
		ld	(_pvx), hl
	.pmh_r

		; if (pad0 & PAD_RIGHT) {
		;	pfacing = CELL_FACING_RIGHT;
		;	if (pvx < PLAYER_VX_MAX) pvx += PLAYER_AX;
		; }
		ld	a, (_pad0)
		and	PAD_RIGHT
		jr	z, pmh_mv
		ld	a, CELL_FACING_RIGHT
		ld	(_pfacing), a
		ld	hl, (_pvx)
		ld	de, PLAYER_VX_MAX
		call	pm_lt16
		jr	nc, pmh_mv
		ld	de, PLAYER_AX
		add	hl, de
		ld	(_pvx), hl
	.pmh_mv

		; Move
		; px += pvx;
		; if (pgotten) px += pgtmx;
		ld	hl, (_px)
		ld	de, (_pvx)
		add	hl, de
		ld	a, (_pgotten)
		or	a
		jr	z, pmh_m1
		ld	de, (_pgtmx)
		add	hl, de
	.pmh_m1
		ld	(_px), hl

	IF PM_SCROLL
			; Horizontal section: on to the next / previous room at once, and
			; the edges only at the section ends
			; if (sec_axis == SCROLL_H) {
			;	scroll_player_hwrap ();
			;	if (n_pant == sec_first && px < (4<<FIXBITS)) { px = 4 << FIXBITS; prx = 4; }
			;	else if (n_pant == sec_last && px > (244<<FIXBITS)) { px = 244 << FIXBITS; prx = 244; }
			;	else player_to_pixels ();
			; } else
			ld	a, (_sec_axis)
			dec	a
			jr	nz, pmh_flick
			call	_scroll_player_hwrap
			ld	a, (_sec_first)
			ld	b, a
			ld	a, (_n_pant)
			cp	b
			jr	nz, pmh_s2
			ld	hl, (_px)
			ld	de, 4 << 6
			call	pm_lt16
			jr	c, pmh_at4
		.pmh_s2
			ld	a, (_sec_last)
			ld	b, a
			ld	a, (_n_pant)
			cp	b
			jr	nz, pmh_s3
			ld	hl, (_px)
			ld	de, (244 << 6) + 1
			call	pm_lt16
			jr	nc, pmh_at244
		.pmh_s3
			call	pm_to_pixels
			jr	pmh_col
		.pmh_flick
	ENDIF
		; if (px < (4<<FIXBITS)) { px = 4 << FIXBITS; prx = 4;}
		; else if (px > (244<<FIXBITS)) { px = 244 << FIXBITS; prx = 244; }
		; else player_to_pixels ();
		ld	hl, (_px)
		ld	de, 4 << 6
		call	pm_lt16
		jr	c, pmh_at4
		ld	de, (244 << 6) + 1
		call	pm_lt16
		jr	nc, pmh_at244
		call	pm_to_pixels
		jr	pmh_col
	.pmh_at4
		ld	hl, 4 << 6
		ld	a, 4
		jr	pmh_at
	.pmh_at244
		ld	hl, 244 << 6
		ld	a, 244
	.pmh_at
		ld	(_px), hl
		ld	(_prx), a

	.pmh_col
		; Collision
		; cy1 = (pry - PLAYER_COLLISION_VSTRETCH_BG) >> 4;
		; cy2 = (pry + 15) >> 4;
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
		ld	a, (_pry)
		add	a, 15
		rra
		rrca
		rrca
		rrca
		and	$1f
		ld	(_cy2), a

		; rds16 = pvx + pgtmx;
		; if (rds16) {
		ld	hl, (_pvx)
		ld	de, (_pgtmx)
		add	hl, de
		ld	(_rds16), hl
		ld	a, h
		or	l
		jp	z, pmh_end

		;	if (rds16 < 0) {
		;		cx1 = cx2 = prx >> 4;
		;		rda = (cx1 + 1) << 4;
		;		rdm = cx1 - 1;
		;	} else {
		;		cx1 = cx2 = (prx + 8) >> 4;
		;		rda = ((cx1 - 1) << 4) + 8;
		;		rdm = cx1 + 1;
		;	}
		bit	7, h
		ld	a, (_prx)
		jr	z, pmh_c1
		rrca
		rrca
		rrca
		rrca
		and	$0f
		ld	(_cx1), a
		ld	(_cx2), a
		ld	b, a
		dec	a
		ld	(_rdm), a
		ld	a, b
		inc	a
		add	a, a
		add	a, a
		add	a, a
		add	a, a
		jr	pmh_c2
	.pmh_c1
		add	a, 8
		rra
		rrca
		rrca
		rrca
		and	$1f
		ld	(_cx1), a
		ld	(_cx2), a
		ld	b, a
		inc	a
		ld	(_rdm), a
		ld	a, b
		dec	a
		add	a, a
		add	a, a
		add	a, a
		add	a, a
		add	a, 8
	.pmh_c2
		ld	(_rda), a

		;	cm_two_points ();
		;	if ((at1 & 8) || (at2 & 8)) {
		;		pvx = 0; PLAYER_PUSH_X (); pfiring = 1;
		;	} else {
		;		hith = ((at1 & 1) || (at2 & 1));
		;	}
		call	_cm_two_points
		ld	a, (_at1)
		ld	b, a
		ld	a, (_at2)
		or	b
		ld	b, a
		and	8
		jr	z, pmh_c4
		ld	hl, 0
		ld	(_pvx), hl
	IF PM_SCROLL
			; PLAYER_PUSH_X ():
			; if (rds16 < 0 && cx1 == 15) { px = 256 << FIXBITS; scroll_player_hwrap (); }
			; else { prx = rda; px = prx << FIXBITS; }
			ld	a, (_rds16 + 1)
			bit	7, a
			jr	z, pmh_c3
			ld	a, (_cx1)
			cp	15
			jr	nz, pmh_c3
			ld	hl, 256 << 6
			ld	(_px), hl
			call	_scroll_player_hwrap
			jr	pmh_c31
		.pmh_c3
	ENDIF
		; PLAYER_PUSH_X (): prx = rda; px = prx << FIXBITS;
		ld	a, (_rda)
		ld	(_prx), a
		ld	l, a
		ld	h, 0
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		add	hl, hl
		ld	(_px), hl
	.pmh_c31
		ld	a, 1
		ld	(_pfiring), a
		jr	pmh_c5
	.pmh_c4
		ld	a, b
		and	1
		ld	(_hith), a
	.pmh_c5

		;	if (pvy > 0) hith &= ((pry & 15) > 4);
		; }
		ld	hl, (_pvy)
		bit	7, h
		jr	nz, pmh_end
		ld	a, h
		or	l
		jr	z, pmh_end
		ld	a, (_pry)
		and	15
		cp	5
		jr	nc, pmh_end
		xor	a
		ld	(_hith), a
		jr	pmh_end

		; player_to_pixels (): prx = px >> FIXBITS; pry = py >> FIXBITS;
	.pm_to_pixels
		ld	hl, (_px)
		add	hl, hl
		add	hl, hl
		ld	a, h
		ld	(_prx), a
		ld	hl, (_py)
		add	hl, hl
		add	hl, hl
		ld	a, h
		ld	(_pry), a
		ret

	.pmh_end
#endasm
