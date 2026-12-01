/* ============================================================================
 * probe.c - Phase-0 toolchain probe for the AGNES -> Sega Master System port
 *
 * Built ONLY with z88dk's native chain:  zcc +sms (sccz80) + z88dk-z80asm + appmake
 * See build.sh. Nothing here is SDCC-specific.
 *
 * It deliberately mimics AGNES' coding style and runtime model so that each
 * mechanism the real port needs is proven on real tooling:
 *   - "parameters in globals" (_x, _y, _n, _t, gp_addr...) + void(void) functions
 *   - NES-like update list (ul_putc) flushed by the vblank ISR (hal.asm)
 *   - p_t() two-digit printer, font at tile 0 = ASCII 32 (same layout as AGNES)
 *   - metatile renderer (draw_tile) writing 16-bit name-table words
 *   - map_set() changing a metatile at runtime through the update list
 *   - metasprites in (dx, dy, tile ... 0x80) format into a SAT shadow buffer
 *   - sprites taking tiles from the second pattern half (VDP reg 6 = 0xFF)
 *   - assets in ROM bank 2 via sccz80  #pragma bank 2  + mapper write to 0xFFFF
 *   - PSGlib music driven from the vblank ISR
 *   - Pause button (NMI) through the crt's pause_flag
 *   - plain-char signedness of sccz80 reported on screen
 *
 * Screen legend (row 0 HUD, drawn through the update list):
 *   T nn   = seconds since boot (p_t)
 *   X nn   = sprite X / 4       (p_t, 0..63)
 *   B OK / B !! = bank-2 magic read correctly / wrong
 *   C S / C U   = plain char is signed / unsigned under sccz80
 *   P           = shown while the console Pause has been toggled on
 * ========================================================================== */

#include <sms.h>
#include <psg.h>
#include <psg/PSGlib.h>
#include <string.h>

/* ---- HAL symbols (hal.asm) ---- */
extern void hal_isr(void);
extern void vdp_set_addr(unsigned int a) __z88dk_fastcall;
extern void vdp_put(unsigned char v) __z88dk_fastcall;
extern void vdp_reg(unsigned int rv) __z88dk_fastcall;

/* ---- banked assets (bank2.c) ---- */
extern const unsigned char banked_screen[];
extern const unsigned char banked_magic[];
extern unsigned char music[];

/* ---- HAL shared state, read by hal_isr ---- */
#define UL_MAX 32
unsigned char ul_buf[UL_MAX * 4];
unsigned char ul_count;
unsigned char sat_y[64];
unsigned char sat_xt[128];
unsigned char pal_buf[32];
unsigned char pal_dirty;
unsigned char frame_ct;
unsigned char scroll_x, scroll_y;

/* ---- AGNES-style "parameter" globals ---- */
unsigned char _x, _y, _n, _t;
unsigned int  gp_addr;
const unsigned char *gp_tmap;
unsigned char oam_index;
unsigned char map_buff[192];
unsigned char rda, rdb;

/* Sega mapper slot-2 register */
#define MAPPER_SLOT2 (*(volatile unsigned char *) 0xFFFF)

/* Name table at 0x3800, 2 bytes per cell: the SMS replacement for 0x2000+(y<<5)+x */
#define NT_ADR(x, y) (0x3800 + ((((unsigned int) (y)) << 5) + (x)) * 2)

/* ---------------------------------------------------------------------------
 * Graphics (normally produced by mkts platform=sms)
 * Font: tiles 0..95 (ASCII 32..127), like AGNES' font at the start of bank 0.
 * Metatile graphics: tiles 96.. ; 4bpp planar rows of 4 bytes (plane0..3).
 * ------------------------------------------------------------------------- */
#define T_BASE 96
const unsigned char bg_tiles[] = {
	/* 96: empty (colour 0) */
	0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
	/* 97: brick, colours 2/3 */
	0x00,0xFF,0x00,0x00, 0x00,0xFF,0x00,0x00, 0xFF,0xFF,0x00,0x00, 0x00,0xFF,0x00,0x00,
	0x00,0xFF,0x00,0x00, 0x00,0xFF,0x00,0x00, 0xFF,0xFF,0x00,0x00, 0x00,0xFF,0x00,0x00,
	/* 98: platform, colour 4 with 5 highlight */
	0xFF,0x00,0xFF,0x00, 0x00,0x00,0xFF,0x00, 0x00,0x00,0xFF,0x00, 0x00,0x00,0xFF,0x00,
	0x00,0x00,0xFF,0x00, 0x00,0x00,0xFF,0x00, 0x00,0x00,0xFF,0x00, 0x00,0x00,0xFF,0x00,
	/* 99: checker, colour 6/0 */
	0xAA,0xAA,0x00,0x00, 0x55,0x55,0x00,0x00, 0xAA,0xAA,0x00,0x00, 0x55,0x55,0x00,0x00,
	0xAA,0xAA,0x00,0x00, 0x55,0x55,0x00,0x00, 0xAA,0xAA,0x00,0x00, 0x55,0x55,0x00,0x00
};
/* Metatile -> 4 tile words (TL, TR, BL, BR). High byte = flags:
 * bit0 tile bit 8, bit1 H flip, bit2 V flip, bit3 sprite palette, bit4 priority.
 * Metatile 3 uses H/V flips to prove per-tile flip works (NES BG cannot). */
const unsigned int metatiles[] = {
	T_BASE+0, T_BASE+0, T_BASE+0, T_BASE+0,
	T_BASE+1, T_BASE+1, T_BASE+1, T_BASE+1,
	T_BASE+2, T_BASE+2, T_BASE+0, T_BASE+0,
	T_BASE+3, T_BASE+3 | 0x0200, T_BASE+3 | 0x0400, T_BASE+3 | 0x0600
};

/* Sprite tiles live at 0x2000 (VDP reg 6 = 0xFF): sprite tile 0 = VRAM 0x2000. */
const unsigned char spr_tiles[] = {
	/* 0: ball quarter TL, colour 1 (sprite palette entry 1) */
	0x07,0,0,0, 0x1F,0,0,0, 0x3F,0,0,0, 0x7F,0,0,0, 0x7F,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0,
	/* 1: TR */
	0xE0,0,0,0, 0xF8,0,0,0, 0xFC,0,0,0, 0xFE,0,0,0, 0xFE,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0,
	/* 2: BL */
	0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0x7F,0,0,0, 0x7F,0,0,0, 0x3F,0,0,0, 0x1F,0,0,0, 0x07,0,0,0,
	/* 3: BR */
	0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFE,0,0,0, 0xFE,0,0,0, 0xFC,0,0,0, 0xF8,0,0,0, 0xE0,0,0,0
};
/* Metasprite in the proposed SMS format: dx, dy, tile ... 0x80 (no attribute byte). */
const unsigned char ms_ball[] = { 0,0,0, 8,0,1, 0,8,2, 8,8,3, 0x80 };

/* SMS colours: --BBGGRR */
const unsigned char palette[32] = {
	0x00, 0x3F, 0x05, 0x0A, 0x0C, 0x2F, 0x30, 0x15, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	0x00, 0x0F, 0x03, 0x3C, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

/* ---------------------------------------------------------------------------
 * neslib-like API on top of the HAL
 * ------------------------------------------------------------------------- */
void ppu_waitnmi(void) {
	rda = frame_ct;
	while (rda == frame_ct) { __asm__("halt"); }
}

/* Needs gp_addr, _n set (exactly AGNES' contract); font tiles use palette 0. */
void ul_putc(void) {
	unsigned char *p;
	if (ul_count == UL_MAX) return;
	p = ul_buf + (ul_count << 2);
	p[0] = gp_addr & 0xff;
	p[1] = gp_addr >> 8;
	p[2] = _n;
	p[3] = 0;
	gp_addr += 2;
	++ ul_count;
}

/* Needs _x, _y, _n set: prints _n (0..99) as 2 digits. Font: tile = ASCII-32, '0' = 16. */
void p_t(void) {
	gp_addr = NT_ADR(_x, _y);
	rdb = _n / 10; rda = _n - rdb * 10;
	_n = rdb + 16; ul_putc();
	_n = rda + 16; ul_putc();
}

/* Needs _x, _y set and gp_tmap -> zero-terminated string. Through the update list. */
void pr_ul_str(void) {
	gp_addr = NT_ADR(_x, _y);
	while ((_n = *gp_tmap++)) { _n -= 32; ul_putc(); }
}

/* Needs _x, _y (char coords), _t set. Direct VRAM write: display off only. */
void draw_tile(void) {
	const unsigned int *mt = metatiles + (_t << 2);
	vdp_set_addr(NT_ADR(_x, _y));
	vdp_put(mt[0] & 0xff); vdp_put(mt[0] >> 8);
	vdp_put(mt[1] & 0xff); vdp_put(mt[1] >> 8);
	vdp_set_addr(NT_ADR(_x, _y + 1));
	vdp_put(mt[2] & 0xff); vdp_put(mt[2] >> 8);
	vdp_put(mt[3] & 0xff); vdp_put(mt[3] >> 8);
}

/* Needs _x, _y (metatile coords), _t. Runtime change through the update list. */
void map_set(void) {
	const unsigned int *mt = metatiles + (_t << 2);
	map_buff[(_y << 4) | _x] = _t;
	gp_addr = NT_ADR(_x << 1, _y << 1);
	_n = mt[0]; ul_putc(); ul_buf[((ul_count - 1) << 2) + 3] = mt[0] >> 8;
	_n = mt[1]; ul_putc(); ul_buf[((ul_count - 1) << 2) + 3] = mt[1] >> 8;
	gp_addr = NT_ADR(_x << 1, (_y << 1) + 1);
	_n = mt[2]; ul_putc(); ul_buf[((ul_count - 1) << 2) + 3] = mt[2] >> 8;
	_n = mt[3]; ul_putc(); ul_buf[((ul_count - 1) << 2) + 3] = mt[3] >> 8;
}

/* oam_meta_spr equivalent: x, y in globals rda/rdb, data in gp_tmap. */
void oam_meta_spr(void) {
	while (*gp_tmap != 0x80 && oam_index < 64) {
		_x = rda + gp_tmap[0];
		_y = rdb + gp_tmap[1];
		if (_y == 0xD0) _y = 0xD1;              /* 0xD0 would end the list */
		sat_y[oam_index] = _y - 1;              /* SMS shows sprites 1 line lower */
		sat_xt[oam_index << 1] = _x;
		sat_xt[(oam_index << 1) + 1] = gp_tmap[2];
		gp_tmap += 3;
		++ oam_index;
	}
}

void oam_hide_rest(void) {
	if (oam_index < 64) sat_y[oam_index] = 0xD0;
}

void load_vram(unsigned int addr, const unsigned char *src, unsigned int n) {
	vdp_set_addr(addr);
	while (n--) vdp_put(*src++);
}

/* ---------------------------------------------------------------------------
 * main
 * ------------------------------------------------------------------------- */
unsigned char px, py, seconds, sub, bank_ok, char_is_signed, ct;
unsigned char pad;

void main(void) {
	char plain = (char) 200;

	vdp_reg(0x0100 | 0x80);                  /* reg1: display off, no IRQ */
	vdp_reg(0x0600 | 0xFF);                  /* reg6: sprite patterns at 0x2000 */

	load_tiles(standard_font + 32 * 8, 0, 96, 1);  /* font: tile 0 = ASCII 32 */
	load_vram(T_BASE * 32, bg_tiles, sizeof(bg_tiles));
	load_vram(0x2000, spr_tiles, sizeof(spr_tiles));
	memcpy(pal_buf, palette, 32); pal_dirty = 1;

	/* Banked assets: map ROM bank 2 into slot 2 (0x8000) and copy the screen. */
	MAPPER_SLOT2 = 2;
	bank_ok = banked_magic[0] == 'B' && banked_magic[1] == 'K' &&
	          banked_magic[2] == '0' && banked_magic[3] == '2';
	memcpy(map_buff, banked_screen, 192);

	/* Render 16x12 metatiles with the display off (like AGNES' draw_scr). */
	for (rdb = 0; rdb < 12; ++ rdb)
		for (rda = 0; rda < 16; ++ rda) {
			_x = rda << 1; _y = rdb << 1; _t = map_buff[(rdb << 4) | rda];
			draw_tile();
		}

	char_is_signed = plain < 0;

	memset(sat_y, 0xD0, 64);
	add_raster_int(hal_isr);
	psg_init();
	PSGPlay(music);
	px = 120; py = 88;
	vdp_reg(0x0100 | 0xE0);                  /* reg1: display on + vblank IRQ */

	/* Static HUD labels through the update list */
	_x = 1;  _y = 0; gp_tmap = (const unsigned char *) "T"; pr_ul_str();
	_x = 6;  _y = 0; gp_tmap = (const unsigned char *) "X"; pr_ul_str();
	_x = 11; _y = 0; gp_tmap = (const unsigned char *) (bank_ok ? "B OK" : "B !!"); pr_ul_str();
	_x = 17; _y = 0; gp_tmap = (const unsigned char *) (char_is_signed ? "C S" : "C U"); pr_ul_str();
	ppu_waitnmi();

	while (1) {
		ppu_waitnmi();

		pad = read_joypad1();
		if (pad & __SMS_JOY_RIGHT) px += 2;
		if (pad & __SMS_JOY_LEFT)  px -= 2;
		if (pad & __SMS_JOY_DOWN)  py += 2;
		if (pad & __SMS_JOY_UP)    py -= 2;

		if (++ sub == 60) { sub = 0; ++ seconds; }

		/* HUD counters every frame through the update list */
		_x = 3; _y = 0; _n = seconds; p_t();
		_x = 8; _y = 0; _n = px >> 2; p_t();
		_x = 22; _y = 0; gp_tmap = (const unsigned char *) (pause_flag ? "P" : " "); pr_ul_str();

		/* Runtime metatile change: toggle the centre block every 32 frames */
		if ((frame_ct & 31) == 0) {
			_x = 7; _y = 5; _t = (ct ++ & 1) ? 3 : 2; map_set();
		}

		/* Sprites */
		oam_index = 0;
		rda = px; rdb = py; gp_tmap = ms_ball; oam_meta_spr();
		rda = 200; rdb = 150; gp_tmap = ms_ball; oam_meta_spr();
		oam_hide_rest();
	}
}
