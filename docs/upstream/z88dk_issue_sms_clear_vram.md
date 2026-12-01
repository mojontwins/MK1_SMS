# +sms classic: clear_vram writes 64 KB instead of 16 KB (~45 frames at boot)

**File:** `libsrc/target/sms/classic/clear_vram.asm`

```
    ld      hl, $4000                   ; Counter for 16KB of VRAM
clearVRAM1:
    out     (__IO_VDP_DATA), a
    ...
    dec     h
    jp      nz, clearVRAM1
    dec     l
    jp      nz, clearVRAM1
```

H counts down from $40 (64 iterations). L starts at $00, so the first `dec l` wraps it to $FF, which gives 255 more outer passes of 256. In total 64 + 255 × 256 = 65,344 writes (VRAM is cleared four times).

The crt (`sms_crt0.asm`) calls this before `main`, so every classic-library SMS program pays it. Measured in Gearsystem's profiler: 2,683,002 cycles ≈ 44.9 NTSC frames ≈ 0.75 s.

**Fix:** `ld hl, $0040` (L = $40 outer, H = $00 → 256 inner): 16,384 writes, ~670k cycles with the existing delay NOPs. Since the crt calls it with the display off, the NOPs could also go: an unrolled `out (c),a` loop takes ~210k cycles (3.5 frames).
