// MK1_SMS
// spr_stream.h
// Streamed sprite cells.
//
// The SMS has no sprite flipping and 256 sprite tiles at most, so a big
// character with many frames doesn't fit in VRAM. smsgfx's STREAM sprites
// keep one slot of tiles in VRAM per label, and put every cell's tiles in a
// data bank (resource SPR_STREAM_RES, e.g. LIB_SPR_STREAM). Their metasprites
// end with 0x81 instead of 0x80, followed by: slot tile, tiles, offset lo, hi.
//
// spr_stream (meta) is called before drawing a metasprite that may be
// streamed: if it is, and its slot doesn't hold that cell yet, the cell's
// tiles are copied from the bank to a RAM buffer and queued for the next
// vblank (vram_job). Any other metasprite: no effect.
//
// Config (config.h):
//   SPR_STREAM_RES        resource id of the cells (smsgfx STREAMOUT file)
//   SPR_STREAM_BUF        RAM for the cells queued in one frame, in bytes
//   SPR_STREAM_VRAM       VRAM address of sprite tile 0 (0x0000 or 0x2000)
//
// spr_stream_reset () forgets what the slots hold (after loading tiles).

#define SPR_STREAM_CACHE 4

unsigned char spr_stream_buf [SPR_STREAM_BUF];
unsigned int spr_stream_used;
unsigned char spr_stream_slot [SPR_STREAM_CACHE];			// slot tile, 0 = free entry
const unsigned char *spr_stream_meta [SPR_STREAM_CACHE];	// cell it holds

void spr_stream_reset (void) {
	memfill (spr_stream_slot, 0, SPR_STREAM_CACHE);
}

void spr_stream (const unsigned char *meta) __z88dk_fastcall {
	// for (gp_gen = meta; *gp_gen != 0x80; gp_gen += 3) if (*gp_gen == 0x81) break;
	// if (*gp_gen == 0x80) return;
	// slot = gp_gen [1]; tiles = gp_gen [2]; offs = gp_gen [3] | (gp_gen [4] << 8);
	// if the cache says slot holds meta: return;
	// if (hal_job_n == 0) spr_stream_used = 0;
	// if (spr_stream_used + tiles * 32 > SPR_STREAM_BUF) return;	// next frame
	// copy tiles * 32 bytes from resource SPR_STREAM_RES + offs to the buffer;
	// vram_job (SPR_STREAM_VRAM + slot * 32, buffer, tiles); remember slot = meta.
	#asm
			EXTERN	lib_locate
			EXTERN	_hal_slot2
			ld	(ss_meta), hl

			; Fast path: a cell held by a slot already (the usual case: the
			; same frame as last time) is found by its pointer, no scan
			ex	de, hl					; DE = meta
			ld	hl, _spr_stream_meta
			ld	b, SPR_STREAM_CACHE
		.ss_fast
			ld	a, (hl)
			inc	hl
			cp	e
			jr	nz, ss_fast_next
			ld	a, (hl)
			cp	d
			jr	z, ss_fast_hit
		.ss_fast_next
			inc	hl
			djnz	ss_fast
			jr	ss_fast_no
		.ss_fast_hit
			ld	a, SPR_STREAM_CACHE		; entry in use?
			sub	b
			ld	l, a
			ld	h, 0
			ld	bc, _spr_stream_slot
			add	hl, bc
			ld	a, (hl)
			or	a
			jp	nz, ss_end					; already there
		.ss_fast_no
			ex	de, hl					; HL = meta

		.ss_scan
			ld	a, (hl)
			cp	$80
			jp	z, ss_end						; not streamed
			cp	$81
			jr	z, ss_found
			inc	hl
			inc	hl
			inc	hl
			jr	ss_scan

		.ss_found
			inc	hl
			ld	a, (hl)					; slot tile
			ld	(ss_slot), a
			inc	hl
			ld	a, (hl)					; tiles
			ld	(ss_tiles), a
			inc	hl
			ld	e, (hl)
			inc	hl
			ld	d, (hl)
			ld	(ss_offs), de

			; Cache: is this cell in its slot already?
			ld	a, (ss_slot)
			ld	c, a
			ld	hl, _spr_stream_slot
			ld	b, SPR_STREAM_CACHE
			ld	de, 0					; DE = free entry, if any
		.ss_look
			ld	a, (hl)
			cp	c
			jr	z, ss_hit
			or	a
			jr	nz, ss_look_next
			ld	a, d
			or	e
			jr	nz, ss_look_next
			ld	d, h
			ld	e, l					; first free entry
		.ss_look_next
			inc	hl
			djnz	ss_look
			; slot not in the cache: use the free entry
			ld	a, d
			or	e
			jp	z, ss_end						; cache full (more slots than SPR_STREAM_CACHE)
			ex	de, hl
			jr	ss_entry
		.ss_hit
			; HL = entry of this slot: same cell?
			push	hl
			ld	de, _spr_stream_slot
			and	a
			sbc	hl, de
			add	hl, hl
			ld	de, _spr_stream_meta
			add	hl, de
			ld	a, (ss_meta)
			cp	(hl)
			jr	nz, ss_miss
			inc	hl
			ld	a, (ss_meta + 1)
			cp	(hl)
			jr	nz, ss_miss
			pop	hl
			jp	ss_end							; already there
		.ss_miss
			pop	hl
		.ss_entry
			ld	(ss_entry_p), hl

			; Buffer space (reset once the jobs of the last frame are done)
			ld	a, (_hal_job_n)
			or	a
			jr	nz, ss_room
			ld	hl, 0
			ld	(_spr_stream_used), hl
		.ss_room
			ld	a, (ss_tiles)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl					; bytes
			ld	(ss_bytes), hl
			ld	de, (_spr_stream_used)
			add	hl, de
			ld	bc, SPR_STREAM_BUF + 1
			and	a
			sbc	hl, bc
			jp	nc, ss_end						; no room: next frame

			; Copy the cell from its bank to the buffer
			ld	hl, _spr_stream_buf
			add	hl, de
			ld	(ss_dst), hl
			ld	a, SPR_STREAM_RES
			call	lib_locate				; A = bank, HL = resource address
			ld	de, (ss_offs)
			add	hl, de
			ld	e, a
			ld	a, (_hal_slot2)
			push	af
			ld	a, e
			ld	(_hal_slot2), a
			ld	($ffff), a
			ld	de, (ss_dst)
			ld	bc, (ss_bytes)
			ldir
			pop	af
			ld	(_hal_slot2), a
			ld	($ffff), a

			; Queue it: vram_job (SPR_STREAM_VRAM + slot * 32, dst, tiles)
			ld	a, (ss_slot)
			ld	l, a
			ld	h, 0
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			add	hl, hl
			ld	de, SPR_STREAM_VRAM
			add	hl, de
			push	hl
			ld	hl, (ss_dst)
			push	hl
			ld	a, (ss_tiles)
			ld	l, a
			push	hl
			ld	a, (_hal_job_n)
			ld	(ss_jobs), a
			call	_vram_job				; callee: pops its parameters
			ld	a, (_hal_job_n)
			ld	hl, ss_jobs
			cp	(hl)
			jp	z, ss_end						; queue full: try again next frame

			; Taken: the buffer part is used, and the slot holds this cell
			ld	hl, (_spr_stream_used)
			ld	de, (ss_bytes)
			add	hl, de
			ld	(_spr_stream_used), hl
			ld	hl, (ss_entry_p)
			ld	a, (ss_slot)
			ld	(hl), a
			ld	de, _spr_stream_slot
			and	a
			sbc	hl, de
			add	hl, hl
			ld	de, _spr_stream_meta
			add	hl, de
			ld	de, (ss_meta)
			ld	(hl), e
			inc	hl
			ld	(hl), d
		.ss_end
			; (no ret here: the function ends through the compiler, which may
			; have kept the parameter on the stack)

			SECTION	bss_compiler
		.ss_meta		defs 2
		.ss_slot		defs 1
		.ss_tiles		defs 1
		.ss_offs		defs 2
		.ss_bytes		defs 2
		.ss_dst			defs 2
		.ss_entry_p		defs 2
		.ss_jobs		defs 1
			SECTION	code_compiler
	#endasm
}
