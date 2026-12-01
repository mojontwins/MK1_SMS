// sccz80_workarounds.h - temporary workarounds for the stock-sccz80
// char-promotion bug (see upstream/z88dk_issue_sccz80_char_promotion.md).
//
// Stock sccz80 evaluates  (unsigned char) +/- (char or constant)  as a CHAR, so a
// following >>, / or comparison only sees the low byte:
//     (pry + 15) >> 4   with pry = 251  ->  0 instead of 16
// Our toolchain ships the fixed compiler (patches/0003). These macros give the
// same results with a STOCK sccz80, so code stays correct on any z88dk.
//
// Usage at an affected line (lists: logs/sccz80_probe/PROMOTION_BUG_RISKY_LINES.txt):
//
//   #ifdef SCCZ80_PROMOTION_FIXED
//       cy2 = (pry + 15) >> 4;                  // original
//   #else
//       ASM_ADD_SHR4 (cy2, pry, 15);            // or: cy2 = CSUM_SHR (pry, 15, 4);
//   #endif
//
// Define SCCZ80_PROMOTION_FIXED (e.g. zcc ... -DSCCZ80_PROMOTION_FIXED) when the
// fixed compiler is used. Verified: both forms compile with stock sccz80 and the
// asm arithmetic matches C for every 8-bit value and the constants AGNES uses.

#ifndef SCCZ80_WORKAROUNDS_H
#define SCCZ80_WORKAROUNDS_H

// C-only, works for any expression (arrays, locals). Costs a runtime helper call.
#define CSUM_SHR(v, k, n)    ((unsigned char) (((int) (v) + (k)) >> (n)))
#define CSUM(v, k)           ((int) (v) + (k))          // for comparisons: CSUM (pry, 13) >= x

// Inline asm, GLOBAL unsigned char variables only, constant k. ~45 cycles, no helper.
//   dst = (src + k) >> 4      (carry out of the add is bit 8 of the sum)
#define ASM_ADD_SHR4(dst, src, k) \
	__asm__ ("ld a,(_" #src ")"); __asm__ ("add a," #k); __asm__ ("rra"); \
	__asm__ ("srl a"); __asm__ ("srl a"); __asm__ ("srl a"); __asm__ ("ld (_" #dst "),a")
//   dst = (src - k) >> 4      (borrow = sign: arithmetic shift, as C does on int)
#define ASM_SUB_SHR4(dst, src, k) \
	__asm__ ("ld a,(_" #src ")"); __asm__ ("sub " #k); __asm__ ("rra"); \
	__asm__ ("sra a"); __asm__ ("sra a"); __asm__ ("sra a"); __asm__ ("ld (_" #dst "),a")

#endif
