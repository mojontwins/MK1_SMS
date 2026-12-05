// MK1_SMS - scroller, part 2 (MAP_SCROLL)
// Sections, the window of two rooms, the camera with its dead zone, the
// name table (ring of rows / ring of columns) and the player moving between
// rooms. Z80 assembly where it runs every frame; C for what runs on room or
// section changes. Model: engine/scroller_early.h. Design: docs/SCROLLER.md.

#ifdef MAP_SCROLL

#ifndef SCROLL_ZONE_TOP
	#define SCROLL_ZONE_TOP		64		// Dead zone (V): the camera doesn't move while the
#endif
#ifndef SCROLL_ZONE_BOTTOM
	#define SCROLL_ZONE_BOTTOM	104		// player's screen y is between these two
#endif
#ifndef SCROLL_ZONE_LEFT
	#define SCROLL_ZONE_LEFT	96		// Dead zone (H): same, screen x
#endif
#ifndef SCROLL_ZONE_RIGHT
	#define SCROLL_ZONE_RIGHT	144
#endif
#ifndef SCROLL_MAX_SPEED
	#define SCROLL_MAX_SPEED	3		// Pixels per frame the camera catches up at
#endif

unsigned char scroll_zone_lo, scroll_zone_hi;	// The section's dead zone
unsigned char sec_k0;					// scroll_section_start: the player's room in the section

// draw_scr / enems_load may be BANKED (in the code bank): the asm below calls
// them through these, so sccz80 makes the banked calls.
void scroll_draw_scr (void) { draw_scr (); }
void scroll_enems_load (void) { enems_load (); }

// Decode room sr_room into half sr_half of the window (tiles, behaviours,
// decorations, locks, tile_got): the map renderer, with the window as its
// buffers and n_pant = the room. 0xff (past the section): walls.
void scroll_room_decode (void) {
	#asm
			call	_scroll_point_at
			ld	a, (_sr_room)
			cp	$ff
			jr	z, srd_walls
			ld	hl, _n_pant
			ld	b, (hl)
			ld	(hl), a
			push	bc
			call	_scroll_draw_scr
			pop	bc
			ld	a, b
			ld	(_n_pant), a
			ret
		.srd_walls
			; past the section: walls, or empty (win_end) when the map goes on
			; below a vertical section (the player falls into the room below)
			ld	hl, (_map_buff)
			ld	de, (_map_attr)
			ld	b, 192
		.srd_w
			ld	(hl), 0
			inc	hl
			ld	a, (_win_end)
			ld	(de), a
			inc	de
			djnz	srd_w
	#endasm
}

// Enemies of room sr_room (index sr_k in the section) into its slot bank
// (sr_k & 1), after saving the room that leaves the bank (PERSISTENT_ENEMIES)
void scroll_enems_bank (void) {
	#asm
			ld	a, (_sr_k)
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
				cp	$ff
				jr	z, seb_nosave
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
			cp	$ff
			jr	z, seb_empty
			; enems_load with n_pant = room, into slots base .. base + 2
			ld	hl, _n_pant
			ld	b, (hl)
			ld	(hl), a
			push	bc
			ld	a, (_sr_k)
			ld	hl, _cam_k
			sub	(hl)
			ld	(_sr_half), a
			call	_scroll_point_at
			call	_scroll_enems_load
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

// Save both banks' enemies (PERSISTENT_ENEMIES) and empty them: before a
// section change or a level end
void scroll_enems_save (void) {
	sr_room = 0xff;
	sr_k = 0; scroll_enems_bank ();
	sr_k = 1; scroll_enems_bank ();
}

// cam_room / cam_room2 from cam_k
void scroll_cam_rooms (void) {
	cam_room = sec_first + cam_k * sec_step;
	cam_room2 = (cam_k + 1 < sec_len) ? cam_room + sec_step : 0xff;
}

// V: a section whose first room is on the top row of the map has a ceiling
// above it (walls). Above that room the row is its row 0 again instead, as
// horizontal sections and flick-screen rooms read it: a player who jumped
// above the top of the screen in a horizontal section and flicked into
// such a room hit the ceiling and was pushed out sideways.
void scroll_top_margin (void) {
	if (sec_axis == SCROLL_V && cam_room == sec_first && sec_first < c_map_w) {
		gpit = 16; while (gpit --) win_attr [gpit] = win_attr [16 + gpit];
	}
}

// The whole window for cam_k (section start)
void scroll_window_load (void) {
	// Around the window: 1 row above, 4 below. Walls, except where a
	// vertical section has a room above / below it in the map: empty, so the
	// player can jump up / fall into it (a flick, flickscreen_do_vertical).
	rda = (sec_axis == SCROLL_V && sec_first >= c_map_w) ? 0 : 8;
	win_end = (sec_axis == SCROLL_V && sec_last + c_map_w < c_map_size) ? 0 : 8;
	#asm
			ld	hl, _win_attr
			ld	b, 16
			ld	a, (_rda)
		.swl_top
			ld	(hl), a
			inc	hl
			djnz	swl_top
			ld	hl, _win_attr + 16 + 384
			ld	b, 64
			ld	a, (_win_end)
		.swl_bot
			ld	(hl), a
			inc	hl
			djnz	swl_bot
	#endasm
	scroll_cam_rooms ();
	scroll_win_d ();
	sr_room = cam_room; sr_half = 0; scroll_room_decode ();
	sr_room = cam_room2; sr_half = 1; scroll_room_decode ();
	scroll_top_margin ();

	en_bank_room [0] = en_bank_room [1] = 0xff;
	sr_room = cam_room; sr_k = cam_k; scroll_enems_bank ();
	sr_room = cam_room2; sr_k = cam_k + 1; scroll_enems_bank ();
	scroll_point_at_player ();
}

// The camera crossed into the window's second room: slide the window
void scroll_window_fwd (void) {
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
			ld	hl, _cam_k
			inc	(hl)
			call	_scroll_cam_rooms
			ld	a, (_cam_room2)
			ld	(_sr_room), a
			ld	a, 1
			ld	(_sr_half), a
			call	_scroll_room_decode
			ld	a, (_cam_k)
			inc	a
			ld	(_sr_k), a
			call	_scroll_enems_bank
			call	_scroll_win_d
			jp	_scroll_point_at_player
	#endasm
}

// ... into the room before the window's first
void scroll_window_back (void) {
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
			ld	hl, _cam_k
			dec	(hl)
			call	_scroll_cam_rooms
			ld	a, (_cam_room)
			ld	(_sr_room), a
			xor	a
			ld	(_sr_half), a
			call	_scroll_room_decode
			call	_scroll_top_margin
			ld	a, (_cam_k)
			ld	(_sr_k), a
			call	_scroll_enems_bank
			call	_scroll_win_d
			jp	_scroll_point_at_player
	#endasm
}

// V: build row sr_row and leave it for the next vblank
void scroll_row_send (void) {
	#asm
			ld	a, (_sec_axis)
			or	a
			jr	nz, srs_h
			call	_scroll_row_build
			ld	hl, (_sr_row)
			call	_scroll_row_vram	; DE = address
		.srs_send
			push	de			; nt_row_upload (vram, src, len): callee
			ld	hl, _row_buf
			push	hl
			ld	hl, 128
			push	hl
			call	_nt_row_upload
			ret
		.srs_h
			; H: sr_row is a metatile row (0..11) of the name table
			ld	a, (_sr_row)
			ld	(_sr_half), a
			call	_scroll_hrow_build
			ld	a, (_sr_row)
			rrca				; row * 128
			ld	e, 0
			rr	e
			and	$7f
			add	a, $38
			ld	d, a
			jr	srs_send
	#endasm
}

// H: build character column sr_row and leave it for the next vblank
void scroll_col_send (void) {
	#asm
			call	_scroll_col_build
			ld	hl, (_sr_row)
			call	_scroll_col_vram
			push	de			; nt_col_upload (vram, src, rows): callee
			ld	hl, _row_buf
			push	hl
			ld	hl, 24
			push	hl
			call	_nt_col_upload
	#endasm
}

// Scroll registers = cam (taken at the next vblank)
void scroll_set_regs (void) {
	#asm
			ld	hl, (_cam)
			ld	de, 0
			ld	a, (_sec_axis)
			or	a
			jr	nz, ssg_h
			ex	de, hl
		.ssg_h
			push	hl			; x
			push	de			; y
			call	_scroll
	#endasm
}

// pdx / pdy = the player's room offset
void scroll_pdy (void) {
	scroll_scr_room (n_pant);
	pdx = scr_dx; pdy = scr_dy;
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

// Name table from the window, display off: V every ring row, H every column
void scroll_nt_fill (void) {
	#asm
			ld	a, (_sec_axis)
			or	a
			jr	nz, snf_h
			ld	hl, (_cam)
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
			call	snf_out
			ld	hl, (_sr_row)
			inc	hl
			ld	(_sr_row), hl
			pop	bc
			djnz	snf_row
			jp	_scroll_set_regs

		.snf_h
			; ring_top = (cam + 8) >> 3: the first column not under the mask
			ld	hl, (_cam)
			ld	de, 8
			add	hl, de
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			ld	(_ring_top), hl
			xor	a
		.snf_hrow
			push	af
			ld	(_sr_half), a
			call	_scroll_hrow_build
			pop	af
			push	af
			rrca				; row * 128
			ld	e, 0
			rr	e
			and	$7f
			add	a, $38
			ld	d, a
			call	snf_out
			pop	af
			inc	a
			cp	12
			jr	c, snf_hrow
			jp	_scroll_set_regs

		.snf_out
			; row_buf -> VRAM at DE, 128 bytes. No interrupt between setting
			; the VDP address and the data: the frame interrupt reads the VDP
			; status, and with the display on it writes the VDP too.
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
			ret
	#endasm
}

// The camera, once a frame: dead zone, catch up, clamp; the window and the
// name table follow, and the scroll registers are set for the next vblank.
// mv along the axis; the window and the ring for each axis below.
void scroll_camera (void) {
	#asm
			; s = the screen position of the player along the axis:
			; V: pry - 16 + pdy, H: prx + pdx
			ld	a, (_sec_axis)
			or	a
			jr	nz, sc_hs
			ld	a, (_pry)
			ld	l, a
			ld	h, 0
			ld	de, -16
			add	hl, de
			ld	de, (_pdy)
			add	hl, de			; HL = s
			ld	a, (_scroll_frozen)
			or	a
			jp	nz, sc_frozen
			jp	sc_s
		.sc_hs
			ld	a, (_prx)
			ld	l, a
			ld	h, 0
			ld	de, (_pdx)
			add	hl, de
		.sc_s
			; Inside the dead zone: nothing
			ld	a, (_scroll_zone_lo)
			ld	e, a
			ld	d, 0
			or	a
			push	hl
			sbc	hl, de
			pop	hl
			bit	7, h
			jp	nz, sc_back_s
			push	hl
			or	a
			sbc	hl, de
			pop	hl
			jp	c, sc_back_s		; s < zone_lo
			ld	a, (_scroll_zone_hi)
			ld	e, a
			or	a
			sbc	hl, de			; s - zone_hi
			ret	c
			ret	z			; s <= zone_hi
			bit	7, h
			ret	nz
			; mv = min (s - zone_hi, MAX_SPEED)
			ld	a, h
			or	a
			jr	nz, sc_fmax
			ld	a, l
			cp	SCROLL_MAX_SPEED + 1
			jr	c, sc_fwd
		.sc_fmax
			ld	hl, SCROLL_MAX_SPEED
		.sc_fwd
			; new = min (cam + mv, cam_max)
			ld	de, (_cam)
			add	hl, de
			ld	de, (_cam_max)
			ex	de, hl
			or	a
			sbc	hl, de			; cam_max - new
			jr	nc, sc_fok
			ld	de, (_cam_max)
		.sc_fok
			ex	de, hl			; HL = new
			ld	de, (_cam)
			or	a
			sbc	hl, de
			ret	z			; at the end already
			add	hl, de
			ld	(_cam), hl
			call	_scroll_win_d
			; Window: win_d0 <= -room size -> the camera is in the second room
			ld	hl, (_win_d0)
			ld	de, 192
			ld	a, (_sec_axis)
			or	a
			jr	z, sc_fw1
			ld	de, 256
		.sc_fw1
			add	hl, de
			bit	7, h
			jr	nz, sc_wfwd
			ld	a, h
			or	l
			jr	nz, sc_fring
		.sc_wfwd
			call	_scroll_window_fwd
		.sc_fring
			call	_scroll_pdy
			ld	a, (_sec_axis)
			or	a
			jr	nz, sc_fring_h
			; V ring: (cam + 191) >> 4 >= ring_top + 14 -> a row in at the bottom
			ld	hl, (_cam)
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
			jp	c, sc_regs
			add	hl, de
			ld	(_sr_row), hl
			ld	hl, (_ring_top)
			inc	hl
			ld	(_ring_top), hl
			call	_scroll_row_send
			jp	sc_regs
		.sc_fring_h
			; H: (cam + 255) >> 3 > ring_top + 31 -> a column in at the right
			ld	hl, (_cam)
			ld	de, 255
			add	hl, de
			call	sc_shr3
			ex	de, hl
			ld	hl, (_ring_top)
			ld	bc, 31
			add	hl, bc
			ex	de, hl			; HL = needed, DE = ring_top + 31
			or	a
			sbc	hl, de
			jp	c, sc_regs
			jp	z, sc_regs
			add	hl, de
			ld	(_sr_row), hl
			ld	hl, (_ring_top)
			inc	hl
			ld	(_ring_top), hl
			call	_scroll_col_send
			jp	sc_regs

		.sc_back_s
			; mv = max (s - zone_lo, -MAX_SPEED) < 0
			or	a
			sbc	hl, de
			ld	de, SCROLL_MAX_SPEED
			push	hl
			add	hl, de
			bit	7, h
			pop	hl
			jr	z, sc_bok
			ld	hl, -SCROLL_MAX_SPEED
		.sc_bok
			; new = max (cam + mv, 0)
			ld	de, (_cam)
			add	hl, de
			jr	c, sc_bset		; no borrow: still >= 0
			ld	hl, 0
		.sc_bset
			ld	a, h
			or	l
			jr	nz, sc_bmove
			ld	a, d
			or	e
			ret	z			; at the start already
		.sc_bmove
			ld	(_cam), hl
			call	_scroll_win_d
			; Window: win_d0 > 0 -> the camera is in the room before the window
			ld	hl, (_win_d0)
			bit	7, h
			jr	nz, sc_bring
			ld	a, h
			or	l
			jr	z, sc_bring
			call	_scroll_window_back
		.sc_bring
			call	_scroll_pdy
			ld	a, (_sec_axis)
			or	a
			jr	nz, sc_bring_h
			; V ring: cam >> 4 < ring_top -> a row in at the top
			ld	hl, (_cam)
			call	sc_shr4
			ld	de, (_ring_top)
			or	a
			sbc	hl, de
			jp	nc, sc_regs
			dec	de
			ld	(_ring_top), de
			ld	(_sr_row), de
			call	_scroll_row_send
			jp	sc_regs
		.sc_bring_h
			; H: (cam + 8) >> 3 < ring_top -> a column in at the left
			ld	hl, (_cam)
			ld	de, 8
			add	hl, de
			call	sc_shr3
			ld	de, (_ring_top)
			or	a
			sbc	hl, de
			jp	nc, sc_regs
			dec	de
			ld	(_ring_top), de
			ld	(_sr_row), de
			call	_scroll_col_send
		.sc_regs
			jp	_scroll_set_regs

		.sc_frozen
			; V, text bar on screen: the camera stays, and the player stays
			; on screen (8 <= sy <= 168)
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
		.sc_shr3
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			ret
	#endasm
}

// The player crossed into the next / previous room of the section along its
// axis: no redraw, n_pant and py change (V; H: scroll_player_hwrap). Leaving
// the section (past its ends, or across its axis) is a screen flip
// (flickscreen_do_*, only there): prepare_scr sees the room is in another
// section and starts it.
void scroll_player_room (void) {
	if (sec_axis == SCROLL_V) {
		if (py < (16 << FIXBITS) && n_pant != sec_first) {
			n_pant -= sec_step; py += 192 << FIXBITS;
			scroll_py_to_pry (); scroll_point_at_player ();
		} else if (py >= (208 << FIXBITS) && n_pant != sec_last) {
			n_pant += sec_step; py -= 192 << FIXBITS;
			scroll_py_to_pry (); scroll_point_at_player ();
		} else if ((n_pant == sec_first && pry < 96) || (n_pant == sec_last && pry >= 96)) {
			flickscreen_do_vertical ();
		}
		if (on_pant == n_pant) flickscreen_do_horizontal ();
	} else {
		if ((n_pant == sec_first && prx < 128) || (n_pant == sec_last && prx >= 128)) {
			flickscreen_do_horizontal ();
		}
		if (on_pant == n_pant) flickscreen_do_vertical ();
	}
}

// H: the player went past x 0 or 255 into the section's previous / next
// room: n_pant and px change at once (player_move, right after moving)
void scroll_player_hwrap (void) {
	if (px < 0) {
		if (n_pant != sec_first) {
			-- n_pant; px += 256 << FIXBITS;
			player_to_pixels (); scroll_point_at_player ();
		}
	} else if (px >= (256 << FIXBITS)) {
		if (n_pant != sec_last) {
			++ n_pant; px -= 256 << FIXBITS;
			player_to_pixels (); scroll_point_at_player ();
		}
	}
}

// Room n_pant's section into sec_*
void scroll_section_of (void) {
	#ifdef MAP_SCROLL_SECTIONS
		sec_id = c_sec_room [n_pant];
		gp_gen = (unsigned char *) c_sec_info + sec_id + sec_id + sec_id;
		sec_first = gp_gen [0];
		sec_len = gp_gen [1];
		sec_axis = gp_gen [2];
		sec_step = sec_axis ? 1 : c_map_w;
	#else
		sec_id = 0; sec_first = 0; sec_len = MAP_H; sec_axis = SCROLL_V; sec_step = 1;
	#endif
	sec_last = sec_first + (sec_len - 1) * sec_step;
}

// Section start (level start, or the player went into another section),
// display off: the section, the camera on the player, the window, the name
// table
void scroll_section_start (void) {
	#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
		io_room = 0xfe;		// interactives_paint looks the other room up again
	#endif
	scroll_section_of ();
	player_to_pixels ();
	// k = n_pant's index in the section; the camera centred on the player,
	// clamped to the section
	sec_k0 = 0; rda = sec_first; while (rda != n_pant) { rda += sec_step; ++ sec_k0; }
	if (sec_axis == SCROLL_V) {
		cam_max = (sec_len - 1) * 192;
		rds16 = sec_k0 * 192 + pry - 16 - 88;
		scroll_zone_lo = SCROLL_ZONE_TOP; scroll_zone_hi = SCROLL_ZONE_BOTTOM;
	} else {
		cam_max = (sec_len - 1) << 8;
		rds16 = (sec_k0 << 8) + prx - 120;
		scroll_zone_lo = SCROLL_ZONE_LEFT; scroll_zone_hi = SCROLL_ZONE_RIGHT;
	}
	if (rds16 < 0) rds16 = 0;
	if (rds16 > (signed int) cam_max) rds16 = cam_max;
	cam = rds16;
	cam_k = sec_axis ? (cam >> 8) : (cam / 192);
	scroll_frozen = 0;
	hal_left_mask (sec_axis);
	scroll_window_load ();
	scroll_nt_fill ();
}

// The lists of things animated in the player's room (propellers, shines),
// from its tiles in the window: the map detectors' part that the room decode
// leaves out (map_renderer_complex.h)
void scroll_room_lists (void) {
	#if defined (ENABLE_PROPELLERS) || defined (ENABLE_SHINES)
		#ifdef ENABLE_PROPELLERS
			prp_idx = 0;
		#endif
		#ifdef ENABLE_SHINES
			max_shines = 0; shine_active_ct = 0;
		#endif
		for (rdm = 0; rdm < 192; ++ rdm) {
			rdt = map_buff [rdm];
			#ifdef ENABLE_PROPELLERS
				if (rdt == PROPELLER_TILE && propellers_on) propellers_add ();
			#endif
			#ifdef ENABLE_SHINES
				if (rdt == SHINING_TILE) shines_add ();
			#endif
		}
	#endif
}

// Player entered another room of the section (prepare_scr's job when nothing
// is redrawn). C: it runs the game's hook.
void scroll_enter_room (void) {
	hotspots_create ();
	scroll_room_lists ();
	#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
		interactives_create ();
		interactives_interact_with = 0xff;
	#endif
	#ifdef ENABLE_COCOS
		// Enemy shots live in the player's room: move them to the new one
		// (on_pant is the room he left). Bullets keep their own room (broom).
		if (sec_axis == SCROLL_V) {
			rds16 = (n_pant > on_pant) ? -(192 << FIXBITS) : (192 << FIXBITS);
			coco_it = COCOS_MAX; while (coco_it --) coco_y [coco_it] += rds16;
		} else {
			rds16 = (n_pant > on_pant) ? -(256 << FIXBITS) : (256 << FIXBITS);
			coco_it = COCOS_MAX; while (coco_it --) coco_x [coco_it] += rds16;
		}
	#endif
	#include "my/on_entering_screen.h"
}

#endif
