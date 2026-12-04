#!/usr/bin/env python3
"""ab_test.py - play two builds of a game with the same random input and check
that their game state is the same on every game frame.

Used to check engine code rewritten in asm against the C it replaces
(ENEMS_MOVE_ASM): build the game with and without it, then

  python3 ab_test.py --smsshot ./smsshot --mode scroll \\
      ref.sms ref.map test.sms test.map out_dir

How it works:
- smsshot runs in game-frame mode (--sync _pad_poll): a frame is one pass
  through the game loop, so a build that is faster (lags less) still gets the
  same input on the same game frame.
- For each level (poking `level` on the level screen) and seed: random walking
  and shooting, enemies teleported to random places now and then, and at the
  end a "gallery": the player stands, turns and fires while enemies are put on
  his row (read from a first run of the reference build).
- All game RAM ($C000 to the end of the BSS) is recorded every game frame and
  compared.
  Not compared: pointers into ROM (they move when code changes size), the
  sound driver and the HAL vblank counters (they run in the interrupt, so a
  lag frame shifts them), and collide_in scratch.

The symbols it pokes and reads come from the .map files, so it is tied to
AGNES games (level, pry, en_x, en_y, pad_poll). Python 3, no modules needed.
"""
import argparse, bisect, gzip, os, random, re, subprocess, sys

IGNORE = ('ci_y0 ss_dst ss_entry_p _c_behs _c_map _c_pal_bg _c_pal_fg _spr_enems bk_ret hal_seg_c0 hal_seg_s1 hal_seg_c1 hal_seg_c2 _gp_ram ss_meta _spr_stream_meta _c_interactives _c_sec_room _c_sec_info hal_fade_row _gp_gen _gp_tmap _c_ts_tmaps _c_behs _spr_enems _c_pal_bg '
          '_c_pal_fg _c_map _c_locks _ingame_msg _hal_frame hal_rot_pos hal_rot_off hal_row_src _hal_slot2 '
          '__PSGlib_MusicStatus __PSGlib_SFXStatus '
          '_row_buf _rdb _sr_row _sr_room _sr_half _sr_k _sb_half _hud_ct _hud_icon _hud_val _olife _okeys _oammo _oobjs _okilled').split()   # HUD: drawn 1 frame later after a skipped frame
RAM_A, RAM_B = 0xC000, 0xCE0A

def symbols(mapf):
    d = {}
    for l in open(mapf):
        m = re.match(r'^(\S+)\s+=\s+\$([0-9A-F]+)', l)
        if m: d.setdefault(m.group(1), int(m.group(2), 16))
    return d

def bss_names(mapf):
    d = {}
    for l in open(mapf):
        m = re.match(r'^(\S+)\s+=\s+\$([0-9A-F]+)', l)
        if m and 'bss' in l and '__bss' not in m.group(1): d.setdefault(int(m.group(2), 16), m.group(1))
    return d

def ignored(mapf):
    s = symbols(mapf); out = set()
    for p in IGNORE:
        if p in s: out |= {s[p] - RAM_A, s[p] + 1 - RAM_A}
    # en_behptr: compiled enemies' program pointers, into ROM (they move with the code)
    for p, n in (('_row_buf', 128), ('bc_stack', 24), ('_rds16', 2), ('_rdb', 1), ('_rda', 1), ('_rdc', 1), ('_en_behptr', 12)):
        if p in s: out |= set(range(s[p] - RAM_A, s[p] + n - RAM_A))
    if '__PSGlib_MusicStart' in s and 'snd_sfx_rate' in s:
        out |= set(range(s['__PSGlib_MusicStart'] - RAM_A, s['snd_sfx_rate'] + 2 - RAM_A))
    # the sprite table shadow ($C000-$C0FF): what is shown, not game state
    out |= set(range(0, 0x100))
    # initialised data (HAL and sound driver state, after the BSS)
    if '__DATA_head' in s and '__DATA_END_tail' in s:
        out |= set(range(s['__DATA_head'] - RAM_A, s['__DATA_END_tail'] - RAM_A))
    return out

def run(a, rom, mapf, L, seed, pre, pry_override=None):
    """One run. Returns the path of the gzipped trace (or pry at the gallery start for a probe)."""
    s = symbols(mapf)
    rnd = random.Random(L * 100 + seed)
    FR = a.frames; G = FR - 700
    args = ['--poke', f'{s["_level"]:X}={L:x}@380', '--hold', '1@100-104', '--hold', '1@250-254', '--hold', '1@400-404']
    f = 460
    while f < G - 80:
        d = rnd.choice(['up', 'down', 'left', 'right']); n = rnd.randint(8, 70)
        args += ['--hold', f'{d}@{f}-{f+n}']
        if rnd.random() < 0.3:
            args += ['--hold', f'{rnd.choice(["up", "down", "left", "right"])}@{f}-{f+n//2}']
        for k in range(f, f + n, rnd.randint(6, 14)):
            args += ['--hold', f'{rnd.choice(["1", "2"])}@{k}-{k+2}']
        f += n + rnd.randint(0, 6)
    if '_en_rec' in s:      # one record per slot (EN_O_X = 2, EN_O_Y = 3)
        rs = (min(v for v in s.values() if v > s['_en_rec']) - s['_en_rec']) // a.slots
        exa = lambda sl: s['_en_rec'] + sl * rs + 2
        eya = lambda sl: s['_en_rec'] + sl * rs + 3
    else:                   # one array per field
        exa = lambda sl: s['_en_x'] + sl
        eya = lambda sl: s['_en_y'] + sl
    for k in range(10):
        fr = rnd.randint(600, FR - 100)
        for sl in range(a.slots):
            if rnd.random() < 0.6:
                args += ['--poke', f'{exa(sl):X}={rnd.randint(8,232):X}@{fr}', '--poke', f'{eya(sl):X}={rnd.randint(16,180):X}@{fr}']
    sync = ['--sync', f'{s["_pad_poll"]:X}']
    if pry_override is None:          # probe: where is the player when the gallery starts?
        p = s['_pry']
        subprocess.run([a.smsshot, rom, str(G), pre + '_probe'] + args + ['--trace', f'{p:X}-{p:X}', pre + '_probe.tr'] + sync,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        v = int(open(pre + '_probe.tr').read().split()[-1], 16)
        for x in (pre + '_probe.tr', pre + '_probe_ram.bin'): os.remove(x)
        return v
    for g in range(G, FR - 40, 40):
        args += ['--hold', f'{rnd.choice(["left", "right"])}@{g}-{g+2}']
        for k in range(g + 6, g + 40, 9): args += ['--hold', f'1@{k}-{k+1}']
    for k in range(4):
        fr = G + 20 + 150 * k
        for sl in range(a.slots):
            args += ['--poke', f'{exa(sl):X}={rnd.randint(16,224):X}@{fr}',
                     '--poke', f'{eya(sl):X}={max(16, min(176, pry_override + rnd.randint(-8, 4))):X}@{fr}']
    subprocess.run([a.smsshot, rom, str(FR), pre] + args + ['--trace', f'{RAM_A:X}-{RAM_B:X}', pre + '.tr'] + sync,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.remove(pre + '_ram.bin')
    subprocess.run(['gzip', '-f', pre + '.tr'])
    return pre + '.tr.gz'

def layout(ref_map, test_map):
    """For each RAM byte of the reference build, where it is in the test
    build: by symbol, so a variable added or moved in the test build doesn't
    shift the comparison. Bytes under no symbol keep their address."""
    def ramsyms(mapf):
        d = {}
        for l in open(mapf):
            m = re.match(r'^(\S+)\s+=\s+\$([0-9A-F]+)\s*;\s*addr', l)
            if m and RAM_A <= int(m.group(2), 16) < 0xE000 and not re.match(r'__.*_(head|tail)$', m.group(1)):
                d.setdefault(m.group(1), int(m.group(2), 16))
        return d
    r = ramsyms(ref_map); t = ramsyms(test_map)
    n = RAM_B - RAM_A + 1
    tm = list(range(n))
    addrs = sorted(set(r.values()))
    for name_, a0 in r.items():
        i = bisect.bisect_right(addrs, a0)
        size = (addrs[i] if i < len(addrs) else RAM_B + 1) - a0
        for k in range(size):
            j = a0 - RAM_A + k
            if 0 <= j < n:
                b = t[name_] - RAM_A + k if name_ in t else -1
                tm[j] = b if 0 <= b < n else -1
    return tm

def compare(ta, tb, ign, names, tm):
    ks = sorted(names)
    def name(ad):
        i = bisect.bisect_right(ks, ad) - 1
        return f'{names[ks[i]]}+{ad - ks[i]}' if i >= 0 else hex(ad)
    A = gzip.open(ta, 'rt').read().split('\n'); B = gzip.open(tb, 'rt').read().split('\n')
    for i, (x, y) in enumerate(zip(A, B)):
        if x == y or not x or not y: continue
        X = bytes.fromhex(x.split()[1]); Y = bytes.fromhex(y.split()[1])
        d = [j for j in range(len(X)) if tm[j] >= 0 and X[j] != Y[tm[j]] and j not in ign and tm[j] not in ign]
        if d: return f'game frame {i + 1}: ' + ', '.join(f'{name(RAM_A + j)} {X[j]} / {Y[tm[j]]}' for j in d[:8])
    if len(A) != len(B): return f'lengths {len(A)} / {len(B)}'
    return None

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('ref_rom'); ap.add_argument('ref_map'); ap.add_argument('test_rom'); ap.add_argument('test_map'); ap.add_argument('out')
    ap.add_argument('--smsshot', default='smsshot')
    ap.add_argument('--mode', choices=['flick', 'scroll'], default='flick', help='enemy slots: flick 3, scroll 6')
    ap.add_argument('--levels', default='0 1 2 3 4 5 6 7')
    ap.add_argument('--seeds', type=int, default=3)
    ap.add_argument('--frames', type=int, default=2400)
    a = ap.parse_args()
    a.slots = 6 if a.mode == 'scroll' else 3
    # Compare up to the end of the game's own RAM (sccz80's BSS) of the larger build
    global RAM_B
    RAM_B = max(RAM_B, max(symbols(m).get('__bss_compiler_tail', 0) for m in (a.ref_map, a.test_map)) - 1)
    os.makedirs(a.out, exist_ok=True)
    ign = ignored(a.ref_map) | ignored(a.test_map); names = bss_names(a.ref_map)   # both: HAL or sound data may sit at different places
    tm = layout(a.ref_map, a.test_map)
    bad = 0; n = 0
    for L in [int(x) for x in a.levels.split()]:
        for seed in range(a.seeds):
            pre = f'{a.out}/L{L}s{seed}'
            pry = run(a, a.ref_rom, a.ref_map, L, seed, pre)
            ta = run(a, a.ref_rom, a.ref_map, L, seed, pre + '_ref', pry)
            tb = run(a, a.test_rom, a.test_map, L, seed, pre + '_test', pry)
            r = compare(ta, tb, ign, names, tm); n += 1
            print(f'level {L + 1} seed {seed}: ' + ('same' if r is None else 'DIFFERENT at ' + r), flush=True)
            if r: bad += 1
    print(f'{n - bad} of {n} runs identical')
    sys.exit(1 if bad else 0)

if __name__ == '__main__':
    main()
