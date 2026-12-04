// MK1_SMS - scroller, part 1 (MAP_SCROLL)
// Variables and the routines the rest of the engine calls early: sprite
// positions on screen, pointers into the window, the row / column builders,
// map_set. Z80 assembly. Part 2 (camera, window, sections) is
// engine/scroller.h. Design: docs/SCROLLER.md
//
//  * The map is split in sections (sections.txt -> assets/sections.h): a
//    straight run of rooms, a row (horizontal) or a column (vertical). Inside
//    a section the camera scrolls; going into another section is a screen
//    flip. A room on its own is a vertical section of one room.
//    MAP_SCROLL_VERTICAL without sections: the whole map (one room wide) is
//    one vertical section.
//  * Every object keeps room-local coordinates (the engine's: y with the
//    16 px offset) and a room: the player's is n_pant.
//  * The camera is cam, in pixels along the axis from the section's first
//    room. The rooms on screen are the window: cam_room (index cam_k in the
//    section) and cam_room2 (the next one; 0xff past the end), decoded back
//    to back in win_map / win_attr.
//  * Vertical: the name table is a ring of 14 metatile rows; world row R
//    lives in character rows (R % 14) * 2 and + 1; the vertical scroll is
//    cam % 224. Horizontal: the 32 name-table columns hold world character
//    columns ring_top .. ring_top + 31 (column w at w % 32); the leftmost
//    8 px are masked; rows are fixed.

#ifdef MAP_SCROLL

#define SCROLL_V				0
#define SCROLL_H				1

unsigned char sec_axis;                 // SCROLL_V / SCROLL_H
unsigned char sec_id;                   // Current section (0xff: none yet)
unsigned char sec_first;                // Its first room, its length in rooms, and
unsigned char sec_len;                  // the step from a room to the next one
unsigned char sec_step;                 // (1, or the map width)
unsigned char sec_last;                 // Its last room
#ifdef MAP_SCROLL_SECTIONS
	const unsigned char *c_sec_room;    // This level: section of each room
	const unsigned char *c_sec_info;    // and first room, length, axis of each section
#endif
unsigned int cam;                       // Camera: pixel along the axis, from the section's start
unsigned int cam_max;                   // (sec_len - 1) * room size
unsigned char cam_k;                    // Index in the section of the window's first room
unsigned char cam_room;                 // The window's first room (map room)
unsigned char cam_room2;                // The window's second room, 0xff past the section
unsigned int ring_top;                  // V: first world metatile row in the name-table ring
                                        // H: first world character column in the name table
unsigned char scroll_frozen;            // Camera stopped (text bar on screen)
signed int pdx, pdy;                    // Player's room: its top-left - the camera, on screen
signed int scr_dx, scr_dy;              // Same, for whatever is being drawn now
unsigned char scr_vis;                  // scr_y (): on screen?
unsigned char row_buf [128];            // V: a metatile row (2 character rows of 32 words)
                                        // H: a name-table row, or a character column (24 words)
unsigned char en_far;                   // Current enemy is not in the player's room: 1 = the
                                        // player is out of its 8-bit reach (0 or 255 on the
                                        // axis), 2 = the player is where he is, seen from its room
unsigned char en_room;                  // Current enemy's room
signed int en_dx, en_dy;                // Current enemy's room, as pdx / pdy
unsigned char en_bank_room [2];         // Room loaded in enemy slots 0-2 / 3-5 (0xff: none)
unsigned char sv_prx, sv_pry;           // Player's real position while a far enemy runs
signed int sv_px, sv_py;
signed int win_d0;                      // Window's first room: its start - cam, on screen
unsigned char *p_attr;                  // map_attr of the player's room
unsigned char *p_seam;                  // H: map_attr of the room right of the player's, if
                                        // it is in the window (0: walls). attr_at, cx = 16
unsigned char win_end;                  // Behaviour past the section's end: 8 walls, 0 empty
unsigned char sr_half;                  // Parameters of the routines below
unsigned char sr_room;
unsigned char sr_k;
unsigned int sr_row;                    // V: world metatile row. H: world character column
unsigned char sb_half;                  // Builders: 0 / 2, left / right word of a metatile
unsigned int rdu16;                     // Scratch
unsigned char ctx_room;                 // scroll_room_ctx (): the room to work in
unsigned char ctx_pant;                 // and the player's, to go back to
unsigned char ctx_on;                   // working in ctx_room now
signed int coco_yi, coco_xi;            // A coco's position in the player's room (may be out of 0..255)
signed int cs_dy, cs_dx;            // Shooter's room, as pdx / pdy - the player's

void scroll_row_send (void);			// engine/scroller.h
void scroll_player_hwrap (void);		// engine/scroller.h

// Room size along the axis
#define SCROLL_EXT				(sec_axis ? 256 : 192)

// Room r (in the window) start, relative to the camera
#define room_d(r)				((r) == cam_room ? win_d0 : win_d0 + SCROLL_EXT)

// Room r is one of the two decoded in the window
#define ROOM_IN_WINDOW(r)		((r) == cam_room || ((r) == cam_room2 && (r) != 0xff))

// Room r is in the current section
#ifdef MAP_SCROLL_SECTIONS
	#define ROOM_IN_SECTION(r)	(c_sec_room [r] == sec_id)
#else
	#define ROOM_IN_SECTION(r)	((r) < MAP_SIZE)
#endif

// win_d0 = cam_k * room size - cam. Whenever the camera moves.
void scroll_win_d (void) {
	#asm
			ld	a, (_cam_k)
			ld	h, a
			ld	l, 0
			ld	a, (_sec_axis)
			or	a
			jr	nz, swd_h			; H: * 256
			ld	l, h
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
		.swd_h
			ld	de, (_cam)
			or	a
			sbc	hl, de
			ld	(_win_d0), hl
	#endasm
}

// map_attr / map_buff / brk_buff -> half sr_half of the window (0 first, 1 second)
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

// HL = d (the offset of a room) -> scr_dx or scr_dy, the other one 0
void scroll_scr_d (void) {
	#asm
			ld	de, 0
			ld	a, (_sec_axis)
			or	a
			jr	nz, ssd_h
			ld	(_scr_dy), hl
			ld	(_scr_dx), de
			ret
		.ssd_h
			ld	(_scr_dx), hl
			ld	(_scr_dy), de
	#endasm
}

// scr_dx / scr_dy for room A (in the window)
void scroll_scr_room (unsigned char r) __z88dk_fastcall {
	#asm
			ld	a, (_cam_room)
			cp	l
			ld	hl, (_win_d0)
			jr	z, ssr_first
			ld	de, 192
			ld	a, (_sec_axis)
			or	a
			jr	z, ssr_v
			ld	de, 256
		.ssr_v
			add	hl, de
		.ssr_first
			call	_scroll_scr_d		; (call: sccz80 keeps the parameter on the stack)
	#endasm
}

// Pointers and pdx / pdy for the player's room
void scroll_point_at_player (void) {
	#asm
			ld	a, (_cam_room)
			ld	b, a
			ld	a, (_n_pant)
			cp	b
			ld	a, 0
			jr	z, sapp_h
			inc	a
		.sapp_h
			ld	(_sr_half), a
			call	_scroll_point_at
			ld	hl, (_map_attr)
			ld	(_p_attr), hl
			; Seam (H): the room right of the player, if it is the second of the window
			ld	hl, 0
			ld	a, (_sr_half)
			or	a
			jr	nz, sapp_seam
			ld	a, (_cam_room2)
			inc	a
			jr	z, sapp_seam
			ld	hl, _win_attr + 16 + 192
		.sapp_seam
			ld	(_p_seam), hl
			; pdx / pdy
			ld	a, (_n_pant)
			ld	l, a
			call	_scroll_scr_room
			ld	hl, (_scr_dx)
			ld	(_pdx), hl
			ld	hl, (_scr_dy)
			ld	(_pdy), hl
	#endasm
}

// Work in room ctx_room of the window instead of the player's room: map_attr,
// map_buff, brk_buff, n_pant (map_set, tile_got) and scr_dx / scr_dy point at
// it, so the engine's map code (collisions, breakable_break, map_set) works
// there. scroll_room_back () goes back to the player's room. Bullets and
// breakable animations in the other room use it.
void scroll_room_ctx (void) {
	ctx_pant = n_pant;
	sr_half = (ctx_room == cam_room) ? 0 : 1;
	scroll_point_at ();
	n_pant = ctx_room;
	scroll_scr_room (ctx_room);
	ctx_on = 1;
}

void scroll_room_back (void) {
	n_pant = ctx_pant;
	scroll_point_at_player ();
	scr_dx = pdx; scr_dy = pdy;
	ctx_on = 0;
}

// Screen Y for a sprite at room-local y, in the room whose offset is scr_dy.
// scr_vis = on screen (-16 <= Y < 192). L = y in, HL = Y out. Also sets the
// HAL's sprite X offset (hal_spr_dx) to scr_dx, so the sprites drawn next for
// this object go to the right X: everything in the world is drawn through here.
unsigned char scr_y (unsigned char y) __z88dk_fastcall {
	#asm
			ld	h, 0
		.scry_int
			ld	de, (_scr_dx)
			ld	(_hal_spr_dx), de
			ld	de, (_scr_dy)
			add	hl, de
			ld	de, SPRITE_ADJUST + 16
			add	hl, de			; HL = t + 16: 0..207 <=> on screen
			ld	a, h
			or	a
			jr	nz, scry_no
			ld	a, l
			cp	208
			jr	nc, scry_no
			ld	a, 1
		.scry_out
			ld	(_scr_vis), a
			ld	a, l
			sub	16			; L = t (the caller takes the low byte)
			ld	l, a
			jr	scry_end
		.scry_no
			xor	a
			jr	scry_out
		.scry_end
	#endasm
}

// scr_y () for an int y (an enemy shot can be above or below the 8-bit
// range of the player's room). HL = y in, HL = Y out, scr_vis.
unsigned char scr_yi (signed int y) __z88dk_fastcall {
	#asm
			jp	scry_int
	#endasm
}

// DE = name-table address of world metatile row HL (V): $3800 + (HL % 14) * 128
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

// HL = metatile A's 8 name-table bytes (TL TR BL BR words)
void scroll_tmap (void) {
	#asm
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			ld	bc, (_c_ts_tmaps)
			add	hl, bc
	#endasm
}

// V: name-table words of world metatile row sr_row (from the window) into
// row_buf: TL TR of each metatile in the first 64 bytes, BL BR in the next 64.
// ~3,000 cycles; it runs on the frames the camera crosses a row.
void scroll_row_build (void) {
	#asm
			ld	a, (_cam_k)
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
			cp	12
			jr	c, srb_ok
			ld	a, (_cam_room2)		; second room: only if there is one
			inc	a
			jr	z, srb_empty
		.srb_ok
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
			call	_scroll_tmap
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
			; Beyond the section: tile 0
			ld	hl, _row_buf
			ld	de, _row_buf + 1
			ld	bc, 127
			ld	(hl), 0
			ldir
	#endasm
}

// H: HL = section-local world character column -> HL = its metatile in the
// window (win_map offset of row 0), A = half (0 left, 2 right word); carry =
// not in the window
void scroll_col_cell (void) {
	#asm
			ld	a, l
			and	1
			add	a, a
			ld	c, a			; C = 0 / 2: left / right half of the metatile
			srl	h
			rr	l			; HL = metatile column
			ld	a, l
			and	15
			ld	b, a			; B = column in its room
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l
			srl	h
			rr	l			; HL = room index in the section
			ld	a, h
			or	a
			scf
			ret	nz
			ld	a, (_cam_k)
			ld	h, a
			ld	a, l
			sub	h			; 0 / 1: the window
			ret	c
			cp	2
			ccf
			ret	c
			or	a
			jr	z, scc_first
			ld	a, (_cam_room2)
			inc	a
			scf
			ret	z
			ld	a, 192
		.scc_first
			add	a, b
			ld	l, a
			ld	h, 0
			ld	de, _win_map
			add	hl, de
			ld	a, c
			or	a			; NC
	#endasm
}

unsigned int sb_base;					// scroll_col_build: c_ts_tmaps + half
// H: character column sr_row (section-local) into row_buf, 24 words.
// Unrolled: 12 metatile rows, the tile map pointer (c_ts_tmaps + half) in BC.
void scroll_col_build (void) {
	#asm
			ld	hl, (_sr_row)
			call	_scroll_col_cell
			jp	c, scb_empty
			ld	(_sb_half), a
			ld	c, a
			ld	b, 0
			push	hl
			ld	hl, (_c_ts_tmaps)
			add	hl, bc
			ld	(_sb_base), hl
			ld	b, h
			ld	c, l			; BC = c_ts_tmaps + half
			pop	hl
			ld	de, _row_buf
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ld	a, (hl)			; metatile
			push	hl
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl			; * 8
			add	hl, bc			; + c_ts_tmaps + half
			ldi
			ldi				; top word
			inc	hl
			inc	hl
			ldi
			ldi				; bottom word
			pop	hl
			ld	bc, 16
			add	hl, bc			; next metatile row
			ld	bc, (_sb_base)
			ret
		.scb_empty
			ld	hl, _row_buf
			ld	de, _row_buf + 1
			ld	bc, 47
			ld	(hl), 0
			ldir
	#endasm
}

// H: name-table row sr_half (metatile row 0..11) into row_buf, like the V
// row: the 32 name-table columns as they are now (world columns ring_top ..)
void scroll_hrow_build (void) {
	#asm
			ld	de, _row_buf		; DE = name-table column c (word)
			ld	b, 32
			ld	c, 0
		.shb_loop
			push	bc
			push	de
			; w = ring_top + ((c - ring_top) & 31)
			ld	hl, (_ring_top)
			ld	a, c
			sub	l
			and	31
			ld	e, a
			ld	d, 0
			add	hl, de
			call	_scroll_col_cell
			pop	de
			jr	c, shb_empty
			push	de
			ld	(_sb_half), a
			ld	a, (_sr_half)		; metatile row
			add	a, a
			add	a, a
			add	a, a
			add	a, a
			ld	e, a
			ld	d, 0
			add	hl, de
			ld	a, (hl)
			call	_scroll_tmap
			ld	a, (_sb_half)
			ld	c, a
			ld	b, 0
			add	hl, bc
			pop	de
			ldi
			ldi				; top word -> character row 0
			inc	hl
			inc	hl
			push	de
			ex	de, hl
			ld	bc, 62
			add	hl, bc
			ex	de, hl
			ldi
			ldi				; bottom word -> character row 1
			pop	de
			jr	shb_next
		.shb_empty
			xor	a
			ld	(de), a
			inc	de
			ld	(de), a
			inc	de
			push	de
			ex	de, hl
			ld	bc, 62
			add	hl, bc
			ld	(hl), a
			inc	hl
			ld	(hl), a
			pop	de
		.shb_next
			pop	bc
			inc	c
			djnz	shb_loop
	#endasm
}

// H: DE = name-table address of world character column HL, row 0
void scroll_col_vram (void) {
	#asm
			ld	a, l
			and	31
			add	a, a
			ld	e, a
			ld	d, $38
	#endasm
}

// map_set for the window: metatile (_x, _y) of the player's room := _t.
// Buffers, and the name table if it is there now. Destroys _x, _y.
void update_list_tile_h (void);	// sms_runtime/printer_sms.asm: wraps at column 31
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

			; k = index in the section of n_pant: cam_k or cam_k + 1
			ld	a, (_cam_room)
			ld	b, a
			ld	a, (_n_pant)
			cp	b
			ld	a, (_cam_k)
			jr	z, ms_k
			inc	a
		.ms_k
			ld	b, a			; B = k
			ld	a, (_sec_axis)
			or	a
			jr	nz, ms_h

			; V: world row k * 12 + _y
			ld	l, b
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
			ret

		.ms_h
			; H: world character column w = (k * 16 + _x) * 2; both columns
			; w and w + 1 in ring_top .. ring_top + 31
			ld	l, b
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			ld	a, (__x)
			ld	e, a
			ld	d, 0
			add	hl, de
			add	hl, hl			; HL = w
			ld	de, (_ring_top)
			or	a
			sbc	hl, de			; w - ring_top: 0..30
			ret	c
			ld	a, h
			or	a
			ret	nz
			ld	a, l
			cp	31
			ret	nc
			add	hl, de			; w
			ld	a, l
			and	31
			ld	(__x), a		; name-table column
			ld	hl, __y
			sla	(hl)			; character row
			jp	_update_list_tile_h	; column 31: its right half in column 0
	#endasm
}

// Name-table address of character (x, y) of the player's room (x 0..31,
// y 0..23), 0 if that cell is not on the name table now. For things drawn
// over the map in the player's room (propellers).
unsigned int scroll_room_nt_addr (unsigned char x, unsigned char y) {
	rdt = (n_pant == cam_room) ? cam_k : cam_k + 1;
	if (sec_axis) {
		rdu16 = (rdt << 5) + x;
		if (rdu16 < ring_top || rdu16 > ring_top + 31) return 0;
		return 0x3800 + (y << 6) + ((rdu16 & 31) << 1);
	}
	rdu16 = rdt * 12 + (y >> 1);
	if (rdu16 < ring_top || rdu16 > ring_top + 13) return 0;
	return 0x3800 + ((((rdu16 % 14) << 1) + (y & 1)) << 6) + (x << 1);
}

// Name-table address of screen character (x, y) now (x 0..31, y 0..23):
// for things drawn over the screen (a text box). Up to 7 px off where they
// would be on a still screen (the camera is not a multiple of 8).
unsigned int scroll_screen_nt_addr (unsigned char x, unsigned char y) {
	if (sec_axis) return 0x3800 + (y << 6) + (((x + (cam >> 3)) & 31) << 1);
	return 0x3800 + ((((cam >> 3) + y) % 28) << 6) + (x << 1);
}

// Metatile _t at screen character (_x, _y), through the update list (4
// records). Each character's own address: the rings wrap round.
// Keeps ul_attr and gp_gen (textbox_dialogue_do has the text pointer in
// gp_gen while the frame is drawn).
unsigned char sst_attr;
const unsigned char *sst_gen;
void scroll_screen_tile (void) {
	sst_attr = ul_attr;
	sst_gen = gp_gen;
	gp_gen = (unsigned char *) c_ts_tmaps + (_t << 3);
	for (rdc = 0; rdc < 4; ++ rdc) {
		gp_addr = scroll_screen_nt_addr (_x + (rdc & 1), _y + (rdc >> 1));
		_n = *gp_gen ++; ul_attr = *gp_gen ++; ul_putc ();
	}
	ul_attr = sst_attr;
	gp_gen = sst_gen;
}

// Room decode, for the map renderer (map_renderer_complex.h) when the
// scroller fills the window. scroll_unrle: screen n_pant of the current map
// into map_buff (from its data bank): RLE44, or a plain copy for
// MAP_FORMAT_RAW_CHRROM.
void scroll_unrle (void) {
	#asm
			; The caller (draw_scr) may run from the code bank in slot 2:
			; slot 2 goes back to it at the end
			ld	a, (_hal_slot2)
			push	af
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
				pop	af
				ld	l, a
				call	_bankswitch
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
				pop	af
				ld	l, a
				call	_bankswitch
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
