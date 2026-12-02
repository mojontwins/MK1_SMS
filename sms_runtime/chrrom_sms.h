// chrrom_sms.h - AGNES "data in CHR-ROM" features, repurposed for data banks.
//
// On NES (CNROM) AGNES can keep maps (MAP_FORMAT_RLE53_CHRROM / RLE44_CHRROM)
// and enemies/hotspots (ENEMS_IN_CHRROM) in CHR-ROM, read through the PPU:
//     bankswitch (bank); vram_adr (addr); rda = VRAM_READ; /* dummy */ x = VRAM_READ; ...
// On SMS the same data lives in switchable ROM banks placed by agnes_lib, and
// bankswitch () maps the bank in slot 2 (0x8000-0xBFFF), so a "CHR address"
// is simply a pointer. The engine's 22 read sites use these macros instead
// (see patches/0004-engine-chrrom-macros.py); the NES build keeps its code.
//
//   CHR_SEEK (addr)    start reading at addr (after bankswitch)
//   CHR_SKIP_DUMMY ()  NES needs a dummy PPU read after setting the address
//   CHR_READ           next byte
//
// The bank numbers and base addresses come from the tools:
//   rle44mapchrrom / rle53mapchrrom platform=sms  ->  MAP_xx_CHRROM = LIB_MAP_xx_BANK,
//                                                     MAP_xx_BASE   = LIB_MAP_xx_ADDR
//   agnes_lib (replaces binpaster + fillto + copy /b) -> LIB_ENEMS_xx_BANK / _ADDR
//
// Note: the pointer is valid while the bank stays mapped. The HAL IRQ restores
// slot 2 after music/sfx; lib_vram/lib_copy/lib_map leave their own bank mapped,
// so call bankswitch () again before reading if you used them in between.

#ifndef CHRROM_SMS_H
#define CHRROM_SMS_H

// CHR_BANK (b) replaces the bankswitch (b) before CHR_SEEK: on the SMS each
// CHR_READ maps bank b, reads, and maps back the bank that was in slot 2, so
// code running from a code bank (engine/banked.h) can read data banks too.
// (~110 cycles a byte: these reads happen when a level or room starts.)

#ifdef __SMS__
	extern const unsigned char *gp_chr;
	extern unsigned char chr_bank;
	unsigned char chr_read (void);			// sms_runtime/general_sms.asm
	#define CHR_BANK(b)        (chr_bank = (b))
	#define CHR_SEEK(a)        (gp_chr = (const unsigned char *) (a))
	#define CHR_SKIP_DUMMY()
	#define CHR_READ           (chr_read ())
#else
	#define CHR_BANK(b)        bankswitch (b)
	#define CHR_SEEK(a)        vram_adr (a)
	#define CHR_SKIP_DUMMY()   (rda = VRAM_READ)
	#define CHR_READ           VRAM_READ
#endif

#endif
