// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// Use this alongisde map_renderer_complex.h
// (#define MAP_RENDERER_COMPLEX)

// Reaching this point, map_buff has the decompressed map screen.
// You can write as many modifications as you like here:

// SMS: the NES decorated every room here (clouds, the water strip, joined
// tiles, sparkles, the Ola K Ase background...). The maps have those
// decorations in them now (map/*.MAP and *.fmp, made once with the NES code
// itself), so they can be edited in Mappy and the scroller does not have to
// work them out. Only the toggle switch of Crap Brain act 1 is left: it
// changes while you play.
// map_buff is a pointer into the scroller's window (MAP_SCROLL) or the
// room buffer (flick screen).

// if (level == 13) {
//	for (gpit = 0; gpit < 192; gpit ++) {
//		rdt = map_buff [gpit];
//		if (rdt == 2 && toggle_switch == 0) rdt = 0;
//		if (rdt == 4 && toggle_switch) rdt = 0;
//		map_buff [gpit] = rdt;
//	}
// }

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
		ld	a, (_level)
		cp	13
		jr	nz, mrc_end

		; The tile the toggle switch takes away: 2 (off) or 4 (on)
		ld	a, (_toggle_switch)
		or	a
		ld	c, 2
		jr	z, mrc_t1
		ld	c, 4
	.mrc_t1
		ld	hl, (_gp_ram)
		ld	b, 192
	.mrc_t2
		ld	a, (hl)
		cp	c
		jr	nz, mrc_t3
		ld	(hl), 0
	.mrc_t3
		inc	hl
		djnz	mrc_t2
		ld	a, 192
		ld	(_gpit), a

	.mrc_end
#endasm
