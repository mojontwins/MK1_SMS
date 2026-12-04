// neslib_sms.h - neslib-style API for the Sega Master System (z88dk, sccz80).
// Standalone library: lib/neslib_sms.lib + one sound adapter
// (lib/neslib_sms_psglib.lib or lib/neslib_sms_nosound.lib). See README.md.
//
// Differences from the NES neslib:
//  * VRAM addresses are SMS addresses: name table at 0x3800, 2 bytes per cell.
//    Use NT_ADR (x, y) instead of 0x2000 + (y << 5) + x.
//  * set_vram_update (&update_index, update_list): records are 4 bytes
//    {addr lo, addr hi | 0x40, data lo, data hi}; the HAL reads the byte count
//    from update_index every frame (no fixed-length list, no junk writes).
//  * Metasprites are { dx, dy, tile } ... 0x80 (no attribute byte; flipped
//    frames are separate tiles, the sprite palette is shared).
//  * music_play / sfx_play take librarian resource ids (agnes_lib).
//  * bankswitch (b) maps a data bank in slot 2 (used by the former CHR-ROM
//    data paths: maps and enemies now live in data banks).
//  * vram_inc, bank_bg, bank_spr, oam_size, split: accepted, no effect (the
//    SMS split is hal_split, below).
//  * PAD_START = console Pause button (one frame per press). PAD_SELECT: none.

#ifndef NESLIB_SMS_H
#define NESLIB_SMS_H

void pal_all (const unsigned char *data) __z88dk_fastcall;
void pal_bg (const unsigned char *data) __z88dk_fastcall;
void pal_spr (const unsigned char *data) __z88dk_fastcall;
void pal_col (unsigned char index, unsigned char color) __z88dk_callee;
void pal_clear (void);
void pal_bright (unsigned char bright) __z88dk_fastcall;

void ppu_off (void);
void ppu_on_all (void);
void ppu_on_bg (void);
void ppu_on_spr (void);
void ppu_mask (unsigned char mask) __z88dk_fastcall;
unsigned char ppu_system (void);
void ppu_waitnmi (void);

void oam_clear (void);
void oam_size (unsigned char size) __z88dk_fastcall;
unsigned char oam_spr (unsigned char x, unsigned char y, unsigned char chrnum, unsigned char attr, unsigned char sprid) __z88dk_callee;
unsigned char oam_meta_spr (unsigned char x, unsigned char y, unsigned char sprid, const unsigned char *data) __z88dk_callee;
void oam_hide_rest (unsigned char sprid) __z88dk_fastcall;
// Sprite rotation (on by default): the hardware sprite order changes every
// frame, so more than 8 sprites on a line flicker instead of vanishing.
// Needs oam_hide_rest (or oam_clear) every frame: it gives the sprite count.
void oam_rotate (unsigned char on) __z88dk_fastcall;
// Leftmost 8 pixels in the border colour (VDP register 0 bit 5)
void hal_left_mask (unsigned char on) __z88dk_fastcall;
// The border colour (and the masked column's): sprite palette entry c (VDP register 7)
void hal_backdrop (unsigned char c) __z88dk_fastcall;
// The sprites before sprid (byte offset, 4 per sprite, as oam_spr returns)
// are sent first and kept out of the rotation: they always have priority and
// never flicker. oam_clear resets it to 0.
void oam_fix (unsigned char sprid) __z88dk_fastcall;
// Added to the X of every sprite oam_spr / oam_meta_spr draw (a horizontal
// scroller's room offset); pieces whose X is not in 0..255 are left out.
// oam_clear sets it to 0.
extern signed int hal_spr_dx;

void music_play (unsigned char id) __z88dk_fastcall;
void music_stop (void);
void music_pause (unsigned char pause) __z88dk_fastcall;
void sfx_play (unsigned char id, unsigned char channel) __z88dk_callee;

unsigned char pad_poll (unsigned char pad) __z88dk_fastcall;
unsigned char pad_trigger (unsigned char pad) __z88dk_fastcall;
unsigned char pad_state (unsigned char pad) __z88dk_fastcall;

void scroll (unsigned int x, unsigned int y) __z88dk_callee;
void split (unsigned int x, unsigned int y) __z88dk_callee;
// SMS split: from screen line `line` (1..191) down, the picture scrolls
// horizontally to x (NES direction, as scroll) with a line interrupt; 0: off.
void hal_split (unsigned char line, unsigned char x) __z88dk_callee;
// SMS: copy len bytes (1..255) from src to VRAM at the next vblank, before the
// scroll registers are written (a scroller's incoming name-table row).
void nt_row_upload (unsigned int vram, const unsigned char *src, unsigned char len) __z88dk_callee;
void nt_col_upload (unsigned int vram, const unsigned char *src, unsigned char rows) __z88dk_callee;
// VRAM jobs: tiles * 32 bytes from src to VRAM at the next vblank (up to 4 a
// frame). src must not change before then: hal_job_n is 0 again when done.
void vram_job (unsigned int vram, const unsigned char *src, unsigned char tiles) __z88dk_callee;
extern unsigned char hal_job_n;
// Sprite patterns: spr_tiles_at (0) = tiles 0..255 (the background can then
// use 256..447); spr_tiles_at (1) = tiles 256..511 (the default).
void spr_tiles_at (unsigned char hi) __z88dk_fastcall;

void bank_spr (unsigned char n) __z88dk_fastcall;
void bank_bg (unsigned char n) __z88dk_fastcall;
void bankswitch (unsigned char bank) __z88dk_fastcall;

unsigned char rand8 (void);
unsigned int rand16 (void);
void set_rand (unsigned int seed) __z88dk_fastcall;

void set_vram_update (unsigned char *len, unsigned char *buf) __z88dk_callee;
void vram_adr (unsigned int adr) __z88dk_fastcall;
void vram_put (unsigned char n) __z88dk_fastcall;
void vram_fill (unsigned char n, unsigned int len) __z88dk_callee;
void vram_inc (unsigned char n) __z88dk_fastcall;
void vram_read (unsigned char *dst, unsigned int adr, unsigned int size) __z88dk_callee;
void vram_write (const unsigned char *src, unsigned int adr, unsigned int size) __z88dk_callee;
void unrle_vram (const unsigned char *data, unsigned int vram) __z88dk_callee;

void memfill (void *dst, unsigned char value, unsigned int len) __z88dk_callee;
void delay (unsigned char frames) __z88dk_fastcall;

// ---- setup -------------------------------------------------------------
// hal_init: VDP registers for this library's layout (name table 0x3800,
// SAT 0x3F00, sprite tiles at 0x2000). Call first unless crt0_agnes is used.
void hal_init (void);
// For crt0s that own the interrupts (z88dk's stock sms crt0):
//     add_raster_int (hal_vblank);  add_pause_int (hal_pause_hook);
// and give zcc  -pragma-define:CRT_ORG_BSS=0xC100  (RAM page 0xC0 = sprite shadow).
extern void hal_vblank (void);
extern void hal_pause_hook (void);

extern unsigned char hal_frame;       // frame counter (incremented every vblank)
extern unsigned char hal_slot2;       // ROM bank currently mapped in slot 2

// ---- resources by id (res_lib; needs a lib_index table, e.g. from agnes_lib)
extern const unsigned char *lib_map (unsigned char id) __z88dk_fastcall;
extern unsigned char lib_bank (unsigned char id) __z88dk_fastcall;
extern unsigned int  lib_addr (unsigned char id) __z88dk_fastcall;
extern unsigned int  lib_size (unsigned char id) __z88dk_fastcall;
extern void lib_vram (unsigned char id, unsigned int vram) __z88dk_callee;
extern void lib_copy (unsigned char id, void *dst) __z88dk_callee;
// (lib_vram, lib_copy and lib_unrle_vram map the bank that was in slot 2 back
// when they are done; lib_map leaves the resource's bank mapped.)
extern void lib_unrle_vram (unsigned char id, unsigned int vram) __z88dk_callee;
extern void bank_copy (unsigned char bank, const void *src, void *dst, unsigned int len) __z88dk_callee;
#define LIB_MAP_CONST(N) (bankswitch (LIB_##N##_BANK), (const unsigned char *) LIB_##N##_ADDR)

#define NT_ADR(x,y)  (0x3800 + ((((unsigned int) (y)) << 5) + (x)) * 2)

#define PAD_A        0x01
#define PAD_B        0x02
#define PAD_SELECT   0x04
#define PAD_START    0x08
#define PAD_UP       0x10
#define PAD_DOWN     0x20
#define PAD_LEFT     0x40
#define PAD_RIGHT    0x80

#define OAM_FLIP_V   0x80
#define OAM_FLIP_H   0x40
#define OAM_BEHIND   0x20

#ifndef MAX
#define MAX(x1,x2)   ((x1)<(x2)?(x2):(x1))
#endif
#ifndef MIN
#define MIN(x1,x2)   ((x1)<(x2)?(x1):(x2))
#endif

#ifndef NULL
#define NULL         0
#endif
#ifndef TRUE
#define TRUE         1
#endif
#ifndef FALSE
#define FALSE        0
#endif

#endif
