#!/usr/bin/env python3
"""sccz80 front-end compile probe for an AGNES dev/ folder (cross-platform).

Copies dev/ to a temporary folder, applies the minimum mechanical edits needed
to get past cc65-only syntax, then runs  zcc +sms -S  (C -> Z80 asm, sccz80 only).
The edits are for probing only - they do NOT produce a working game:
  1. cc65 "#pragma bssseg/dataseg (push,...)" lines commented out
  2. cc65 "#pragma zpsym" commented out
  3. "#define __asm__(...)" injected: swallows all 6502 inline asm
  4. -D__fastcall__=  (cc65 calling-convention keyword)

usage: sccz80_compile_probe.py <dev dir> <log file> [--keep-asm out.asm]
Needs zcc on PATH and ZCCCFG set (Windows: z88dk\\bin and z88dk\\lib\\config).
"""
import os, re, shutil, subprocess, sys, tempfile

def main():
    if len(sys.argv) < 3:
        print(__doc__); return 1
    src, log = sys.argv[1], os.path.abspath(sys.argv[2])
    keep = sys.argv[sys.argv.index('--keep-asm') + 1] if '--keep-asm' in sys.argv else None
    tmp = tempfile.mkdtemp(prefix='sccz80probe_')
    try:
        dev = os.path.join(tmp, 'dev')
        shutil.copytree(src, dev)
        game = os.path.join(dev, 'game.c')
        s = open(game, encoding='latin-1').read()
        s = re.sub(r'^(#pragma\s+(bssseg|dataseg)\s*\(push.*)$', r'// [probe] \1', s, flags=re.M)
        open(game, 'w', encoding='latin-1').write('#define __asm__(...)\n' + s)
        for root, _, files in os.walk(dev):
            for f in files:
                if f.endswith(('.h', '.c')):
                    p = os.path.join(root, f)
                    t = open(p, encoding='latin-1').read()
                    if '#pragma zpsym' in t:
                        open(p, 'w', encoding='latin-1').write(re.sub(r'^(#pragma\s+zpsym.*)$', r'// [probe] \1', t, flags=re.M))
        zcc = shutil.which('zcc') or shutil.which('zcc.exe')
        if not zcc:
            print('zcc not found on PATH'); return 1
        r = subprocess.run([zcc, '+sms', '-D__fastcall__=', '-S', 'game.c', '-o', 'game.asm'],
                           cwd=dev, capture_output=True, text=True)
        out = r.stdout + r.stderr
        open(log, 'w').write(out)
        asm = os.path.join(dev, 'game.asm')
        lines = sum(1 for _ in open(asm)) if os.path.exists(asm) else 0
        if keep and os.path.exists(asm):
            shutil.copy(asm, keep)
        print(f"rc={r.returncode} errors={out.count('error')} warnings={out.count('warning')} asm_lines={lines}")
        return 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

if __name__ == '__main__':
    sys.exit(main())
