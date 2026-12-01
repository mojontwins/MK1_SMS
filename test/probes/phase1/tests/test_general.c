/* test_general.c - general_sms.asm vs the original C (engine/general.h),
 * random inputs, run on the SMS (emulator). Results in RAM + on screen:
 *   row 2: cases run per function / 1000; rows 4-9: mismatches per function */
#include "neslib_sms.h"
#include "engine_sms.h"

#define PLAYER_COLLISION_VSTRETCH_BG -4
#define PLAYER_COLLISION_VSTRETCH_FG -4
#define ENEMS_COLLISION_VSTRETCH_FG  0
#define COORDS(x,y) ((x) | ((y) << 4))

unsigned char _x, _y, _n, _t, _z;
unsigned int gp_addr; const unsigned char *gp_gen; unsigned char rdit;
const unsigned char *c_ts_tmaps, *c_behs;
unsigned char update_list [128], update_index, map_buff [192];
unsigned char map_attr [192];
unsigned char cx1, cx2, cy1, cy2, cy3, at1, at2, at3, prx, pry, _en_x, _en_y;

/* asm under test */

/* reference: copied from AGNES engine/general.h */
unsigned char r1, r2, r3;
void ref_cm_two_points (void) {
	if (cy1 > 12 || cy2 > 12) { r1 = r2 = 0; return; }
	r1 = map_attr [COORDS (cx1, cy1 ? cy1 - 1 : 0)];
	r2 = map_attr [COORDS (cx2, cy2 ? cy2 - 1 : 0)];
}
unsigned char q1, q2, q3;
void ref_cm_three_points (void) {
	q1 = (pry - PLAYER_COLLISION_VSTRETCH_BG) >> 4;
	if (q1 <= 12) r1 = map_attr [COORDS (cx1, q1 ? q1 - 1 : 0)];
	q2 = pry >> 4;
	if (q2 <= 12) r2 = map_attr [COORDS (cx1, q2 ? q2 - 1 : 0)];
	q3 = (pry + 15) >> 4;
	if (q3 <= 12) r3 = map_attr [COORDS (cx1, q3 ? q3 - 1 : 0)];
}
unsigned char ref_collide_in (int x0, int y0, int x1, int y1) {
	return (x0 >= x1 && x0 <= x1 + 15 && y0 >= y1 && y0 <= y1 + 15);
}
unsigned char ref_collide (void) {
	return (prx + 3 >= _en_x && prx <= _en_x + 11 &&
		pry + 13 + ENEMS_COLLISION_VSTRETCH_FG >= _en_y &&
		pry <= _en_y + 13 + PLAYER_COLLISION_VSTRETCH_FG);
}
signed int ref_saturate (signed int v, signed int max) {
	return v >= 0 ? (v > max ? max : v) : (v < -max ? -max : v);
}
signed int ref_add_sign (signed int sign, signed int value) {
	return sign == 0 ? 0 : sign < 0 ? -value : value;
}

unsigned int bad [6], runs, i, j;
unsigned char dbg [10];
unsigned char test_done;
int a, b, c, d;

void main (void) {
	for (i = 0; i < 192; ++ i) map_attr [i] = rand8 ();

	for (runs = 0; runs < 3000; ++ runs) {
		cx1 = rand8 () & 15; cx2 = rand8 () & 15;
		cy1 = rand8 () % 15; cy2 = rand8 () % 15;
		at1 = at2 = 0x55; ref_cm_two_points (); cm_two_points ();
		if (at1 != r1 || at2 != r2) ++ bad [0];

		pry = rand8 (); r1 = at1 = 0x11; r2 = at2 = 0x22; r3 = at3 = 0x33;
		ref_cm_three_points (); cm_three_points ();
		if (at1 != r1 || at2 != r2 || at3 != r3 || cy1 != q1 || cy2 != q2 || cy3 != q3) { if (!bad [1]) { dbg[0]=pry; dbg[1]=cx1; dbg[2]=at1; dbg[3]=r1; dbg[4]=at2; dbg[5]=r2; dbg[6]=at3; dbg[7]=r3; dbg[8]=cy1; dbg[9]=q1; } ++ bad [1]; }

		prx = rand8 (); pry = rand8 (); _en_x = rand8 (); _en_y = rand8 ();
		if (rand8 () & 1) { _en_x = prx + (rand8 () & 31) - 16; _en_y = pry + (rand8 () & 31) - 16; }
		if (collide () != ref_collide ()) ++ bad [2];

		a = (int) rand16 () % 600 - 100; b = (int) rand16 () % 600 - 100;
		c = a + (int) (rand8 () & 31) - 16; d = b + (int) (rand8 () & 31) - 16;
		if (rand8 () & 1) { c = (int) rand16 () % 600 - 100; d = (int) rand16 () % 600 - 100; }
		if (collide_in (a, b, c, d) != ref_collide_in (a, b, c, d)) ++ bad [3];

		a = (int) rand16 () % 2000 - 1000; b = (int) (rand16 () % 500);
		if (saturate (a, b) != ref_saturate (a, b)) ++ bad [4];

		a = (int) rand16 () % 7 - 3; b = (int) rand16 () % 2000 - 1000;
		if (add_sign (a, b) != ref_add_sign (a, b)) ++ bad [5];
	}
	test_done = 0xAA;

	ppu_off ();
	vram_adr (NT_ADR (2, 2));
	_x = 2; _y = 2; _n = runs / 1000;
	for (j = 0; j < 6; ++ j) {
		vram_adr (NT_ADR (2, 4 + j));
		vram_put (16 + (bad [j] > 9 ? 9 : bad [j])); vram_put (0);
	}
	while (1);
}
