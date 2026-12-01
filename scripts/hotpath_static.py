#!/usr/bin/env python3
"""Static hot-path survey of an AGNES dev/ folder compiled by sccz80.
usage: hotpath_static.py <game.asm from zcc -S> [top]
For every C function: code lines, calls to sccz80 runtime helpers (l_*: 16-bit
compares, signed shifts, int array reads...), and which per-frame engine
routine family it belongs to. Helper calls are the cheapest signal of C that is
slow under sccz80 (each costs 30-60 cycles of call/ret + work)."""
import re, sys, collections
asm=open(sys.argv[1]).read().splitlines()
top=int(sys.argv[2]) if len(sys.argv)>2 else 40
PER_FRAME = {  # from mainloop.h: what runs every game frame
 'player_move':'player (1x)', 'player_render':'player (1x)', 'cm_two_points':'collision (4-9x per actor)',
 'cm_three_points':'collision', 'collide':'collision (per enemy)', 'enems_move':'enemies (1x, loops 3)',
 'bullets_move':'bullets (1x, loops MAX_BULLETS)', 'cocos_do':'cocos (loops MAX_COCOS)',
 'hud_update':'hud (1x)', 'hotspots_paint':'hotspots (1x)', 'update_cycle':'frame (1x)', 'pad_read':'frame (1x)',
 'flickscreen_do_horizontal':'frame (1x)', 'flickscreen_do_vertical':'frame (1x)',
 'player_process_tile':'collision (per touched tile)', 'enems_update_unsigned_char_arrays':'enemies (per enemy)',
 'breakable_do_anim':'breakables', 'shines_do':'shines', 'chac_chacs_do':'chac-chac', 'propellers_do':'propellers',
 'interactives_paint':'interactives', 'saturate':'math helper (player)', 'add_sign':'math helper',
 'game_loop':'main loop body (inlined mainloop/*.h)', 'draw_scr':'screen change only', 'prepare_scr':'screen change only',
}
funcs=collections.OrderedDict(); cur=None
for l in asm:
    m=re.match(r'^; Function (\w+)',l)
    if m:
        cur=m.group(1); funcs[cur]={'lines':0,'helpers':collections.Counter(),'calls':collections.Counter()}; continue
    if cur is None: continue
    s=l.strip()
    if not s or s.startswith(';') or s.startswith('.') or s.startswith('C_LINE') or s.endswith(':'): continue
    funcs[cur]['lines']+=1
    m=re.match(r'call\s+(\w+)',s)
    if m:
        t=m.group(1)
        if t.startswith('l_'): funcs[cur]['helpers'][t]+=1
        else: funcs[cur]['calls'][t.lstrip('_')]+=1
rows=sorted(funcs.items(), key=lambda kv:(-(kv[0] in PER_FRAME), -sum(kv[1]['helpers'].values())))
print(f"{'function':34s} {'asm lines':>9s} {'l_* calls':>9s}  per-frame?  top helpers")
for name,f in rows[:top]:
    h=sum(f['helpers'].values())
    tops=", ".join(f"{k}x{v}" for k,v in f['helpers'].most_common(4))
    print(f"{name:34s} {f['lines']:9d} {h:9d}  {PER_FRAME.get(name,''):28s} {tops}")
