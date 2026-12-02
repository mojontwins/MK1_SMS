// MK1_SMS - vertical scroller, part 1 (MAP_SCROLL_VERTICAL)
// Variables and the routines the rest of the engine calls early: sprite Y on
// screen, pointers into the window, the row builder, map_set. Z80 assembly.
// Part 2 (camera, window, rooms) is engine/scroller.h. Design: docs/SCROLLER.md
//
//  * The map is one room wide (16 metatiles = 256 px) and MAP_H rooms tall.
//    Every object keeps room-local coordinates (the engine's: y with the
//    16 px offset) and a room: the player's is n_pant.
//  * The camera is cam_y, world pixels. The rooms on screen are cam_room and
//    cam_room + 1: the window, decoded back to back in win_map / win_attr.
//  * The name table is a ring of 14 metatile rows: world row R lives in
//    character rows (R % 14) * 2 and + 1, so the vertical scroll is cam_y % 224.

#ifdef MAP_SCROLL_VERTICAL

unsigned int cam_y;                     // World pixel at the top of the screen
unsigned char cam_room;                 // cam_y / 192: the top room of the window
unsigned int ring_top;                  // First world metatile row in the name table ring
unsigned char scroll_frozen;            // Camera stopped (text bar on screen)
signed int pdy;                         // Player's room: world y of its top - cam_y
signed int scr_dy;                      // Same, for whatever is being drawn now
unsigned char scr_vis;                  // scr_y (): on screen?
unsigned char row_buf [128];            // A metatile row: 2 character rows of 32 name-table words
unsigned char en_far;                   // Current enemy is not in the player's room: 1 = the
                                        // player is out of its 8-bit reach (pry 0 or 255),
                                        // 2 = pry / py are where the player is, seen from its room
unsigned char en_room;                  // Current enemy's room
signed int en_dy;                       // Current enemy's room, as pdy
unsigned char en_bank_room [2];         // Room loaded in enemy slots 0-2 (even) / 3-5 (odd)
unsigned char sv_pry;                   // Player's real pry / py while a far enemy runs
signed int sv_py;
signed int win_dy0;                     // Top room of the window: world y of its top - cam_y
unsigned char *p_attr;                  // map_attr of the player's room
unsigned char sr_half;                  // Parameters of the routines below
unsigned char sr_room;
unsigned int sr_row;
unsigned char ctx_room;                 // scroll_room_ctx (): the room to work in
unsigned char ctx_pant;                 // and the player's, to go back to
unsigned char ctx_on;                   // working in ctx_room now
signed int coco_yi;                     // A coco's y in the player's room (may be < 0 or > 255)
signed int coco_dy;                     // cocos_shoot_aimed (): shooter's room, as pdy - pdy
                                        // (0 = the player's room)

void scroll_row_send (void);			// engine/scroller.h

// Room r top, relative to the camera (r in the window)
#define room_dy(r)				((r) == cam_room ? win_dy0 : win_dy0 + 192)

// Room r is one of the two decoded in the window
#define ROOM_IN_WINDOW(r)		((unsigned char) ((r) - cam_room) < 2 && (r) < c_map_size)

// win_dy0 = cam_room * 192 - cam_y. Whenever the camera moves.
void scroll_win_dy (void) {
	#asm
			ld	a, (_cam_room)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 64
			ld	d, h
			ld	e, l
			add	hl, hl			; * 128
			add	hl, de			; * 192
			ld	de, (_cam_y)
			or	a
			sbc	hl, de
			ld	(_win_dy0), hl
	#endasm
}

// map_attr / map_buff / brk_buff -> half sr_half of the window (0 top, 1 bottom)
void scroll_point_at (void) {
	#asm
			ld	a, (_sr_half)
			or	a
			ld	de, 0
			jr	z, spa_top
			ld	de, 192
		.spa_top
			ld	hl, _win_attr + 16
			add	hl, de
			ld	(_map_attr), hl
			ld	hl, _win_map
			add	hl, de
			ld	(_map_buff), hl
	#endasm
	#if defined (ENABLE_BREAKABLE) && !defined (BREAKABLES_SOFT)
		#asm
				ld	hl, _win_brk
				add	hl, de
				ld	(_brk_buff), hl
		#endasm
	#endif
}

// Pointers and pdy for the player's room
void scroll_point_at_player (void) {
	#asm
			ld	a, (_cam_room)
			ld	b, a
			ld	a, (_n_pant)
			sub	b
			ld	(_sr_half), a		; 0 or 1
			call	_scroll_point_at
			ld	hl, (_map_attr)
			ld	(_p_attr), hl
			ld	hl, (_win_dy0)
			ld	a, (_sr_half)
			or	a
			jr	z, sapp_top
			ld	de, 192
			add	hl, de
		.sapp_top
			ld	(_pdy), hl
	#endasm
}

// Work in room ctx_room of the window instead of the player's room: map_attr,
// map_buff, brk_buff, n_pant (map_set, tile_got) and scr_dy point at it, so
// the engine's map code (collisions, breakable_break, map_set) works there.
// scroll_room_back () goes back to the player's room. Bullets and breakable
// animations in the other room use it.
void scroll_room_ctx (void) {
	ctx_pant = n_pant;
	sr_half = ctx_room - cam_room;
	scroll_point_at ();
	n_pant = ctx_room;
	scr_dy = room_dy (ctx_room);
	ctx_on = 1;
}

void scroll_room_back (void) {
	n_pant = ctx_pant;
	scroll_point_at_player ();
	ctx_on = 0;
}

// Screen Y for a sprite at room-local y, in the room whose offset is scr_dy.
// scr_vis = on screen (-16 <= Y < 192). L = y in, HL = Y out.
unsigned char scr_y (unsigned char y) __z88dk_fastcall {
	#asm
			ld	h, 0
		.scry_int
			ld	de, (_scr_dy)
			add	hl, de
			ld	de, SPRITE_ADJUST
			add	hl, de			; HL = t
			push	hl
			ld	de, 16
			add	hl, de			; t + 16 in 0..207 <=> on screen
			ld	a, h
			or	a
			ld	a, 0			; (not xor a: A = H would say "visible")
			jr	nz, scry_out
			ld	a, l
			cp	208
			ld	a, 0
			jr	nc, scry_out
			inc	a
		.scry_out
			ld	(_scr_vis), a
			pop	hl
	#endasm
}

// scr_y () for an int y (an enemy shot can be above or below the 8-bit
// range of the player's room). HL = y in, HL = Y out, scr_vis.
unsigned char scr_yi (signed int y) __z88dk_fastcall {
	#asm
			jp	scry_int
	#endasm
}

// DE = name-table address of world metatile row HL: $3800 + (HL % 14) * 128
void scroll_row_vram (void) {
	#asm
			ld	de, -14
		.srv_mod
			ld	a, h
			or	a
			jr	nz, srv_sub
			ld	a, l
			cp	14
			jr	c, srv_ok
		.srv_sub
			add	hl, de
			jr	srv_mod
		.srv_ok
			rrca				; slot * 128 = slot << 7
			ld	e, 0
			rr	e			; E = (slot & 1) << 7
			and	$7f
			add	a, $38
			ld	d, a
	#endasm
}

// Name-table words of world metatile row sr_row (from the window) into
// row_buf: TL TR of each metatile in the first 64 bytes, BL BR in the next 64.
// ~3,000 cycles; it runs on the frames the camera crosses a row.
void scroll_row_build (void) {
	#asm
			ld	a, (_cam_room)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl			; * 4
			ld	d, h
			ld	e, l
			add	hl, hl			; * 8
			add	hl, de			; * 12: first row of the window
			ex	de, hl
			ld	hl, (_sr_row)
			or	a
			sbc	hl, de			; row in the window
			jr	c, srb_empty
			ld	a, h
			or	a
			jr	nz, srb_empty
			ld	a, l
			cp	24
			jr	nc, srb_empty
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 16
			ld	de, _win_map
			add	hl, de
			ld	de, _row_buf
			ld	b, 16
		.srb_loop
			push	bc
			ld	a, (hl)			; metatile
			inc	hl
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			ld	bc, (_c_ts_tmaps)
			add	hl, bc
			ld	bc, 4
			ldir				; TL TR -> first character row
			push	de
			ex	de, hl
			ld	bc, 60
			add	hl, bc			; same column, second character row
			ex	de, hl
			ld	bc, 4
			ldir				; BL BR
			pop	de
			pop	hl
			pop	bc
			djnz	srb_loop
			ret
		.srb_empty
			; Beyond the map: tile 0
			ld	hl, _row_buf
			ld	de, _row_buf + 1
			ld	bc, 127
			ld	(hl), 0
			ldir
	#endasm
}

// map_set for the window: metatile (_x, _y) of the player's room := _t.
// Buffers, and the name table if that row is in the ring. Destroys _x, _y.
void map_set (void) {
	#asm
			ld	a, (__y)
			add	a, a
			add	a, a
			add	a, a
			add	a, a
			ld	hl, __x
			or	(hl)
			ld	e, a
			ld	d, 0			; DE = COORDS (_x, _y)
			ld	hl, (_map_buff)
			add	hl, de
			ld	a, (__t)
			ld	(hl), a
			ld	c, a
			ld	b, 0
			ld	hl, (_c_behs)
			add	hl, bc
			ld	a, (hl)			; c_behs [_t]
			ld	hl, (_map_attr)
			add	hl, de
			ld	(hl), a

			; World row: n_pant * 12 + _y
			ld	a, (_n_pant)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			ld	d, h
			ld	e, l
			add	hl, hl
			add	hl, de
			ld	a, (__y)
			ld	e, a
			ld	d, 0
			add	hl, de			; HL = row
			push	hl
			ld	de, (_ring_top)
			or	a
			sbc	hl, de			; row - ring_top: 0..13 = in the ring
			jr	c, ms_out
			ld	a, h
			or	a
			jr	nz, ms_out
			ld	a, l
			cp	14
			jr	nc, ms_out
			pop	hl
			call	_scroll_row_vram	; DE = the row in the name table
			; _x = _x * 2; _y = character row = (DE - $3800) >> 6
			ld	hl, __x
			sla	(hl)
			ld	a, d
			sub	$38
			ld	h, a
			ld	l, e
			add	hl, hl
			add	hl, hl
			ld	a, h
			ld	(__y), a
			jp	_update_list_tile
		.ms_out
			pop	hl
	#endasm
}

// Room decode, for the map renderer (map_renderer_complex.h) when the
// scroller fills the window. scroll_unrle: screen n_pant of the current map
// into map_buff (from its data bank): RLE44, or a plain copy for
// MAP_FORMAT_RAW_CHRROM.
void scroll_unrle (void) {
	#asm
			ld	a, (_c_map_chr_rom_bank)
			ld	l, a
			call	_bankswitch
			ld	a, (_n_pant)
			ld	l, a
			ld	h, 0
			add	hl, hl
			ld	de, (_c_map)
			add	hl, de
			ld	a, (hl)
			inc	hl
			ld	h, (hl)
			ld	l, a			; HL = the screen in the bank
			ld	de, (_map_buff)
	#endasm
	#ifdef MAP_FORMAT_RAW_CHRROM
		#asm
				; Unpacked (rawmapchrrom): copy the 192 tiles
				ld	bc, 192
				ldir
		#endasm
	#else
		#asm
				ld	c, 192
			.su_loop
				ld	a, (hl)
				inc	hl
				push	hl
				ld	h, a
				and	15
				ld	l, a			; L = tile
				ld	a, h
				rrca
				rrca
				rrca
				rrca
				and	15
				inc	a
				ld	b, a			; B = run
			.su_put
				ld	a, l
				ld	(de), a
				inc	de
				dec	c
				jr	z, su_done
				djnz	su_put
				pop	hl
				jr	su_loop
			.su_done
				pop	hl
		#endasm
	#endif
}

// scroll_blit: the tile_got bits of room n_pant (rescued hostages -> 0, broken
// walls -> BREAKABLE_ERASE), then map_attr from the behaviours, and the
// breakable lives.
void scroll_blit (void) {
	#if defined (ENABLE_TILE_GET) && defined (PERSISTENT_TILE_GET)
		#asm
				ld	a, (_n_pant)
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ld	d, h
				ld	e, l
				add	hl, hl
				add	hl, de			; * 24
				ld	de, _tg_all
				add	hl, de
				ld	de, (_map_buff)
				ld	b, 24
			.sb1
				ld	a, (hl)
				inc	hl
				or	a
				jr	z, sb1_next
				push	hl
				push	bc
				push	de
				ld	c, a
				ld	b, 8
			.sb1_bit
				rr	c
				jr	nc, sb1_no
				ld	a, (de)
				ld	hl, (_c_behs)
				add	a, l
				ld	l, a
				adc	a, h
				sub	l
				ld	h, a
				ld	a, (hl)
		#endasm
	#ifdef PERSISTENT_BREAKABLE
		#asm
				and	16
				jr	z, sb1_zero
				ld	a, BREAKABLE_ERASE
			.sb1_zero
		#endasm
	#else
		#asm
				xor	a
		#endasm
	#endif
	#asm
			ld	(de), a
		.sb1_no
			inc	de
			djnz	sb1_bit
			pop	de
			pop	bc
			pop	hl
		.sb1_next
			ld	a, e
			add	a, 8
			ld	e, a
			jr	nc, sb1_nc
			inc	d
		.sb1_nc
			djnz	sb1
	#endasm
	#endif
	#asm
			; map_attr [i] = c_behs [map_buff [i]]
			ld	de, (_map_buff)
			ld	hl, (_map_attr)
			ld	b, 192
		.sb2
			ld	a, (de)
			inc	de
			push	hl
			ld	hl, (_c_behs)
			add	a, l
			ld	l, a
			adc	a, h
			sub	l
			ld	h, a
			ld	a, (hl)
			pop	hl
			ld	(hl), a
			inc	hl
			djnz	sb2
	#endasm
	#if defined (ENABLE_BREAKABLE) && !defined (BREAKABLES_SOFT)
		#asm
				ld	hl, (_brk_buff)
				ld	b, 192
			.sb3
				ld	(hl), 1
				inc	hl
				djnz	sb3
		#endasm
	#endif
}

#else

#define scr_y(y)				((y) + SPRITE_ADJUST)
#define scr_vis					1

#endif
