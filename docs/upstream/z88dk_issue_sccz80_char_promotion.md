# sccz80: `char + char` / `char + constant` not promoted to int before `>>`, `/` and comparisons

**z88dk version:** git 4f6eec2 (2026-10-31), sccz80 "1-4f6eec24-20261031". The behaviour is the same at -O0, -O2 and -O3, so it is not the peephole optimiser.

## Repro

```c
unsigned char p, a, r1, r2, r3, r4;
unsigned int u;
int s;
void f(void) {
	r1 = (p + 15) / 2;      // p = 250: C says 132, sccz80 gives 4
	u  = (p + 15) / 2;      // same: the int destination does not help
	r2 = (p + 15) > 200;    // p = 250: C says 1, sccz80 gives 0 (compares L only)
	s  = (p + 15) >> 1;
	r3 = (p + a) >> 4;      // char + char: same problem
	r4 = (p - 4) >> 4;      // p = 1: C says (unsigned char)-1 = 255, sccz80 gives 15
}
```

`zcc +sms -O3 -S t.c` produces, for `r1`:

```
ld  hl,(_p) / ld h,0 / ld bc,15 / add hl,bc     ; correct 16-bit sum in HL
ld  a,l / rrca / and 127 / ld l,a               ; ...but the shift only uses L
```

## Cause

In `plnge2b()` (`src/sccz80/plunge.c`), the result of `zadd`/`zsub` keeps the left operand's `val_type == KIND_CHAR`. The code that runs next (`asr_const`, division and comparison codegen) therefore takes the 8-bit paths. C requires the integer promotions here: the operands become `int`, and so does the result.

## Proposed fix (tested)

At the end of `plnge2b()`, before `result(lval, lval2)`:

```c
if ( (oper == zadd || oper == zsub) && lval->ptr_type == KIND_NONE && lval2->ptr_type == KIND_NONE
     && lval->val_type == KIND_CHAR && lval->is_const == 0 ) {
    lval->val_type = KIND_INT;
    lval->ltype = type_int;
}
```

`zadd`/`zsub` already leave a full 16-bit result in HL, so only the type changes.

**Results with the fix:**

- The repro gives C-correct code (arithmetic shifts/compares on HL).
- 13 real-world programs (the AGNES NES engine's 12 games + template, 6.5–19.5 KB of code each) compile with 0 errors. Every one gets 15–87 bytes **smaller**.
- A randomized on-target test (3,000 cases) of the affected expressions, run on the Master System, matches C semantics.

**Impact seen in practice:** 5–10 functions per game change code, including player physics and enemy movement. Collision probes such as `cy = (y + 15) >> 4` give 0 instead of 16 near the bottom and right screen edges.
