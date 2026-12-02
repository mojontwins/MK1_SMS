// MK1_SMS - vertical scroller, part 2 (MAP_SCROLL_VERTICAL)
// The window of two rooms, the camera with its dead zone, the name-table
// ring and the player moving between rooms. Z80 assembly; the only C is
// scroll_enter_room (it runs the game's own hook, my/on_entering_screen.h).
// Model: engine/scroller_early.h. Design: docs/SCROLLER.md.

#ifdef MAP_SCROLL_VERTICAL

#ifndef SCROLL_ZONE_TOP
	#define SCROLL_ZONE_TOP		64		// Dead zone: the camera doesn't move while the
#endif
#ifndef SCROLL_ZONE_BOTTOM
	#define SCROLL_ZONE_BOTTOM	104		// player's screen y is between these two
#endif
#ifndef SCROLL_MAX_SPEED
	#define SCROLL_MAX_SPEED	3		// Pixels per frame the camera catches up at
#endif

#define SCROLL_CAM_MAX			((MAP_H - 1) * 192)
#define SCROLL_ROW_VRAM(r)		(0x3800 + ((r) % 14) * 128)

// Decode room sr_room into half sr_half of the window (tiles, behaviours,
// decorations, locks, tile_got): the map renderer, with the window as its
// buffers and n_pant = the room. Beyond the map: walls.
void scroll_room_decode (void) {
	#asm
			call	_scroll_point_at
			ld	a, (_sr_room)
			cp	MAP_H
			jr	nc, srd_walls
			ld	hl, _n_pant
			ld	b, (hl)
			ld	(hl), a
			push	bc
			call	_draw_scr
			pop	bc
			ld	a, b
			ld	(_n_pant), a
			ret
		.srd_walls
			ld	hl, (_map_buff)
			ld	de, (_map_attr)
			ld	b, 192
		.srd_w
			ld	(hl), 0
			inc	hl
			ld	a, 8
			ld	(de), a
			inc	de
			djnz	srd_w
	#endasm
}

// Enemies of room sr_room into its slot bank (sr_room & 1), after saving the
// room that leaves the bank (PERSISTENT_ENEMIES)
void scroll_enems_bank (void) {
	#asm
			ld	a, (_sr_room)
			and	1
			ld	e, a
			ld	d, 0
			ld	hl, _en_bank_room
			add	hl, de
			push	hl			; &en_bank_room [b]
			add	a, a
			add	a, e			; A = b * 3: first slot of the bank
			ld	(_en_base), a
	#endasm
	#ifdef PERSISTENT_ENEMIES
		#asm
				; Save the outgoing room, for i = 0 .. 2:
				;	ep_x [room * 3 + i] = EN_X (base + i); and the same for y, mx, my
				ld	a, (hl)
				cp	MAP_H
				jr	nc, seb_nosave
				ld	l, a
				add	a, a
				add	a, l
				ld	e, a			; E = room * 3: index in ep_*
				ld	a, (_en_base)
				ld	c, a			; C = slot
				push	ix
				ld	b, 3
			.seb_save
				push	bc
				push	de
				ld	a, c
				call	en_rec_hl
				push	hl
				pop	ix			; IX = the record
				pop	de
				push	de
				ld	d, 0
				ld	hl, _ep_x
				add	hl, de
				ld	a, (ix + EN_O_X)
				ld	(hl), a
				ld	hl, _ep_y
				add	hl, de
				ld	a, (ix + EN_O_Y)
				ld	(hl), a
				ld	hl, _ep_mx
				add	hl, de
				ld	a, (ix + EN_O_MX)
				ld	(hl), a
				ld	hl, _ep_my
				add	hl, de
				ld	a, (ix + EN_O_MY)
				ld	(hl), a
				pop	de
				inc	e
				pop	bc
				inc	c
				djnz	seb_save
				pop	ix
			.seb_nosave
		#endasm
	#endif
	#asm
			pop	hl
			ld	a, (_sr_room)
			ld	(hl), a			; en_bank_room [b] = room
			cp	MAP_H
			jr	nc, seb_empty
			; enems_load with n_pant = room, into slots base .. base + 2
			ld	hl, _n_pant
			ld	b, (hl)
			ld	(hl), a
			push	bc
			ld	hl, _cam_room
			sub	(hl)
			ld	(_sr_half), a
			call	_scroll_point_at
			call	_enems_load
			pop	bc
			ld	a, b
			ld	(_n_pant), a
			jr	seb_sprid
		.seb_empty
			; EN_T (base + i) = 0, for i = 0 .. 2
			ld	a, (_en_base)
			ld	b, 3
		.seb_e
			push	af
			push	bc
			call	en_rec_hl
			ld	(hl), 0
			pop	bc
			pop	af
			inc	a
			djnz	seb_e
		.seb_sprid
			; en_spr_id [base + i] = EN_S (base + i), for i = 0 .. 2
			ld	a, (_en_base)
			ld	b, 3
		.seb_s
			push	af
			push	bc
			ld	c, a
			call	en_rec_hl
			inc	hl			; EN_O_S = 1
			ld	a, (hl)
			ld	b, 0
			ld	hl, _en_spr_id
			add	hl, bc
			ld	(hl), a
			pop	bc
			pop	af
			inc	a
			djnz	seb_s
			xor	a
			ld	(_en_base), a
	#endasm
}

// The whole window for cam_room (level start)
void scroll_window_load (void) {
	#asm
			; Walls around the window: 1 row above, 4 below
			ld	hl, _win_attr
			ld	b, 16
		.swl_top
			ld	(hl), 8
			inc	hl
			djnz	swl_top
			ld	hl, _win_attr + 16 + 384
			ld	b, 64
		.swl_bot
			ld	(hl), 8
			inc	hl
			djnz	swl_bot

			call	_scroll_win_dy
			ld	a, (_cam_room)
			ld	(_sr_room), a
			xor	a
			ld	(_sr_half), a
			call	_scroll_room_decode
			ld	a, (_cam_room)
			inc	a
			ld	(_sr_room), a
			ld	a, 1
			ld	(_sr_half), a
			call	_scroll_room_decode

			ld	a, $ff
			ld	(_en_bank_room), a
			ld	(_en_bank_room + 1), a
			ld	a, (_cam_room)
			ld	(_sr_room), a
			call	_scroll_enems_bank
			ld	a, (_cam_room)
			inc	a
			ld	(_sr_room), a
			call	_scroll_enems_bank
			jp	_scroll_point_at_player
	#endasm
}

// The camera crossed into the room below (cam_room + 1): slide the window
void scroll_window_down (void) {
	#asm
			ld	hl, _win_map + 192
			ld	de, _win_map
			ld	bc, 192
			ldir
			ld	hl, _win_attr + 16 + 192
			ld	de, _win_attr + 16
			ld	bc, 192
			ldir
	#endasm
	#if defined (ENABLE_BREAKABLE) && !defined (BREAKABLES_SOFT)
		#asm
				ld	hl, _win_brk + 192
				ld	de, _win_brk
				ld	bc, 192
				ldir
		#endasm
	#endif
	#asm
			ld	hl, _cam_room
			inc	(hl)
			ld	a, (hl)
			inc	a
			ld	(_sr_room), a
			ld	a, 1
			ld	(_sr_half), a
			call	_scroll_room_decode
			call	_scroll_enems_bank
			call	_scroll_win_dy
			jp	_scroll_point_at_player
	#endasm
}

// ... into the room above
void scroll_window_up (void) {
	#asm
			ld	hl, _win_map + 191
			ld	de, _win_map + 383
			ld	bc, 192
			lddr
			ld	hl, _win_attr + 16 + 191
			ld	de, _win_attr + 16 + 383
			ld	bc, 192
			lddr
	#endasm
	#if defined (ENABLE_BREAKABLE) && !defined (BREAKABLES_SOFT)
		#asm
				ld	hl, _win_brk + 191
				ld	de, _win_brk + 383
				ld	bc, 192
				lddr
		#endasm
	#endif
	#asm
			ld	hl, _cam_room
			dec	(hl)
			ld	a, (hl)
			ld	(_sr_room), a
			xor	a
			ld	(_sr_half), a
			call	_scroll_room_decode
			call	_scroll_enems_bank
			call	_scroll_win_dy
			jp	_scroll_point_at_player
	#endasm
}

// Build row sr_row and leave it for the next vblank
void scroll_row_send (void) {
	#asm
			call	_scroll_row_build
			ld	hl, (_sr_row)
			call	_scroll_row_vram	; DE = address
			push	de			; nt_row_upload (vram, src, len): callee
			ld	hl, _row_buf
			push	hl
			ld	hl, 128
			push	hl
			call	_nt_row_upload
	#endasm
}

// Scroll registers = cam_y (taken at the next vblank)
void scroll_set_regs (void) {
	#asm
			ld	hl, 0
			push	hl
			ld	hl, (_cam_y)
			push	hl
			call	_scroll
	#endasm
}

// pdy = the player's room offset
void scroll_pdy (void) {
	#asm
			ld	hl, (_win_dy0)
			ld	a, (_cam_room)
			ld	b, a
			ld	a, (_n_pant)
			cp	b
			jr	z, spd_top
			ld	de, 192
			add	hl, de
		.spd_top
			ld	(_pdy), hl
	#endasm
}

// pry = py >> 6 (low byte): na_th_an's HLshr6_A
void scroll_py_to_pry (void) {
	#asm
			ld	hl, (_py)
			sla	h
			sla	h
			ld	a, l
			rlca
			rlca
			and	3
			or	h
			ld	(_pry), a
	#endasm
}

// Name table: every ring row from the window, display off
void scroll_nt_fill (void) {
	#asm
			ld	hl, (_cam_y)
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			ld	(_ring_top), hl
			ld	(_sr_row), hl
			ld	b, 14
		.snf_row
			push	bc
			call	_scroll_row_build
			ld	hl, (_sr_row)
			call	_scroll_row_vram
			; No interrupt between setting the VDP address and the data:
			; the frame interrupt reads the VDP status, and with the display
			; on it writes the VDP too (one row was left half drawn).
			di
			ld	a, e
			out	($bf), a
			ld	a, d
			or	$40
			out	($bf), a
			ld	hl, _row_buf
			ld	bc, 128 * 256 + $be
			otir
			ei
			ld	hl, (_sr_row)
			inc	hl
			ld	(_sr_row), hl
			pop	bc
			djnz	snf_row
			jp	_scroll_set_regs
	#endasm
}

// The camera, once a frame: dead zone, catch up, clamp; the window and the
// ring follow, and the scroll registers are set for the next vblank.
void scroll_camera (void) {
	#asm
			; sy = pry - 16 + pdy: screen y of the player
			ld	a, (_pry)
			ld	l, a
			ld	h, 0
			ld	de, -16
			add	hl, de
			ld	de, (_pdy)
			add	hl, de			; HL = sy

			ld	a, (_scroll_frozen)
			or	a
			jp	nz, sc_frozen

			; Inside the dead zone: nothing
			ld	de, -SCROLL_ZONE_TOP
			push	hl
			add	hl, de
			bit	7, h
			pop	hl
			jr	nz, sc_up		; sy < ZONE_TOP
			ld	de, -(SCROLL_ZONE_BOTTOM + 1)
			add	hl, de			; sy - ZONE_BOTTOM - 1
			bit	7, h
			ret	nz			; sy <= ZONE_BOTTOM
			inc	hl			; mv = sy - ZONE_BOTTOM >= 1
			ld	a, h
			or	a
			jr	nz, sc_dmax
			ld	a, l
			cp	SCROLL_MAX_SPEED + 1
			jr	c, sc_down
		.sc_dmax
			ld	hl, SCROLL_MAX_SPEED
		.sc_down
			; new = min (cam_y + mv, CAM_MAX)
			ld	de, (_cam_y)
			add	hl, de
			ld	de, 0 + SCROLL_CAM_MAX
			ex	de, hl
			or	a
			sbc	hl, de			; CAM_MAX - new
			jr	nc, sc_dok
			ld	de, 0 + SCROLL_CAM_MAX
		.sc_dok
			ex	de, hl			; HL = new
			ld	de, (_cam_y)
			or	a
			sbc	hl, de
			ret	z			; at the bottom already
			add	hl, de
			ld	(_cam_y), hl
			call	_scroll_win_dy
			; Window: win_dy0 <= -192 -> the camera is in the room below
			ld	hl, (_win_dy0)
			ld	de, 192
			add	hl, de
			bit	7, h
			jr	nz, sc_wdown
			ld	a, h
			or	l
			jr	nz, sc_dring
		.sc_wdown
			call	_scroll_window_down
		.sc_dring
			call	_scroll_pdy
			; Ring: (cam_y + 191) >> 4 >= ring_top + 14 -> a row in at the bottom
			ld	hl, (_cam_y)
			ld	de, 191
			add	hl, de
			call	sc_shr4
			ex	de, hl
			ld	hl, (_ring_top)
			ld	bc, 14
			add	hl, bc
			ex	de, hl			; HL = bottom row, DE = ring_top + 14
			or	a
			sbc	hl, de
			jr	c, sc_regs
			add	hl, de
			ld	(_sr_row), hl
			ld	hl, (_ring_top)
			inc	hl
			ld	(_ring_top), hl
			call	_scroll_row_send
			jr	sc_regs

		.sc_up
			; mv = max (sy - ZONE_TOP, -MAX_SPEED) < 0
			ld	de, -SCROLL_ZONE_TOP
			add	hl, de
			ld	de, SCROLL_MAX_SPEED
			push	hl
			add	hl, de
			bit	7, h
			pop	hl
			jr	z, sc_uok
			ld	hl, -SCROLL_MAX_SPEED
		.sc_uok
			; new = max (cam_y + mv, 0)
			ld	de, (_cam_y)
			add	hl, de
			jr	c, sc_uset		; no borrow: still >= 0
			ld	hl, 0
		.sc_uset
			ld	a, h
			or	l
			jr	nz, sc_umove
			ld	a, d
			or	e
			ret	z			; at the top already
		.sc_umove
			ld	(_cam_y), hl
			call	_scroll_win_dy
			; Window: win_dy0 > 0 -> the camera is in the room above
			ld	hl, (_win_dy0)
			bit	7, h
			jr	nz, sc_uring
			ld	a, h
			or	l
			jr	z, sc_uring
			call	_scroll_window_up
		.sc_uring
			call	_scroll_pdy
			; Ring: cam_y >> 4 < ring_top -> a row in at the top
			ld	hl, (_cam_y)
			call	sc_shr4
			ld	de, (_ring_top)
			or	a
			sbc	hl, de
			jr	nc, sc_regs
			dec	de
			ld	(_ring_top), de
			ld	(_sr_row), de
			call	_scroll_row_send
		.sc_regs
			jp	_scroll_set_regs

		.sc_frozen
			; Text bar on screen: the camera stays, and the player stays on
			; screen (8 <= sy <= 168)
			ld	de, -8
			push	hl
			add	hl, de
			bit	7, h
			pop	hl
			jr	z, sc_f2
			ex	de, hl			; sy < 8: py += (8 - sy) << 6
			ld	hl, 8
			or	a
			sbc	hl, de
			jr	sc_fadd
		.sc_f2
			ld	de, -169
			add	hl, de
			bit	7, h
			ret	nz			; sy <= 168
			inc	hl			; sy - 168 > 0: py -= (sy - 168) << 6
			ex	de, hl
			ld	hl, 0
			or	a
			sbc	hl, de
		.sc_fadd
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl			; << FIXBITS
			ld	de, (_py)
			add	hl, de
			ld	(_py), hl
			jp	_scroll_py_to_pry

		.sc_shr4
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			ret
	#endasm
}

// The player crossed into the room above or below (no redraw, unlike
// flickscreen.h): n_pant and py change. Runs where flickscreen ran.
void scroll_player_room (void) {
	#asm
			ld	hl, (_py)
			ld	de, -(16 << FIXBITS)
			add	hl, de
			bit	7, h
			jr	z, spr_down		; py >= 16 << 6
			ld	a, (_n_pant)
			or	a
			ret	z
			dec	a
			ld	(_n_pant), a
			ld	hl, (_py)
			ld	de, 192 << FIXBITS
			jr	spr_set
		.spr_down
			ld	hl, (_py)
			ld	de, -(208 << FIXBITS)
			add	hl, de
			bit	7, h
			ret	nz			; py < 208 << 6
			ld	a, (_n_pant)
			cp	MAP_H - 1
			ret	nc
			inc	a
			ld	(_n_pant), a
			ld	hl, (_py)
			ld	de, -(192 << FIXBITS)
		.spr_set
			add	hl, de
			ld	(_py), hl
			call	_scroll_py_to_pry
			jp	_scroll_point_at_player
	#endasm
}

// Level start (prepare_scr's first frame), display off: the camera on the
// player, the window, the ring
void scroll_level_start (void) {
	#asm
			; cam_y = clamp (n_pant * 192 + pry - 16 - 88, 0, CAM_MAX)
			call	_scroll_py_to_pry
			ld	a, (_n_pant)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			ld	d, h
			ld	e, l
			add	hl, hl
			add	hl, de			; n_pant * 192
			ld	a, (_pry)
			ld	e, a
			ld	d, 0
			add	hl, de
			ld	de, -(16 + 88)
			add	hl, de
			bit	7, h
			jr	z, sls_pos
			ld	hl, 0
		.sls_pos
			ld	de, 1 + SCROLL_CAM_MAX
			push	hl
			or	a
			sbc	hl, de
			pop	hl
			jr	c, sls_ok
			ld	hl, 0 + SCROLL_CAM_MAX
		.sls_ok
			ld	(_cam_y), hl
			; cam_room = cam_y / 192
			ld	de, -192
			ld	b, 0
		.sls_div
			add	hl, de
			jr	nc, sls_dd
			inc	b
			jr	sls_div
		.sls_dd
			ld	a, b
			ld	(_cam_room), a
			xor	a
			ld	(_scroll_frozen), a
			call	_scroll_window_load
			jp	_scroll_nt_fill
	#endasm
}

// Player entered another room (prepare_scr's job when nothing is redrawn).
// C: it runs the game's hook.
void scroll_enter_room (void) {
	hotspots_create ();
	#ifdef ENABLE_COCOS
		// Enemy shots live in the player's room: move them to the new one
		// (on_pant is the room he left). Bullets keep their own room (broom).
		rds16 = (n_pant > on_pant) ? -(192 << FIXBITS) : (192 << FIXBITS);
		coco_it = COCOS_MAX; while (coco_it --) coco_y [coco_it] += rds16;
	#endif
	#include "my/on_entering_screen.h"
}

#endif
