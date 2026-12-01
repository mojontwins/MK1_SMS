#!/usr/bin/env python3
"""emucheck.py - compare the timing of PSG writes recorded from the emulator
against the source VGM.

usage: emucheck.py source.vgm recorded.vgm [seconds] [channels, default 0,1]

Extracts tone channel 0 and 1 frequency/volume change events (value, time)
from both files, aligns them by sequence and reports the time error of each
event relative to the first one: the spread must stay within one display
frame and must not grow over time (no drift).
"""
import sys, struct, gzip

def events(fn, limit_s):
    d = open(fn, 'rb').read()
    if d[:2] == b'\x1f\x8b': d = gzip.decompress(d)
    ver = struct.unpack_from('<I', d, 8)[0]
    dofs = struct.unpack_from('<I', d, 0x34)[0]
    p = 0x34 + dofs if (dofs and ver >= 0x150) else 0x40
    t = 0; latch = (0, 1); f = [0, 0, 0]; v = [15] * 4
    ev = {0: [], 1: [], 2: []}
    last = {}
    while p < len(d) and t < limit_s * 44100:
        c = d[p]
        if c == 0x50:
            b = d[p + 1]; p += 2
            if b & 0x80:
                ch = (b >> 5) & 3; ty = (b >> 4) & 1; latch = (ch, ty)
                if ty: v[ch] = b & 15
                elif ch < 3: f[ch] = (f[ch] & 0x3f0) | (b & 15)
            else:
                ch, ty = latch
                if ty: v[ch] = b & 15
                elif ch < 3: f[ch] = (f[ch] & 15) | ((b & 0x3f) << 4)
            for ch in (0, 1, 2):
                st = (f[ch], v[ch]) if v[ch] < 15 else (None, 15)
                if last.get(ch) != st:
                    # collapse several writes at the same instant into one event
                    if ev[ch] and t - ev[ch][-1][1] < 40:
                        ev[ch][-1] = (st, ev[ch][-1][1])
                    else:
                        ev[ch].append((st, t))
                    last[ch] = st
            continue
        if c == 0x61: t += struct.unpack_from('<H', d, p + 1)[0]; p += 3; continue
        if c == 0x62: t += 735; p += 1; continue
        if c == 0x63: t += 882; p += 1; continue
        if 0x70 <= c <= 0x7f: t += (c & 15) + 1; p += 1; continue
        if c == 0x66: break
        if c == 0x4f: p += 2; continue
        if 0x51 <= c <= 0x5f: p += 3; continue
        if c == 0x67: p += 7 + struct.unpack_from('<I', d, p + 3)[0]; continue
        p += 1
    return ev

def rate_of(fn):
    d = open(fn, 'rb').read()
    if d[:2] == b'\x1f\x8b': d = gzip.decompress(d)
    r = struct.unpack_from('<I', d, 0x24)[0]
    return 50 if r == 50 else 60

import bisect

def state_fn(evs, t0, scale):
    ts = [(e[1] - t0) * scale for e in evs]
    vs = [e[0] for e in evs]
    def at(t):
        i = bisect.bisect_right(ts, t) - 1
        return vs[i] if i >= 0 else (None, 15)
    return at, ts

def main():
    src, rec = sys.argv[1], sys.argv[2]
    secs = float(sys.argv[3]) if len(sys.argv) > 3 else 30
    chans = [int(c) for c in sys.argv[4].split(',')] if len(sys.argv) > 4 else [0, 1]
    es = events(src, secs + 5); er = events(rec, secs + 1)
    srate = rate_of(src)
    scale = (60 / 59.9227) if srate == 60 else (50 / 49.7007)
    ok = True
    for ch in chans:
        a = es[ch]; b = er[ch]
        ia = next(i for i, e in enumerate(a) if e[0][1] < 15)
        ib = next(i for i, e in enumerate(b) if e[0][1] < 15)
        sa, _ = state_fn(a[ia:], a[ia][1], scale)
        sb, _ = state_fn(b[ib:], b[ib][1], 1.0)
        tol = 0.021 * 44100          # one PAL frame
        bad = 0; tot = 0
        offs_early = []; offs_late = []
        t = 0.0; end = (secs - 2) * 44100
        while t < end:
            st = sb(t); tot += 1
            # is this state present in the source within +-tol?
            found = None
            for k in range(-4, 5):
                if sa(t + k * tol / 4) == st:
                    if found is None or abs(k) < abs(found): found = k
            if found is None: bad += 1
            elif t < end / 4: offs_early.append(found * tol / 4 / 44.1)
            elif t > end * 3 / 4: offs_late.append(found * tol / 4 / 44.1)
            t += 0.005 * 44100
        me = sum(offs_early) / max(1, len(offs_early)); ml = sum(offs_late) / max(1, len(offs_late))
        print('ch%d: %.1fs checked every 5 ms: %.2f%% samples off by more than 1 frame; '
              'mean lead early %.1f ms, late %.1f ms' % (ch, end / 44100, 100.0 * bad / tot, me, ml))
        if bad > tot * 0.01 or abs(ml - me) > 6: ok = False
    print('PASS' if ok else 'FAIL')
    sys.exit(0 if ok else 1)

main()
