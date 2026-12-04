// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Use this alongisde map_renderer_complex.h
// (#define MAP_RENDERER_COMPLEX)

// Reaching this point, map_buff has the decompressed map screen.
// You can write as many modifications as you like here:

// SMS: in Z80. The scroller decodes a room while the game runs (when the
// camera enters it), so this has to be fast: about 15,000 cycles for the
// worst rooms instead of more than 100,000 in C. The C is kept next to the
// asm as comments. The random numbers are the same, in the same order
// (rand8: the HAL's xorshift, its seed hal_seed kept in DE here), and the
// scratch globals end with the values the C leaves in them.
// map_buff is a pointer into the scroller's window (MAP_SCROLL) or the
// room buffer (flick screen); map_buff [-1] is read as the C reads it.

#ifdef MAP_SCROLL
	#asm
			ld	hl, (_map_buff)
			ld	(_gp_ram), hl
	#endasm
#else
	#asm
			ld	hl, _map_buff
			ld	(_gp_ram), hl
	#endasm
#endif

#asm
		EXTERN	hal_seed

		; set_rand (n_pant + 1 + level + level);
		ld	a, (_level)
		add	a, a
		ld	l, a
		ld	h, 0
		ld	a, (_n_pant)
		inc	a
		ld	e, a
		ld	d, 0
		add	hl, de
		call	_set_rand

		; switch (level_world) {
		ld	a, (_level_world)
		or	a
		jp	z, mrc_clouds
		dec	a
		jr	z, mrc_w1
		dec	a
		jp	z, mrc_w2
		dec	a
		jp	z, mrc_w3
		dec	a
		jp	z, mrc_w4
		dec	a
		jp	z, mrc_w5
		jp	mrc_end

	.mrc_w1
		;	case 1:
		;		Strip of water at the bottom of the level
		;		if (level != 3 || n_pant > 14) {
		;			for (gpit = 176; gpit < 192; gpit ++) map_buff [gpit] = 18;
		;		}
		;		(and on to case 0)
		ld	a, (_level)
		cp	3
		jr	nz, mrc_w1a
		ld	a, (_n_pant)
		cp	15
		jr	c, mrc_clouds
	.mrc_w1a
		ld	hl, (_gp_ram)
		ld	de, 176
		add	hl, de
		ld	b, 16
	.mrc_w1b
		ld	(hl), 18
		inc	hl
		djnz	mrc_w1b
		ld	a, 192
		ld	(_gpit), a

	.mrc_clouds
		;	case 0:
		;		Random clouds, find a nice spot but don't try hard
		;		gpit = 5; while (gpit --) {
		;			gpjt = 4; while (gpjt --) {
		;				rdx = rand8 () & 0xf;
		;				rdy = rand8 () & 0xf;
		;				rda = (rdy << 4) | rdx;
		;				if (map_buff [rda] == 0 && map_buff [rda + 1] == 0 && rdy < 12) {
		;					map_buff [rda] = 16;
		;					map_buff [rda + 1] = 17;
		;					break;
		;				}
		;			}
		;		}
		;		break;
		ld	de, (hal_seed)
		ld	b, 5			; gpit
	.mrc_c1
		ld	c, 4			; gpjt
	.mrc_c2
		dec	c
		; rdx = rand8 () & 0xf
		ld	a, d
		rra
		ld	a, e
		rra
		xor	d
		ld	d, a
		ld	a, e
		rra
		ld	a, d
		rra
		xor	e
		ld	e, a
		xor	d
		ld	d, a
		ld	a, e
		and	$0f
		ld	(_rdx), a
		; rdy = rand8 () & 0xf
		ld	a, d
		rra
		ld	a, e
		rra
		xor	d
		ld	d, a
		ld	a, e
		rra
		ld	a, d
		rra
		xor	e
		ld	e, a
		xor	d
		ld	d, a
		ld	a, e
		and	$0f
		ld	(_rdy), a
		; rda = (rdy << 4) | rdx
		push	de
		ld	h, a			; rdy
		add	a, a
		add	a, a
		add	a, a
		add	a, a
		ld	l, a
		ld	a, (_rdx)
		or	l
		ld	(_rda), a
		ld	e, a
		ld	d, 0
		ld	a, h			; rdy, for rdy < 12
		ld	hl, (_gp_ram)
		add	hl, de
		pop	de
		; if (map_buff [rda] == 0 && map_buff [rda + 1] == 0 && rdy < 12)
		cp	12
		jr	nc, mrc_c3
		ld	a, (hl)
		inc	hl
		or	(hl)
		jr	nz, mrc_c3
		ld	(hl), 17
		dec	hl
		ld	(hl), 16
		jr	mrc_c4			; break
	.mrc_c3
		ld	a, c
		or	a
		jr	nz, mrc_c2
		dec	c			; gpjt ends at 255
	.mrc_c4
		djnz	mrc_c1
		ld	(hal_seed), de
		ld	a, c
		ld	(_gpjt), a
		ld	a, 255
		ld	(_gpit), a
		jp	mrc_end

	.mrc_w5
		;	case 5:
		;		if (level_act < 2) { ... break; }	(else on to case 4)
		ld	a, (_level_act)
		cp	2
		jp	nc, mrc_w4
		;		for (gpit = 0; gpit < 192; gpit ++) {
		;			rdt = map_buff [gpit];
		;			switch (level_act) {
		;				case 0:
		;					if (rdt == 0) rdt = level5_bg [gpit];
		;					else if ((rdt == 8 || rdt == 10) && map_buff [gpit - 1] == rdt) rdt += 17;
		;					break;
		;				case 1:
		;					if (rdt == 0) {
		;						if (n_pant > 5 && n_pant != 16) rdt = level5_bg [gpit];
		;					} else if ((rdt == 5 || rdt == 7) && map_buff [gpit - 1] == rdt) rdt += 17;
		;					break;
		;			}
		;			map_buff [gpit] = rdt;
		;		}
		;		break;
		;	Here: C = the first of the two tiles that join (8 or 5), the second is
		;	C + 2; B = 1 if the background is drawn on empty tiles; gpit counts.
		or	a
		ld	c, 8
		ld	b, 1
		jr	z, mrc_5a
		ld	c, 5
		ld	b, 0
		ld	a, (_n_pant)
		cp	6
		jr	c, mrc_5a
		cp	16
		jr	z, mrc_5a
		inc	b
	.mrc_5a
		ld	hl, (_gp_ram)
		ld	de, _level5_bg
		xor	a
		ld	(_gpit), a
	.mrc_5l
		ld	a, (hl)
		or	a
		jr	nz, mrc_5b
		; rdt == 0: the background (or not)
		dec	b
		inc	b
		jr	z, mrc_5n
		ld	a, (de)
		ld	(hl), a
		jr	mrc_5n
	.mrc_5b
		; (rdt == C || rdt == C + 2) && map_buff [gpit - 1] == rdt: rdt += 17
		cp	c
		jr	z, mrc_5c
		sub	2
		cp	c
		ld	a, (hl)
		jr	nz, mrc_5n
	.mrc_5c
		dec	hl
		cp	(hl)
		inc	hl
		jr	nz, mrc_5n
		add	a, 17
		ld	(hl), a
	.mrc_5n
		inc	hl
		inc	de
		ld	a, (_gpit)
		inc	a
		ld	(_gpit), a
		cp	192
		jr	c, mrc_5l
		dec	hl
		ld	a, (hl)
		ld	(_rdt), a
		jp	mrc_end

	.mrc_w4
		;	case 4:
		;		rdc = (map_buff [0] != 4);	Cheap way to distinguish between outside / inside
		;		(and on to cases 2 and 3)
		ld	hl, (_gp_ram)
		ld	a, (hl)
		sub	4
		jr	z, mrc_4a
		ld	a, 1
	.mrc_4a
		ld	(_rdc), a
		jp	mrc_crap

		; The loops of cases 2, 3 (and 4) all start with:
		;	for (gpit = 0; gpit < 192; gpit ++) {
		;		rdt = map_buff [gpit];
		;		rdb = rand8 ();
		; and end with:
		;		if (rdt == 0 && (rdb & 7) == 1 && (rdc || level_world < 4)) rdt = 21;
		;		map_buff [gpit] = rdt;
		;	}
		; Each world has its own loop. HL = &map_buff [gpit], C = gpit, DE = the
		; seed, A = rdt, B = rdb.

	.mrc_w3
		;	Wet Ruins Zone embellishments
		;		if (rdt == 1) rdt = 16 + (rdb & 3);
		;		switch (rdt) {
		;			case 8: case 12: rdt = 16 + rdt + (gpit & 1) + ((gpit >> 3) & 2);
		;		}
		ld	hl, (_gp_ram)
		ld	de, (hal_seed)
		ld	c, 0
	.mrc_3l
		ld	a, d
		rra
		ld	a, e
		rra
		xor	d
		ld	d, a
		ld	a, e
		rra
		ld	a, d
		rra
		xor	e
		ld	e, a
		xor	d
		ld	d, a
		ld	b, e			; rdb
		ld	a, (hl)			; rdt
		cp	1
		jr	nz, mrc_3a
		ld	a, b
		and	3
		add	a, 16
		jr	mrc_3w
	.mrc_3a
		call	mrc_8_12
		or	a
		call	z, mrc_sparkle
	.mrc_3w
		ld	(hl), a
		inc	hl
		inc	c
		ld	a, c
		cp	192
		jr	c, mrc_3l
		jp	mrc_loop_end

	.mrc_w2
		;	Bosque de Badajoz Zone embellishments
		;		if (gpit > 16) {
		;			rda = map_buff [gpit - 16];
		;			if (rdt == 8) {
		;				if (rda == 4) rdt = 16;
		;				else if (rda == 6) rdt = 17;
		;			} else if (rdt == 10 && rda == 13) rdt = 20;
		;			else if (rdt == 2 && rda != 2 && rda != 19) rdt = 3;
		;		}
		;		if (gpit < 176) {
		;			rda = map_buff [gpit + 16];
		;			if (rdt == 0 && rda == 2) rdt = 19;
		;			else if (rdt == 2 && rda != 2) rdt = 18;
		;		}
		ld	hl, (_gp_ram)
		ld	de, (hal_seed)
		ld	c, 0
	.mrc_2l
		ld	a, d
		rra
		ld	a, e
		rra
		xor	d
		ld	d, a
		ld	a, e
		rra
		ld	a, d
		rra
		xor	e
		ld	e, a
		xor	d
		ld	d, a
		ld	b, e			; rdb
		push	de
		ld	de, -16
		ld	a, c
		cp	17
		jr	c, mrc_2b		; gpit <= 16
		push	hl
		add	hl, de
		ld	e, (hl)			; rda = map_buff [gpit - 16]
		pop	hl
		ld	a, (hl)			; rdt
		cp	8
		jr	nz, mrc_2a1
		ld	d, a
		ld	a, e
		cp	4
		ld	a, 16
		jr	z, mrc_2a9
		ld	a, e
		cp	6
		ld	a, 17
		jr	z, mrc_2a9
		ld	a, d
		jr	mrc_2a9
	.mrc_2a1
		cp	10
		jr	nz, mrc_2a2
		ld	d, a
		ld	a, e
		cp	13
		ld	a, 20
		jr	z, mrc_2a9
		ld	a, d
		jr	mrc_2a9
	.mrc_2a2
		cp	2
		jr	nz, mrc_2a9
		ld	a, e
		cp	2
		ld	a, 2
		jr	z, mrc_2a9
		ld	a, e
		cp	19
		ld	a, 2
		jr	z, mrc_2a9
		inc	a			; 3
	.mrc_2a9
		ld	(hl), a			; (rdt, for now)
		ld	a, e
		ld	(_rda), a
	.mrc_2b
		ld	a, c
		cp	176
		ld	a, (hl)
		jr	nc, mrc_2c		; gpit >= 176
		ld	de, 16
		push	hl
		add	hl, de
		ld	e, (hl)			; rda = map_buff [gpit + 16]
		pop	hl
		ld	d, a
		ld	a, e
		ld	(_rda), a
		ld	a, d
		or	a
		jr	nz, mrc_2b1
		ld	a, e
		cp	2
		ld	a, 0
		jr	nz, mrc_2c
		ld	a, 19
		jr	mrc_2c
	.mrc_2b1
		cp	2
		jr	nz, mrc_2c
		ld	a, e
		cp	2
		ld	a, 2
		jr	z, mrc_2c
		ld	a, 18
	.mrc_2c
		pop	de
		or	a
		call	z, mrc_sparkle
		ld	(hl), a
		inc	hl
		inc	c
		ld	a, c
		cp	192
		jp	c, mrc_2l
		jp	mrc_loop_end

	.mrc_crap
		;	Crap Brains embellishments (world 4, and the final boss: world 5 act 2)
		;		if (rdt == 1 || rdt == 3) {
		;			rda = map_buff [gpit - 1];
		;			if (rda != rdt && rda != rdt + 16) rdt = rdt + 16;
		;			else {
		;				rda = map_buff [gpit + 1];
		;				if (rda != rdt) rdt = rdt + 17;
		;			}
		;		}
		;		if (level_act == 1) {
		;			if (rdt == 2 && toggle_switch == 0) rdt = 0;
		;			if (rdt == 4 && toggle_switch) rdt = 0;
		;		}
		;		switch (rdt) {
		;			case 8: case 12: rdt = 16 + rdt + (gpit & 1) + ((gpit >> 3) & 2);
		;		}
		;		(the sparkle only if rdc: the outside)
		;	The tile the toggle switch takes away is in mrc_tog: 2 (switch off)
		;	or 4 (switch on) in act 1, 0 (none) in other acts.
		xor	a
		ld	(_mrc_tog), a
		ld	a, (_level_act)
		dec	a
		jr	nz, mrc_ca
		ld	a, (_toggle_switch)
		or	a
		ld	a, 2
		jr	z, mrc_cb
		ld	a, 4
	.mrc_cb
		ld	(_mrc_tog), a
	.mrc_ca
		ld	hl, (_gp_ram)
		ld	de, (hal_seed)
		ld	c, 0
	.mrc_4l
		ld	a, d
		rra
		ld	a, e
		rra
		xor	d
		ld	d, a
		ld	a, e
		rra
		ld	a, d
		rra
		xor	e
		ld	e, a
		xor	d
		ld	d, a
		ld	b, e			; rdb
		ld	a, (hl)			; rdt
		cp	1
		jr	z, mrc_4a1
		cp	3
		jr	nz, mrc_4b
	.mrc_4a1
		push	de
		ld	d, a			; rdt
		dec	hl
		ld	e, (hl)			; rda = map_buff [gpit - 1]
		inc	hl
		cp	e
		jr	z, mrc_4a2
		add	a, 16
		cp	e
		jr	nz, mrc_4a3		; rdt + 16
	.mrc_4a2
		inc	hl
		ld	e, (hl)			; rda = map_buff [gpit + 1]
		dec	hl
		ld	a, d
		cp	e
		jr	z, mrc_4a3
		add	a, 17
	.mrc_4a3
		ld	d, a
		ld	a, e
		ld	(_rda), a
		ld	a, d
		pop	de
	.mrc_4b
		push	hl
		ld	hl, _mrc_tog
		cp	(hl)			; 0, 2 or 4 (set above)
		pop	hl
		jr	nz, mrc_4c
		or	a
		jr	z, mrc_4c		; (no toggle: 0 stays 0)
		xor	a
	.mrc_4c
		call	mrc_8_12
		or	a
		jr	nz, mrc_4w
		ld	a, (_rdc)
		or	a
		ld	a, 0
		call	nz, mrc_sparkle
	.mrc_4w
		ld	(hl), a
		inc	hl
		inc	c
		ld	a, c
		cp	192
		jp	c, mrc_4l

	.mrc_loop_end
		ld	(hal_seed), de
		ld	(_gpit), a
		dec	hl
		ld	a, (hl)
		ld	(_rdt), a
		ld	a, b
		ld	(_rdb), a
		jp	mrc_end

		; A = rdt: case 8: case 12: rdt = 16 + rdt + (gpit & 1) + ((gpit >> 3) & 2);
		; (C = gpit)
	.mrc_8_12
		cp	8
		jr	z, mrc_812
		cp	12
		ret	nz
	.mrc_812
		push	bc
		ld	b, a
		ld	a, c
		rrca
		rrca
		rrca
		and	2
		bit	0, c
		jr	z, mrc_8121
		inc	a
	.mrc_8121
		add	a, b
		add	a, 16
		pop	bc
		ret

		; A = rdt = 0, B = rdb: if ((rdb & 7) == 1) rdt = 21;
	.mrc_sparkle
		ld	a, b
		and	7
		dec	a
		ld	a, 0
		ret	nz
		ld	a, 21
		ret

	.mrc_end
#endasm
