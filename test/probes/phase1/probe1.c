/* ============================================================================
 * probe1.c - Phase-1 probe: AGNES-style game loop on the new SMS runtime
 *
 *   crt0_agnes.asm  minimal startup          (no z88dk classic crt)
 *   neslib_sms      standalone library (../neslib_sms): neslib API in pure Z80,
 *                   resource access by id, PSGlib sound adapter
 *   printer_sms.asm engine printer hot paths in pure Z80
 *   all graphics/maps/music in banks 2-7 (agnes_lib)
 *   agnes_lib       packs data/probe.lst into the data banks, builds the 128 KB ROM
 *
 * The code below is written the way AGNES' engine is: parameters in globals,
 * neslib calls with their NES signatures, update list flushed by the IRQ.
 * Every frame it does what a busy AGNES frame does on the display side:
 * pad read, 3 HUD numbers through p_t, a metatile change through map_set
 * every 16 frames, 6 metasprites (24 hardware sprites), oam_hide_rest.
 *
 * HUD (row 0):  T nn  seconds      X nn  player x/4      S nn  sprites drawn
 *               B nn  bank seen by the main code after the IRQ (must be 2)
 *               P     Pause pressed (PAD_START)
 * ========================================================================== */

#include "neslib_sms.h"
#include "engine_sms.h"
#include "data/res.h"

/* ---- engine globals (same names and types as AGNES ram/zp.h, ram/bss.h) ---- */
unsigned char _x, _y, _n, _t, _z;
unsigned int gp_addr;
const unsigned char *gp_gen;
const unsigned char *c_ts_tmaps;
const unsigned char *c_behs;
unsigned char rdit, rda, rdb, rdx, rdy, rdt, rdm;
unsigned char update_list [32 * 4];
unsigned char update_index;
unsigned char map_buff [192];
unsigned char map_attr [192];
unsigned char oam_index, pad0, pad_this_frame;

/* metatiles: 4 name-table words each (lo, hi). Tile numbers are BG tile indices:
   font occupies 0..95, bgtiles are loaded at 96.  hi: 0x02 hflip, 0x04 vflip */
#define BT 96
const unsigned char ts_tmaps [] = {
	BT+0,0, BT+0,0,    BT+0,0, BT+0,0,        /* 0 empty */
	BT+1,0, BT+1,0,    BT+1,0, BT+1,0,        /* 1 brick */
	BT+2,0, BT+2,0,    BT+0,0, BT+0,0,        /* 2 platform */
	BT+3,0, BT+3,2,    BT+3,4, BT+3,6,        /* 3 checker, flipped quarters */
	BT+4,0, BT+0,0,    BT+0,0, BT+4,6         /* 4 coins */
};
const unsigned char behs [] = { 0, 8, 4, 8, 2 };

const unsigned char palbg [16] = { 0x00, 0x3f, 0x05, 0x0a, 0x0c, 0x2f, 0x30, 0x15, 0,0,0,0,0,0,0,0 };
const unsigned char palspr [16] = { 0x00, 0x0f, 0x03, 0x3c, 0,0,0,0,0,0,0,0,0,0,0,0 };

/* metasprite: dx, dy, tile ... 0x80 (sprite tiles 0..3 from the sprite bank) */
const unsigned char ms_ball [] = { 0,0,0, 8,0,1, 0,8,2, 8,8,3, 0x80 };

unsigned char px, py, seconds, sub, ct, i, nspr, slot_seen, paused;
unsigned char ex [5], ey [5], emx [5];

void fade_in (void) {
	for (i = 0; i < 5; ++ i) { pal_bright (i); delay (2); }
}

void main (void) {
	ppu_off ();                                 /* also starts the frame IRQ */
	pal_bright (0);
	pal_bg (palbg);
	pal_spr (palspr);

	/* graphics and level from the data banks */
	lib_vram (LIB_FONT, 0x0000);                /* BG tiles 0..95 */
	lib_vram (LIB_BGTILES, BT * 32);            /* BG tiles 96.. */
	lib_vram (LIB_SPRITES, 0x2000);             /* sprite tiles 0.. */
	lib_copy (LIB_SCREEN0, map_buff);           /* the room, like a map decode */

	c_ts_tmaps = ts_tmaps;
	c_behs = behs;

	/* draw_scr equivalent: 192 metatiles straight to VRAM */
	for (rdy = 0; rdy < 12; ++ rdy) for (rdx = 0; rdx < 16; ++ rdx) {
		rdm = (rdy << 4) | rdx;
		map_attr [rdm] = behs [map_buff [rdm]];
		_x = rdx << 1; _y = rdy << 1; _t = map_buff [rdm];
		draw_tile ();
	}
	_x = 1; _y = 0; pr_str ("T   X   S   B   ");

	/* the data bank stays mapped in slot 2 while music plays from bank 7 */
	bankswitch (LIB_SCREEN0_BANK);
	music_play (LIB_MUSIC);

	clear_update_list ();
	set_vram_update (&update_index, update_list);
	oam_clear ();
	ppu_on_all ();
	fade_in ();

	px = 120; py = 100;
	for (i = 0; i < 5; ++ i) { ex [i] = 20 + i * 44; ey [i] = 40 + i * 20; emx [i] = (i & 1) ? 1 : 255; }

	while (1) {
		ppu_waitnmi ();
		clear_update_list ();
		slot_seen = hal_slot2 == LIB_SCREEN0_BANK ? *((unsigned char *) LIB_SCREEN0_ADDR) : 0xee;

		/* AGNES pad_read (): one pad_poll per frame, edges computed in C */
		pad_this_frame = pad0;
		pad0 = pad_poll (0);
		pad_this_frame = (pad_this_frame ^ pad0) & pad0;
		if (pad0 & PAD_RIGHT) px += 2;
		if (pad0 & PAD_LEFT)  px -= 2;
		if (pad0 & PAD_DOWN)  py += 2;
		if (pad0 & PAD_UP)    py -= 2;
		if (pad_this_frame & PAD_START) paused ^= 1;

		if (++ sub == 60) { sub = 0; ++ seconds; }

		_x = 3;  _y = 0; _n = seconds; p_t ();
		_x = 7;  _y = 0; _n = px >> 2; p_t ();
		_x = 11; _y = 0; _n = nspr; p_t ();
		_x = 15; _y = 0; _n = slot_seen; p_t ();
		_x = 18; _y = 0; _n = paused ? 'P' - 32 : 0; gp_addr = NT_ADR (18, 0); ul_putc ();

		if ((hal_frame & 15) == 0) { _x = 7; _y = 3; _t = (ct ++ & 1) ? 3 : 4; map_set (); }

		/* sprites: player + 5 moving "enemies" = 24 hardware sprites */
		oam_index = 0;
		oam_index = oam_meta_spr (px, py, oam_index, ms_ball);
		for (i = 0; i < 5; ++ i) {
			ex [i] += emx [i];
			if (ex [i] < 16 || ex [i] > 224) emx [i] = - emx [i];
			oam_index = oam_meta_spr (ex [i], ey [i], oam_index, ms_ball);
		}
		nspr = oam_index >> 2;
		oam_hide_rest (oam_index);
		if (rand8 () == 0) sfx_play (LIB_MUSIC, 0);   /* exercise sfx path rarely */
	}
}
