// engine_sms.h - prototypes of the AGNES engine routines rewritten in Z80
// (printer_sms.asm, general_sms.asm). Engine-specific: they use the engine's
// globals (_x, _y, _n, _t, gp_addr, update_list, map_buff, ...).
// The hardware layer itself is the standalone library in ../neslib_sms.
#ifndef ENGINE_SMS_H
#define ENGINE_SMS_H

// printer_sms.asm
void ul_putc (void);
void clear_update_list (void);
void p_t (void);
void draw_tile (void);
void update_list_tile (void);
void map_set (void);
unsigned char get_byte (void);
void pr_str (const unsigned char *s) __z88dk_fastcall;
void pr_ul_str_raw (void);       // the engine wraps it in pr_ul_str () with the frame waits
void cls (void);
extern unsigned char ul_attr;

// Name table address of character (x, y), for gp_addr / ul_putc. The NES
// engine wrote 0x2000 + x + (y << 5); the SMS name table has 2 bytes a cell.
#define NT_ADDR(x, y)	(0x3800 + ((y) << 6) + ((x) << 1))

// general_sms.asm
void cm_two_points (void);
void cm_three_points (void);
unsigned char collide (void);
unsigned char collide_in (int x0, int y0, int x1, int y1) __z88dk_callee;
signed int saturate (signed int v, signed int max) __z88dk_callee;
signed int add_sign (signed int sign, signed int value) __z88dk_callee;

#endif
