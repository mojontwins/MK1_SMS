// SMS: cocos_do () in Z80 (COCOS_DO_ASM, config.h). The C version above is
// the reference; its lines are next to each piece of asm as ";" comments.
// Comments here must not contain apostrophes or double quotes.

#ifdef MAP_SCROLL
	#asm
			defc CD_SCROLL = 1
	#endasm
#else
	#asm
			defc CD_SCROLL = 0
	#endasm
#endif
#ifdef COCO_COLLIDES
	#asm
			defc CD_COLLIDES = 1
	#endasm
#else
	#asm
			defc CD_COLLIDES = 0
	#endasm
#endif

#if PLAYER_COLLISION_VSTRETCH_FG < -7
	#error "COCOS_DO_ASM: PLAYER_COLLISION_VSTRETCH_FG below -7 is not done"
#endif

// The player was hit: C, for the game hook (rare)
void cocos_hit_player (void) {
	en_sg_2 = 1;
	#include "my/on_player_coco.h"
		pkill = en_sg_2;
	cocos_destroy ();
}

void cocos_do (void) {
	#asm
			; coco_it = COCOS_MAX; while (coco_it) {
			ld	a, COCOS_MAX
			ld	(_coco_it), a
		.cd_loop
			ld	a, (_coco_it)
			or	a
			ret	z
			;	-- coco_it;
			dec	a
			ld	(_coco_it), a

			;	if (coco_on [coco_it]) {
			ld	e, a
			ld	d, 0
			ld	hl, _coco_on
			add	hl, de
			ld	a, (hl)
			or	a
			jr	z, cd_loop

			;	Move
			;	coco_x [coco_it] += coco_vx [coco_it];
			;	coco_y [coco_it] += coco_vy [coco_it];
			ex	de, hl
			add	hl, hl
			ld	c, l				; C = coco_it * 2
			ld	de, _coco_vx
			add	hl, de
			ld	e, (hl)
			inc	hl
			ld	d, (hl)
			ld	l, c
			ld	h, 0
			push	bc
			ld	bc, _coco_x
			add	hl, bc
			pop	bc
			ld	a, (hl)
			add	a, e
			ld	(hl), a
			ld	e, a
			inc	hl
			ld	a, (hl)
			adc	a, d
			ld	(hl), a
			ld	d, a
			push	de				; new x
			ld	l, c
			ld	h, 0
			ld	de, _coco_vy
			add	hl, de
			ld	e, (hl)
			inc	hl
			ld	d, (hl)
			ld	l, c
			ld	h, 0
			ld	bc, _coco_y
			add	hl, bc
			ld	a, (hl)
			add	a, e
			ld	(hl), a
			ld	e, a
			inc	hl
			ld	a, (hl)
			adc	a, d
			ld	(hl), a
			ld	d, a				; DE = new y
			ex	de, hl
			call	cd_sra6
			ex	(sp), hl			; (sp) = y >> 6, HL = new x
			call	cd_sra6
			pop	de				; HL = x >> 6, DE = y >> 6

		IF CD_SCROLL
				; coco_xi = coco_x [coco_it] >> FIXBITS; rdx = coco_xi;
				; coco_yi = coco_y [coco_it] >> FIXBITS;
				ld	(_coco_xi), hl
				ld	a, l
				ld	(_rdx), a
				ld	(_coco_yi), de

				; if (sec_axis) {
				;	rds16 = (n_pant == cam_room) ? 0 : -256;
				;	if (coco_xi < rds16 || coco_xi > rds16 + 496 || (unsigned int) coco_yi > 208) destroy
				; } else {
				;	rds16 = (n_pant == cam_room) ? 16 : 16 - 192;
				;	if ((unsigned int) coco_xi > 248 || coco_yi < rds16 || coco_yi > rds16 + 384 - 8) destroy
				; }
				ld	a, (_cam_room)
				ld	b, a
				ld	a, (_n_pant)
				cp	b				; Z: the player is in cam_room
				ld	a, (_sec_axis)
				jr	z, cd_b0
				or	a
				ld	bc, -256
				jr	nz, cd_bh
				ld	bc, 16 - 192
				jr	cd_bv
			.cd_b0
				or	a
				ld	bc, 0
				jr	nz, cd_bh
				ld	bc, 16
			.cd_bv
				; V: HL = xi, DE = yi, BC = rds16
				ld	(_rds16), bc
				ld	a, h				; (unsigned) xi > 248 ?
				or	a
				jp	nz, cd_destroy
				ld	a, l
				cp	249
				jp	nc, cd_destroy
				ex	de, hl				; HL = yi
				or	a
				sbc	hl, bc				; yi - rds16 < 0 ?
				jp	m, cd_destroy
				ld	bc, 384 - 8 + 1
				or	a
				sbc	hl, bc				; yi - rds16 > 376 ?
				jp	p, cd_destroy
				jr	cd_render
			.cd_bh
				; H: HL = xi, DE = yi, BC = rds16
				ld	(_rds16), bc
				or	a
				sbc	hl, bc				; xi - rds16 < 0 ?
				jp	m, cd_destroy
				ld	bc, 497
				or	a
				sbc	hl, bc				; xi - rds16 > 496 ?
				jp	p, cd_destroy
				ld	a, d				; (unsigned) yi > 208 ?
				or	a
				jp	nz, cd_destroy
				ld	a, e
				cp	209
				jp	nc, cd_destroy

			.cd_render
				ld	hl, (_coco_xi)
				ld	de, (_coco_yi)
				; Render: X past 0..255 through the HAL sprite offset
				; scr_dx = pdx + (coco_xi & 0xff00); scr_dy = pdy;
				; rdm = scr_yi (coco_yi);
				; if (scr_vis) oam_index = oam_spr (coco_xi, rdm, COCO_PATTERN, COCO_PALETTE, oam_index);
				; scr_dx = pdx;
				ld	a, h
				ld	bc, (_pdx)
				add	a, b
				ld	b, a
				ld	(_scr_dx), bc
				ld	hl, (_pdy)
				ld	(_scr_dy), hl
				ex	de, hl				; HL = yi
				call	_scr_yi
				ld	a, l
				ld	(_rdm), a
				ld	a, (_scr_vis)
				or	a
				jr	z, cd_r1
				ld	hl, (_coco_xi)
				push	hl
				ld	a, (_rdm)
				ld	l, a
				push	hl
				ld	hl, COCO_PATTERN
				push	hl
				ld	hl, COCO_PALETTE
				push	hl
				ld	a, (_oam_index)
				ld	l, a
				push	hl
				call	_oam_spr
				ld	a, l
				ld	(_oam_index), a
			.cd_r1
				ld	hl, (_pdx)
				ld	(_scr_dx), hl

			IF CD_COLLIDES
					; if (sec_axis) {
					;	rds16 = (coco_xi + 4) >> 4;		-16 .. 31
					;	rda = (n_pant == cam_room ? 0 : 1) + (rds16 >> 4);
					;	if (rda > 1 || (rda && cam_room2 == 0xff)) destroy
					;	rdm = win_attr [16 + (rda ? 192 : 0) + ((((unsigned char) coco_yi + 4 - 16) >> 4) << 4) + (rds16 & 15)];
					; } else {
					;	rdm = map_attr [((coco_xi + 4) >> 4) + (((coco_yi + 4 - 16) >> 4) << 4)];
					; }
					; if (rdm & 8) destroy
					ld	hl, (_coco_xi)
					ld	de, 4
					add	hl, de
					call	cd_sra4				; HL = (xi + 4) >> 4
					ld	a, (_sec_axis)
					or	a
					jr	z, cd_cv
					ld	(_rds16), hl
					ld	a, l
					and	15
					ld	c, a				; C = rds16 & 15
					call	cd_sra4				; HL = rds16 >> 4 (-1, 0, 1)
					ld	a, (_cam_room)
					ld	b, a
					ld	a, (_n_pant)
					cp	b
					ld	a, l
					jr	z, cd_c1
					inc	a
				.cd_c1
					ld	(_rda), a
					cp	2
					jp	nc, cd_destroy			; > 1 (and -1 as 255)
					ld	hl, _win_attr + 16
					or	a
					jr	z, cd_c2
					ld	a, (_cam_room2)
					inc	a
					jp	z, cd_destroy
					ld	hl, _win_attr + 16 + 192
				.cd_c2
					ld	b, 0
					add	hl, bc				; + rds16 & 15
					push	hl
					ld	a, (_coco_yi)
					ld	e, a
					ld	d, 0
					call	cd_row				; DE = (((yl - 12) >> 4) << 4)
					pop	hl
					add	hl, de
					jr	cd_c3
				.cd_cv
					; HL = (xi + 4) >> 4
					push	hl
					ld	de, (_coco_yi)
					call	cd_row
					pop	hl
					add	hl, de
					ld	de, (_map_attr)
					add	hl, de
				.cd_c3
					ld	a, (hl)
					ld	(_rdm), a
					and	8
					jp	nz, cd_destroy
			ENDIF

				; The player can only be hit inside his room 8-bit range
				; if (coco_xi < 0 || coco_xi > 255 || coco_yi < 0 || coco_yi > 255) continue;
				; rdy = coco_yi;
				ld	a, (_coco_xi + 1)
				or	a
				jp	nz, cd_loop
				ld	a, (_coco_yi + 1)
				or	a
				jp	nz, cd_loop
				ld	a, (_coco_yi)
				ld	(_rdy), a
		ELSE
				; rdx = coco_x [coco_it] >> FIXBITS;
				; rdy = coco_y [coco_it] >> FIXBITS;
				ld	a, l
				ld	(_rdx), a
				ld	a, e
				ld	(_rdy), a

				; Out of bounds?
				; if (rdx > 248 || rdy > 208) destroy
				ld	a, (_rdx)
				cp	249
				jp	nc, cd_destroy
				ld	a, (_rdy)
				cp	209
				jp	nc, cd_destroy

				; Render
				; rdm = scr_y (rdy);
				; oam_index = oam_spr (rdx, rdm, COCO_PATTERN, COCO_PALETTE, oam_index);
				ld	a, (_rdy)
				add	a, 0 + SPRITE_ADJUST
				ld	(_rdm), a
				ld	a, (_rdx)
				ld	l, a
				ld	h, 0
				push	hl
				ld	a, (_rdm)
				ld	l, a
				push	hl
				ld	hl, COCO_PATTERN
				push	hl
				ld	hl, COCO_PALETTE
				push	hl
				ld	a, (_oam_index)
				ld	l, a
				push	hl
				call	_oam_spr
				ld	a, l
				ld	(_oam_index), a

			IF CD_COLLIDES
					; rdm = map_attr [((rdx + 4) >> 4) | ((rdy + 4 - 16) & 0xf0)];
					; if (rdm & 8) destroy
					;	(ints: rdy < 12 gives a row before the room)
					ld	a, (_rdy)
					ld	l, a
					ld	h, 0
					ld	de, -12
					add	hl, de
					ld	a, l
					and	$f0				; (an int & 0xf0: 0..240)
					ld	l, a
					ld	h, 0
					ld	a, (_rdx)
					add	a, 4
					rrca
					rrca
					rrca
					rrca
					and	15
					or	l
					ld	l, a
					ld	de, _map_attr			; (flick screen: the array)
					add	hl, de
					ld	a, (hl)
					ld	(_rdm), a
					and	8
					jp	nz, cd_destroy
			ENDIF
		ENDIF

			; Collide w/player
			; if (pflickering == 0 &&
			;	rdx + 7 >= prx && rdx <= prx + 7 &&
			;	rdy + 7 + PLAYER_COLLISION_VSTRETCH_FG >= pry && rdy <= pry + 12
			; ) { (C) en_sg_2 = 1; on_player_coco.h; pkill = en_sg_2; cocos_destroy (); }
			ld	a, (_pflickering)
			or	a
			jp	nz, cd_loop
			ld	a, (_prx)
			ld	b, a
			ld	a, (_rdx)
			ld	c, a
			ld	d, 7
			call	cd_near				; C + 7 >= B && C <= B + 7
			jp	nc, cd_loop
			ld	a, (_pry)
			ld	b, a
			ld	a, (_rdy)
			ld	c, a
			ld	h, 7 + PLAYER_COLLISION_VSTRETCH_FG
			ld	d, 12
			call	cd_near2			; C + H >= B && C <= B + D
			jp	nc, cd_loop
			call	_cocos_hit_player
			jp	cd_loop

		.cd_destroy
			call	_cocos_destroy
			jp	cd_loop

			; HL = HL >> 6, signed
		.cd_sra6
			ld	a, l
			rlca
			rlca
			and	3
			ld	l, a
			ld	a, h
			add	a, a
			add	a, a
			or	l
			ld	l, a
			ld	a, h
			rlca
			rlca
			and	3
			bit	1, a
			jr	z, cd_s61
			or	$fc
		.cd_s61
			ld	h, a
			ret

			; HL = HL >> 4, signed
		.cd_sra4
			sra	h
			rr	l
			sra	h
			rr	l
			sra	h
			rr	l
			sra	h
			rr	l
			ret

			; DE = int y: DE = ((y + 4 - 16) >> 4) << 4, that is (y - 12) & ~15
		.cd_row
			ld	hl, -12
			add	hl, de
			ld	a, l
			and	$f0
			ld	e, a
			ld	d, h
			ret

			; Carry = (C + D >= B && C <= B + D), ints (C, B, D bytes)
		.cd_near
			ld	h, d
			; Carry = (C + H >= B && C <= B + D), ints
		.cd_near2
			ld	a, c
			add	a, h
			jr	c, cd_n1			; >= 256: >= B
			cp	b
			jr	c, cd_nno			; C + H < B
		.cd_n1
			ld	a, b
			add	a, d
			jr	c, cd_nyes			; B + D >= 256: >= C
			cp	c				; carry if B + D < C
			ccf
			ret
		.cd_nyes
			scf
			ret
		.cd_nno
			or	a
			ret
	#endasm
}
