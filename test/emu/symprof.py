#!/usr/bin/env python3
"""Resolve a smsshot --profile dump against a z88dk .map file.
usage: symprof.py profile.txt game.map [top_n]"""
import re, sys
prof, mapf = sys.argv[1], sys.argv[2]; top = int(sys.argv[3]) if len(sys.argv) > 3 else 25
syms = {}
for line in open(mapf):
    m = re.match(r'^(\S+)\s+=\s+\$([0-9A-F]+)\s*;\s*addr', line)
    if m:
        a = int(m.group(2), 16) & 0xFFFF
        n = m.group(1)
        if a not in syms or (n.startswith('_') and not syms[a].startswith('_')): syms[a] = n
head = [l for l in open(prof) if l.startswith('#')]
rows = [l.split() for l in open(prof) if not l.startswith('#')]
print(''.join(head[:1]).strip())
print(f"{'function':32s} {'calls':>7s} {'inclusive':>11s} {'exclusive':>11s} {'frames(incl)':>12s}")
for r in rows[:top]:
    a = int(r[0], 16); name = syms.get(a, f'?{a:04X}')
    print(f"{name:32s} {int(r[2]):7d} {int(r[3]):11d} {int(r[4]):11d} {int(r[3])/59736:12.2f}")
