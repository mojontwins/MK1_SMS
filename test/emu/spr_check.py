#!/usr/bin/env python3
"""spr_check.py - sprites of a scroll build against the objects in RAM.

  smsshot ROM N pre --sync PADPOLL --trace C000-CFFF tr.txt --satlog sat.txt [inputs]
  (--sync: RAM is read at the same point of the game loop every frame)
  python3 spr_check.py MAP tr.txt sat.txt [first_frame]

For each frame, every enemy whose room is in the window is placed on screen
(room offset along the section's axis) and must have a sprite near it if it
is on screen ("missing"); every sprite must be near the player, an enemy, the
active hotspot or a coco, or be HUD ("phantom"). Near: within a 32 x 40 box
around the object's top-left. Enemies that are not drawn on purpose (type 7
spawners waiting, dying, flickering) show up as missing now and then: look
at runs, not single frames. The SAT seen is the previous frame's (1-2 frames
late), so both are allowed.
"""
import re, sys

def symbols(mapf):
    d = {}
    for l in open(mapf):
        m = re.match(r'^(\S+)\s+=\s+\$([0-9A-F]+)', l)
        if m: d.setdefault(m.group(1), int(m.group(2), 16))
    return d

S = symbols(sys.argv[1]); first = int(sys.argv[4]) if len(sys.argv) > 4 else 400
EN_REC = 21 if '_en_fx' in S or True else 13
sat = {}
for l in open(sys.argv[3]):
    p = l.split(); f = int(p[0])
    sat[f] = [tuple(map(int, q.split(','))) for q in p[2:2 + int(p[1])]]

def sgn(v): return v - 65536 if v > 32767 else v
miss = phant = 0
for l in open(sys.argv[2]):
    f, h = l.split(); f = int(f)
    if f < first: continue
    r = bytes.fromhex(h)
    b = lambda s, o=0: r[S[s] + o - 0xC000]
    w = lambda s, o=0: b(s, o) | b(s, o + 1) << 8
    axis = b('_sec_axis'); camroom = b('_cam_room'); cr2 = b('_cam_room2'); d0 = sgn(w('_win_d0'))
    ext = 256 if axis else 192
    banks = [b('_en_bank_room'), b('_en_bank_room', 1)]
    def off(room):
        d = d0 if room == camroom else d0 + ext
        return (d, 0) if axis else (0, d)
    objs = []
    npant = b('_n_pant'); pdx, pdy = off(npant)
    objs.append(('player', b('_prx') + pdx, b('_pry') + pdy))
    objs.append(('player_top', b('_prx') + pdx, b('_pry') + pdy - 32))   # "no" sign, use animation
    expected = []
    for s in range(6):
        rec = S['_en_rec'] + s * EN_REC - 0xC000
        t = r[rec]
        room = banks[0 if s < 3 else 1]
        if t == 0 or room == 0xff: continue
        dx, dy = off(room)
        X, Y = r[rec + 2] + dx, r[rec + 3] + dy
        objs.append(('enemy%d' % s, X, Y))
        if 8 <= X <= 232 and 8 <= Y <= 168 and (t & 0x1f) != 7: expected.append((s, room, X, Y, t))
    if b('_hrt'): objs.append(('hotspot', b('_hrx') + pdx, b('_hry') + pdy))
    other = cr2 if npant == camroom else camroom
    if other != 0xff and '_hyx' in S and r[S['_ht'] + other - 0xC000]:
        ox, oy = off(other); yx = r[S['_hyx'] + other - 0xC000]
        objs.append(('hotspot2', ((yx & 15) << 4) + ox, (yx & 0xf0) + oy))
    if '_interactives_index' in S:
        for i in range(b('_interactives_index')):
            yx = b('_interactives_yx', i)
            objs.append(('interactive', ((yx & 15) << 4) + pdx, (yx & 0xf0) + pdy))
            objs.append(('interactive_top', ((yx & 15) << 4) + pdx, (yx & 0xf0) + pdy - 32))
    if '_coco_on' in S:
        for c in range(3):
            if r[S['_coco_on'] + c - 0xC000]:
                objs.append(('coco', sgn(w('_coco_x', 2 * c)) // 64 + pdx, sgn(w('_coco_y', 2 * c)) // 64 + pdy))
    spr = sat.get(f + 1, []) + sat.get(f + 2, [])
    for (s, room, X, Y, t) in expected:
        if not any(X - 12 <= sx <= X + 28 and Y - 12 <= sy <= Y + 40 for (sy, sx, tl) in spr):
            miss += 1
            if miss < 30: print(f'f{f} missing enemy slot {s} type {t} room {room} at {X},{Y} (cam room {camroom} axis {axis})')
    for (sy, sx, tl) in sat.get(f + 1, []):
        if sy < 24 or sy >= 192: continue
        if not any(X - 16 <= sx <= X + 32 and Y - 32 <= sy <= Y + 48 for (_, X, Y) in objs):
            phant += 1
            if phant < 30: print(f'f{f} phantom sprite at {sx},{sy} tile {tl} (objects {[(n, X, Y) for n, X, Y in objs]})')
print(f'missing {miss}, phantom {phant}')
