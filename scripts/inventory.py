#!/usr/bin/env python3
"""Regenerates the inventory/*.txt files from an MK1_NES checkout (cross-platform).
usage: inventory.py <MK1_NES repo root> <output dir>"""
import os, re, sys, filecmp

def rd(p):
    return open(p, encoding='latin-1').read().splitlines()

def main():
    if len(sys.argv) < 3:
        print(__doc__); return 1
    repo = os.path.abspath(sys.argv[1]); out = os.path.abspath(sys.argv[2])
    os.makedirs(out, exist_ok=True)
    dev = os.path.join(repo, 'src', 'dev')
    src = []
    for root, _, files in os.walk(dev):
        for f in files:
            if f.endswith(('.h', '.c')):
                rel = './' + os.path.relpath(os.path.join(root, f), dev).replace(os.sep, '/')
                if not rel.startswith('./assets/'):
                    src.append(rel)
    src.sort()
    text = {f: rd(os.path.join(dev, f[2:])) for f in src}

    def grep(pat, files=src, skip_neslib=True):
        rx = re.compile(pat); res = []
        for f in files:
            if skip_neslib and f == './neslib.h': continue
            for i, l in enumerate(text[f], 1):
                if rx.search(l): res.append(f'{f}:{i}:{l}')
        return res

    asm_files = [f for f in src if any('__asm__' in l for l in text[f])]
    total = sum(sum('__asm__' in l for l in text[f]) for f in src)
    with open(os.path.join(out, 'asm_6502.txt'), 'w') as o:
        o.write('# Every 6502 inline-asm line in the engine template (src/dev), file:line\n')
        o.write(f'# Total: {total} lines in {len(asm_files)} files\n')
        for f in asm_files:
            n = sum('__asm__' in l for l in text[f])
            o.write(f'\n== {f} ({n} lines)\n')
            for i, l in enumerate(text[f], 1):
                if '__asm__' in l: o.write(f'{i}:{l}\n')

    api = r'\b(vram_[a-z_]+|oam_[a-z_]+|ppu_[a-z_]+|pal_[a-z_]+|set_vram_update|flush_vram_update|scroll|split|music_[a-z]+|sfx_[a-z]+|pad_[a-z]+|delay|bank_[a-z]+|rand8|rand16|set_rand|nmi_set_callback|memfill|memcpy)\s*\('
    counts = {}
    for f in src:
        if f == './neslib.h': continue
        for l in text[f]:
            for m in re.finditer(api, l):
                counts[m.group(1)] = counts.get(m.group(1), 0) + 1
    with open(os.path.join(out, 'neslib_calls.txt'), 'w') as o:
        o.write('# neslib API usage in src/dev (excluding neslib.h itself)\n## Counts\n')
        for k, v in sorted(counts.items(), key=lambda kv: -kv[1]):
            o.write(f'{v:7d} {k}\n')
        o.write('\n## Call sites\n' + '\n'.join(grep(api)) + '\n')

    pats = ['0x2000', '0x23c0', '0x2007', '0x2c40', 'attr_table', 'upd_attr_table', 'VRAM_READ', 'MAP_CLEAR_LIST_ADDRESS',
            'bank_bg|bank_spr', 'ppu_system|ntsc', 'split', 'ZEROPAGE|zpsym', '__fastcall__', 'ptr1',
            'SCROLL_Y|SPRITE_ADJUST|TOP_ADJUST', 'GAME_AREA_', 'PAD_SELECT|PAD_START', 'oam_size']
    with open(os.path.join(out, 'nes_isms.txt'), 'w') as o:
        o.write('# NES-specific constructs that need an SMS decision, file:line\n')
        for p in pats:
            o.write(f'\n== /{p}/\n' + '\n'.join(grep(p)) + '\n')

    with open(os.path.join(out, 'plain_char.txt'), 'w') as o:
        o.write("# Declarations using plain 'char' (cc65: unsigned by default; sccz80: signed unless -unsigned)\n")
        for r in grep(r'(^|[^a-z_])char\b'):
            if not re.search(r'unsigned +char|signed +char', r): o.write(r + '\n')

    with open(os.path.join(out, 'hud.txt'), 'w') as o:
        o.write('# HUD-related code and config (what a per-game SMS HUD must replace)\n')
        for p in [r'hud_update|draw_game_frame|extra_hud_update|game_frame', r'_X\s+[0-9]|_Y\s+[0-9]', 'HS_INV_', r'p_t\s*\(']:
            o.write(f'\n== /{p}/\n' + '\n'.join(sorted(set(grep(p)))) + '\n')

    with open(os.path.join(out, 'examples_divergence.txt'), 'w') as o:
        o.write("# How far each example's dev/ engine has diverged from the src/dev template\n")
        o.write('# (files only in one side or with different content; assets/ and work/ ignored)\n')
        ex = os.path.join(repo, 'examples')
        skip = ('assets', 'work')
        def walk(base):
            r = set()
            for root, dirs, files in os.walk(base):
                dirs[:] = [d for d in dirs if d not in skip]
                for f in files:
                    if f.endswith(('.nes', '.chr', '.s', '.txt')): continue
                    r.add(os.path.relpath(os.path.join(root, f), base))
            return r
        tpl = walk(dev)
        for e in sorted(os.listdir(ex)):
            d = os.path.join(ex, e, 'dev')
            if not os.path.isdir(d): continue
            other = walk(d); n = len(tpl ^ other)
            for f in tpl & other:
                a = open(os.path.join(dev, f), 'rb').read().replace(b'\r', b'')
                b = open(os.path.join(d, f), 'rb').read().replace(b'\r', b'')
                if a != b: n += 1
            o.write(f'{e}: {n} differing files\n')

    with open(os.path.join(out, 'ram_vars.txt'), 'w') as o:
        o.write('# RAM variables: ram/zp.h and ram/bss.h declarations (rough size estimate input)\n')
        for name in ('zp.h', 'bss.h'):
            o.write(f'## {name}\n')
            for i, l in enumerate(rd(os.path.join(dev, 'ram', name)), 1):
                if re.match(r'^\s*(unsigned|signed|const|int|char)', l): o.write(f'{i}:{l}\n')
            o.write('\n')

    with open(os.path.join(out, 'source_sizes.txt'), 'w') as o:
        o.write('# Source size of the engine template\n')
        rows = sorted((len(text[f]), f) for f in src)
        for n, f in rows: o.write(f'{n:7d} {f}\n')
        o.write(f'{sum(n for n, _ in rows):7d} total\n')
    print('Inventory written to', out)
    return 0

if __name__ == '__main__':
    sys.exit(main())
