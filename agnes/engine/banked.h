// MK1_SMS
// banked.h
// Code in a code bank (SMS). With CODE_BANK defined in config.h, the code
// that only runs when a level starts or a room is entered (and the text box)
// is compiled into ROM bank 2 instead of the fixed 32 KB:
//
//   #include "engine/bank_code.h"		// following functions: bank 2
//   void level_thing (void) BANKED { ... }
//   #include "engine/bank_fixed.h"		// back to the fixed banks
//
// BANKED is sccz80's __banked: calls go through banked_call (neslib_sms,
// src/banked.asm), which maps the bank in slot 2 and maps the caller's back.
// Calls between functions of the code bank work either way.
//
// Code in the code bank can't read data banks directly (they share slot 2):
// it reads them through fixed-bank routines that map the data bank and then
// map the code bank back: CHR_BANK + CHR_SEEK + CHR_READ (chrrom_sms.h),
// bank_copy, lib_copy, lib_vram, lib_unrle_vram. Not bankswitch or lib_map.
//
// The librarian must leave room for the code: "@codebank 2 N" in res.lst
// reserves the first N bytes of bank 2 ("@firstbank 3", the whole bank).
// (z88dk puts SECTION BANK_02 at bank 2; agnes_lib rom takes it from the
// .sms that zcc makes.)

#ifndef BANKED_H
#define BANKED_H

#ifdef CODE_BANK
	#define BANKED	__banked
#else
	#define BANKED
#endif

#endif
