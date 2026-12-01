/* Sgt. Helmet SMS - asset viewer.
 * Shows every room of both levels with the converted SMS graphics, plus a
 * parade of all sprites (player walk cycle 1 0 1 2 in the four directions,
 * enemies, items, explosion).
 *   UP / DOWN : previous / next room       button 1 : other level
 * Build: build.sh / build.bat (z88dk sccz80 + neslib_sms + sms_runtime).
 */
#include "neslib_sms.h"
#include "engine_sms.h"
#include "../dev/assets/gfx_sms.h"

/* engine globals used by printer_sms.asm (same names as AGNES) */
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

extern const unsigned char bg_tiles [], spr_tiles [];
extern const unsigned char level0_map [], level1_map [];
const unsigned char behs [48];

unsigned char level, room, pad, pad_old, pad_new, frame_ct, i, j, oam;
const unsigned char *mp;

/* player: 4 directions x 3 frames; walk cycle 1 0 1 2 */
const unsigned char * const spr_player [] = {
	sspl_00, sspl_01, sspl_02, sspl_03, sspl_04, sspl_05,
	sspl_06, sspl_07, sspl_08, sspl_09, sspl_10, sspl_11
};
const unsigned char walk [] = { 1, 0, 1, 2 };
const unsigned char * const spr_en [] = {
	ssen_00, ssen_01, ssen_02, ssen_03, ssen_04, ssen_05, ssen_06, ssen_07
};
const unsigned char * const spr_it [] = { ssit_00, ssit_01, ssit_02, ssit_03 };

void draw_room (void) {
	/* tester maps: 1 x 24 rooms of 16 x 12, one byte per tile, value - 1 = metatile */
	mp = (level ? level1_map : level0_map) + room * 192;
	for (rdm = 0; rdm < 192; ++ rdm) map_buff [rdm] = mp [rdm] - 1;
	for (rdy = 0; rdy < 12; ++ rdy) for (rdx = 0; rdx < 16; ++ rdx) {
		rdm = (rdy << 4) | rdx;
		_x = rdx << 1; _y = rdy << 1; _t = map_buff [rdm];
		draw_tile ();
	}
	_x = 1; _y = 0; pr_str ("LEVEL ");
	_x = 10; _y = 0; pr_str ("ROOM ");
}

void main (void) {
	ppu_off ();
	pal_bright (0);
	pal_bg (sms_pal_bg);
	pal_spr (sms_pal_spr);
	vram_write (bg_tiles, 0x0000, BG_TILES * 32);
	vram_write (spr_tiles, 0x2000, SPR_TILES * 32);
	c_ts_tmaps = ts0_tmaps;
	c_behs = behs;
	room = 23;
	draw_room ();
	clear_update_list ();
	set_vram_update (&update_index, update_list);
	oam_clear ();
	ppu_on_all ();
	for (i = 0; i <= 4; ++ i) { pal_bright (i); delay (2); }

	while (1) {
		ppu_waitnmi ();
		clear_update_list ();
		pad_old = pad; pad = pad_poll (0); pad_new = (pad ^ pad_old) & pad;
		if (pad_new & (PAD_UP | PAD_DOWN | PAD_A)) {
			if (pad_new & PAD_UP) { if (room) -- room; else room = 23; }
			if (pad_new & PAD_DOWN) { if (room < 23) ++ room; else room = 0; }
			if (pad_new & PAD_A) level ^= 1;
			ppu_off (); draw_room (); ppu_on_all ();
		}
		/* numbers go through the update list, flushed in vblank */
		_x = 7; _y = 0; _n = level; p_t ();
		_x = 15; _y = 0; _n = room; p_t ();
		++ frame_ct;
		oam = 0;
		/* one row per group: the SMS shows at most 8 sprites on a line */
		/* player, 4 directions, walking */
		j = walk [(frame_ct >> 3) & 3];
		for (i = 0; i < 4; ++ i) oam = oam_meta_spr (24 + i * 24, 120, oam, spr_player [i * 3 + j]);
		/* enemies, 2 frames each */
		j = (frame_ct >> 4) & 1;
		for (i = 0; i < 4; ++ i) oam = oam_meta_spr (24 + i * 24, 144, oam, spr_en [i * 2 + j]);
		/* items + explosion */
		for (i = 0; i < 4; ++ i) oam = oam_meta_spr (24 + i * 24, 168, oam, spr_it [i]);
		oam = oam_meta_spr (24, 96, oam, ssexpl_00);
		oam = oam_meta_spr (52, 100, oam, ssbullet_00);
		oam_hide_rest (oam);
	}
}
