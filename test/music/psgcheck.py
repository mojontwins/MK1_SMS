#!/usr/bin/env python3
"""psgcheck.py - verify a PSGlib stream against its source VGM, frame by frame.

usage: psgcheck.py in.vgm out.psg [--header] [--rate 50|60]

Decodes the (optionally compressed, optionally rate-headed) PSG stream the
same way PSGlib does, and replays the VGM quantised on the same frame grid
(cumulative rounding, as vgm2psg does by default). Compares the SN76489
register state (3 tone periods, 4 volumes, noise control) at the end of every
frame, through the end of the song and once around the loop.
"""
import sys, struct, gzip

def load_vgm(fn):
    d = open(fn, 'rb').read()
    if d[:2] == b'\x1f\x8b':
        d = gzip.decompress(d)
    return d

def vgm_frames(d, rate):
    div = 882 if rate == 50 else 735
    ver = struct.unpack_from('<I', d, 8)[0]
    dofs = struct.unpack_from('<I', d, 0x34)[0]
    start = 0x34 + dofs if (dofs and ver >= 0x150) else 0x40
    lp = struct.unpack_from('<I', d, 0x1c)[0]
    loop_abs = lp + 0x1c if lp else None
    regs = {'f': [0, 0, 0], 'v': [15, 15, 15, 15], 'n': 0}
    latch = (0, 1)
    t = 0
    events = []   # (frame, regs snapshot) after each write
    loop_frame = None
    p = start
    frame = 0
    def snap():
        return (tuple(regs['f']), tuple(regs['v']), regs['n'])
    states = {}
    while p < len(d):
        if loop_abs is not None and p == loop_abs and loop_frame is None:
            loop_frame = frame
        c = d[p]
        if c == 0x50:
            b = d[p + 1]; p += 2
            if b & 0x80:
                ch = (b >> 5) & 3; typ = (b >> 4) & 1; latch = (ch, typ)
                if typ: regs['v'][ch] = b & 15
                elif ch == 3: regs['n'] = b & 7
                else: regs['f'][ch] = (regs['f'][ch] & 0x3f0) | (b & 15)
            else:
                ch, typ = latch
                if typ: regs['v'][ch] = b & 15
                elif ch == 3: regs['n'] = b & 7
                else: regs['f'][ch] = (regs['f'][ch] & 15) | ((b & 0x3f) << 4)
            states[frame] = snap()
            continue
        if c in (0x61, 0x62, 0x63) or 0x70 <= c <= 0x8f:
            if c == 0x61: n = struct.unpack_from('<H', d, p + 1)[0]; p += 3
            elif c == 0x62: n = 735; p += 1
            elif c == 0x63: n = 882; p += 1
            elif c < 0x80: n = (c & 15) + 1; p += 1
            else: n = c & 15; p += 1
            t += n
            nf = (t + div // 2) // div
            for k in range(frame, nf):
                states.setdefault(k, states.get(k - 1, snap()) if k > 0 else snap())
            if nf > frame:
                frame = nf
                states[frame] = snap()
            continue
        if c == 0x66:
            break
        if c == 0x4f: p += 2; continue
        if 0x51 <= c <= 0x5f or c == 0xa0 or 0xb0 <= c <= 0xbf: p += 3; continue
        if c == 0x67: p += 7 + struct.unpack_from('<I', d, p + 3)[0]; continue
        if 0xc0 <= c <= 0xdf: p += 4; continue
        if 0xe0 <= c: p += 5; continue
        if c in (0x90, 0x91, 0x95): p += 5; continue
        if c == 0x92: p += 6; continue
        if c == 0x93: p += 11; continue
        if c == 0x94: p += 2; continue
        raise SystemExit('unknown vgm cmd %02x at %x' % (c, p))
    end_frame = frame
    out = [states[k] if k in states else None for k in range(end_frame + 1)]
    for k in range(len(out)):
        if out[k] is None: out[k] = out[k - 1]
    return out, loop_frame

def psg_frames(data, nframes_max):
    """PSGlib-like decoder. Returns list of states, loop frame index."""
    regs = {'f': [0, 0, 0], 'v': [15, 15, 15, 15], 'n': 0}
    pos = 0; sub_len = 0; sub_ret = 0
    latch = (0, 1)
    frames = []; loop_pos = None; loop_frame = None; looped = False
    wait = 0
    def snap(): return (tuple(regs['f']), tuple(regs['v']), regs['n'])
    while len(frames) < nframes_max:
        if wait:
            wait -= 1; frames.append(snap()); continue
        while True:
            b = data[pos]; pos += 1
            if sub_len:
                sub_len -= 1
                if sub_len == 0:
                    pos_after = sub_ret
                else:
                    pos_after = None
            else:
                pos_after = None
            if b >= 0x40:
                if b & 0x80:
                    ch = (b >> 5) & 3; typ = (b >> 4) & 1; latch = (ch, typ)
                    if typ: regs['v'][ch] = b & 15
                    elif ch == 3: regs['n'] = b & 7
                    else: regs['f'][ch] = (regs['f'][ch] & 0x3f0) | (b & 15)
                else:
                    ch, typ = latch
                    if typ: regs['v'][ch] = b & 15
                    elif ch == 3: regs['n'] = b & 7
                    else: regs['f'][ch] = (regs['f'][ch] & 15) | ((b & 0x3f) << 4)
                if pos_after is not None: pos = pos_after
                continue
            if b >= 0x38:
                wait = b - 0x38
                if pos_after is not None: pos = pos_after
                frames.append(snap())
                break
            if b >= 0x08:
                sub_len = b - 0x08 + 4
                off = data[pos] | (data[pos + 1] << 8)
                sub_ret = pos + 2
                pos = off
                continue
            if b == 0x01:
                loop_pos = pos; loop_frame = len(frames)
                continue
            if b == 0x00:
                if loop_pos is None or looped:
                    return frames, loop_frame, True
                looped = True
                psg_frames.first_len = len(frames)
                pos = loop_pos
                continue
            raise SystemExit('bad psg byte %02x' % b)
    return frames, loop_frame, False

def audible(st):
    f, v, n = st
    return tuple((v[i], f[i] if v[i] < 15 else None) for i in range(3)) + ((v[3], n if v[3] < 15 else None),)

def main():
    a = sys.argv[1:]
    header = '--header' in a
    rate = None
    if '--rate' in a: rate = int(a[a.index('--rate') + 1])
    vgm = load_vgm(a[0]); psg = open(a[1], 'rb').read()
    if header:
        prate = psg[0]; psg = psg[1:]
        rate = rate or prate
    if rate is None:
        rate = struct.unpack_from('<I', vgm, 0x24)[0]
        rate = 50 if rate == 50 else 60
    vf, vloop = vgm_frames(vgm, rate)
    n = len(vf)
    extra = n - (vloop or 0) if vloop is not None else 0
    pf, ploop, ended = psg_frames(psg, n + extra + 4)
    first = getattr(psg_frames, 'first_len', len(pf))
    mism = 0
    # first pass
    for k in range(min(n, first)):
        if audible(pf[k]) != audible(vf[k]):
            mism += 1
            if mism <= 5: print('mismatch frame', k, 'vgm', vf[k], 'psg', pf[k])
    # loop pass: PSG frames after n should equal VGM frames from vloop
    lm = 0
    if vloop is not None:
        for k in range(first, min(len(pf), first + extra)):
            j = vloop + (k - first)
            if j < n and audible(pf[k]) != audible(vf[j]):
                lm += 1
                if lm <= 5: print('loop mismatch at psg frame', k, 'vgm', vf[j], 'psg', pf[k])
    print('rate %d: vgm frames %d (loop at %s), psg frames %d (loop at %s), mismatches %d, loop-pass mismatches %d'
          % (rate, n, vloop, len(pf), ploop, mism, lm))
    sys.exit(1 if mism or lm else 0)

main()
