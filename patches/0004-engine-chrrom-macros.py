#!/usr/bin/env python3
"""Rewrite AGNES' CHR-ROM read sites to the CHR_* macros of chrrom_sms.h.
usage: 0004-engine-chrrom-macros.py <dev dir>
Touches engine/mapmods/map_renderer_complex.h, engine/enengine.h,
engine/hotspots.h, and adds the gp_chr pointer to ram/zp.h and the include
to definitions.h. Only lines following a bankswitch () are rewritten, so the
real VRAM accesses elsewhere are left alone. Idempotent."""
import re, sys, os
dev = sys.argv[1]
files = ["engine/mapmods/map_renderer_complex.h", "engine/enengine.h", "engine/hotspots.h"]
total = 0
for f in files:
    p = os.path.join(dev, f)
    if not os.path.exists(p): continue
    src = open(p, newline='').read()
    lines = src.split('\n'); out = []; since_bank = 99; n = 0
    for l in lines:
        since_bank += 1
        if 'bankswitch' in l: since_bank = 0
        l2 = l
        if since_bank <= 3:     # the address set-up always follows bankswitch () closely
            l2 = re.sub(r'vram_adr\s*\((.*)\);', r'CHR_SEEK (\1);', l2)
        l2 = re.sub(r'\b(rda|rdt)\s*=\s*VRAM_READ;\s*//\s*Dummy read\.', r'CHR_SKIP_DUMMY ();\t// Dummy read (NES only).', l2)
        l2 = l2.replace('VRAM_READ', 'CHR_READ')   # VRAM_READ only ever reads CHR-ROM data here
        if l2 != l: n += 1
        out.append(l2)
    open(p, 'w', newline='').write('\n'.join(out)); total += n
    print(f"{f}: {n} lines")
zp = os.path.join(dev, "ram/zp.h")
s = open(zp, newline='').read()
if 'gp_chr' not in s:
    s += "\n#ifdef __SMS__\nconst unsigned char *gp_chr;                // CHR-ROM data pointer (data banks on SMS)\n#endif\n"
    open(zp, 'w', newline='').write(s)
d = os.path.join(dev, "definitions.h")
s = open(d, newline='').read()
if 'chrrom_sms.h' not in s:
    s = s.replace('#define VRAM_READ', '#include "chrrom_sms.h"\n#define VRAM_READ', 1)
    open(d, 'w', newline='').write(s)
print("total", total, "lines rewritten")
