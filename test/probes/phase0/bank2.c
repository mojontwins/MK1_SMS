/* bank2.c - assets placed in ROM bank 2 with sccz80's  #pragma bank 2
 * sccz80 then emits code/data to sections CODE_2 / RODATA_2, which the z88dk
 * sms crt0 maps inside SECTION BANK_02 (org 0x8000, i.e. slot 2).
 * Readable only after writing 2 to the mapper register 0xFFFF. */
#pragma bank 2

/* A 16x12 metatile screen (one byte per metatile), AGNES-style. */
const unsigned char banked_screen[192] = {
 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,0,2,2,2,0,0,0,0,2,2,2,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,0,0,0,0,0,3,3,0,0,0,0,0,0,1,
 1,0,0,0,0,0,0,3,3,0,0,0,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,2,2,0,0,0,0,0,0,0,0,2,2,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
};
/* Signature checked by the test to prove the bank was really mapped. */
const unsigned char banked_magic[4] = { 'B', 'K', '0', '2' };
