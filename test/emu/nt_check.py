#!/usr/bin/env python3
"""nt_check.py - check a scroller's name table against the map.

Runs an AGNES scroll build in smsshot to some frames and, at each, compares
the name-table words the camera can see with the ones the map says should be
there: the decoded window (win_map: the map with the game's renderer
customisation), metatiles from
the level's c_ts_tmaps in RAM, the section and camera from the scroller's
variables (engine/scroller_early.h).

  python3 nt_check.py --smsshot /tmp/smsshot ROM MAP MAPBIN_PREFIX LEVEL_MAPS \\
      --frames 400,500,... [smsshot args: holds, pokes]

LEVEL_MAPS: the raw map file index of each level, e.g. 4,1,3,0,2 (Cheril).
MAPBIN_PREFIX: e.g. data/maps.bin_map_ (files NN.bin, 192 bytes a room).
The level comes from the game's `level` variable. Tiles changed at run time
(breakables, locks opened, tile_got) show up as differences: expected.
"""
import argparse, os, re, subprocess, sys, tempfile

def symbols(mapf):
    d = {}
    for l in open(mapf):
        m = re.match(r'^(\S+)\s+=\s+\$([0-9A-F]+)', l)
        if m: d.setdefault(m.group(1), int(m.group(2), 16))
    return d

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--smsshot', default='/tmp/smsshot')
    ap.add_argument('--frames', required=True)
    ap.add_argument('rom'); ap.add_argument('map'); ap.add_argument('mapbin'); ap.add_argument('levelmaps')
    a, rest = ap.parse_known_args()
    S = symbols(a.map)
    lm = [int(x) for x in a.levelmaps.split(',')]
    bad_total = 0
    for f in [int(x) for x in a.frames.split(',')]:
        pre = tempfile.mktemp()
        subprocess.run([a.smsshot, a.rom, str(f), pre] + rest, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        ram = open(pre + '_ram.bin', 'rb').read(); vram = open(pre + '_vram.bin', 'rb').read()
        os.remove(pre + '_ram.bin'); os.remove(pre + '_vram.bin')
        b = lambda s, o=0: ram[S[s] + o - 0xC000]
        w = lambda s: b(s) | b(s, 1) << 8
        level = b('_level'); maps = open(a.mapbin + '%02d.bin' % lm[level], 'rb').read()
        tm = w('_c_ts_tmaps'); tmaps = ram[tm - 0xC000: tm - 0xC000 + 512] if tm >= 0xC000 else None
        if tmaps is None:
            print(f'frame {f}: c_ts_tmaps not in RAM'); continue
        axis = b('_sec_axis'); first = b('_sec_first'); ln = b('_sec_len'); step = b('_sec_step')
        cam = w('_cam'); ring = w('_ring_top')
        camk = b('_cam_k'); cr2 = b('_cam_room2'); wm = S['_win_map'] - 0xC000
        def word(room, mx, my, half, bottom):
            # the decoded window (the game's renderer customisation applied)
            k = room_k[room]
            if k - camk in (0, 1) and not (k - camk == 1 and cr2 == 0xff):
                t = ram[wm + (k - camk) * 192 + my * 16 + mx]
            else:
                return None
            o = t * 8 + (4 if bottom else 0) + half * 2
            o = t * 8 + (4 if bottom else 0) + half * 2
            return tmaps[o] | tmaps[o + 1] << 8
        room_k = {first + i * step: i for i in range(ln)}
        bad = []
        if axis:
            lo, hi = (cam + 8) >> 3, (cam + 255) >> 3
            for wc in range(lo, hi + 1):
                k = wc >> 5
                if k >= ln: continue
                room = first + k * step; mx = (wc >> 1) & 15; half = wc & 1; c = wc & 31
                for row in range(24):
                    exp = word(room, mx, row >> 1, half, row & 1)
                    if exp is None: bad.append((wc, row, 'not in window')); continue
                    ad = 0x3800 + row * 64 + c * 2
                    got = vram[ad] | vram[ad + 1] << 8
                    if got != exp: bad.append((wc, row, exp, got))
        else:
            lo, hi = cam >> 4, (cam + 191) >> 4
            for R in range(lo, hi + 1):
                k = R // 12
                if k >= ln: continue
                room = first + k * step; my = R % 12; slot = R % 14
                for mx in range(16):
                    for half in range(2):
                        for bot in range(2):
                            exp = word(room, mx, my, half, bot)
                            if exp is None: bad.append((R, mx, 'not in window')); continue
                            ad = 0x3800 + (slot * 2 + bot) * 64 + (mx * 2 + half) * 2
                            got = vram[ad] | vram[ad + 1] << 8
                            if got != exp: bad.append((R, mx, exp, got))
        bad_total += len(bad)
        print(f'frame {f}: level {level} room {b("_n_pant")} axis {"H" if axis else "V"} section {first}+{ln}x{step} '
              f'cam {cam} ring {ring}: {len(bad)} wrong' + (f' first {bad[:4]}' if bad else ''))
    sys.exit(1 if bad_total else 0)

main()
