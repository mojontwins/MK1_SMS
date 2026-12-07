# Espitene: one-off conversion of the NES art to the SMS sources in gfx/.
# Run from gfx/nes (python3 nes2sms.py). Needs Pillow.
#
# Writes:
#   ../tsN.png             each tileset as the game shows it (NES CHR + tmaps +
#                          the level's palette), 16 x 2 metatiles
#   ../remap_bg_*.png      background palette variants (row 0 = colour in the
#                          tileset picture, row 1 = colour in the variant)
#   ../remap_spr_*.png     sprite palette variants of ss.png (palss0 colours)
#
# The NES picked one of 4 subpalettes per metatile / sprite; the SMS has one
# 16 colour palette for the background and one for the sprites, so a variant
# is a colour to colour remap. When one colour becomes two different ones in
# the variant (it was in two subpalettes), the most used wins (reported).

import re
from PIL import Image

def nes_rgb ():
	p = Image.open ('fullnespal.png').convert ('RGB')
	return [p.getpixel ((x * 8 + 4, y * 8 + 4)) for y in range (4) for x in range (16)]

NES = nes_rgb ()

def c_arrays (fn):
	t = open (fn).read ()
	out = {}
	for m in re.finditer (r'const unsigned char (\w+)\s*\[\]\s*=\s*\{([^}]*)\}', t):
		out [m.group (1)] = [int (v, 0) for v in re.findall (r'0x[0-9a-fA-F]+|\d+', m.group (2))]
	return out

PALS = c_arrays ('palettes.h')
TD = c_arrays ('tiledata.h')
CHR = open ('tileset0.chr', 'rb').read ()

def pal_rgb (name):
	return [NES [v & 0x3f] for v in PALS [name]]

def chr_pixel (tile, x, y, base = 0):
	o = base + tile * 16
	lo = CHR [o + y]; hi = CHR [o + 8 + y]
	return ((lo >> (7 - x)) & 1) | (((hi >> (7 - x)) & 1) << 1)

def render_ts (ts, pal):
	tm = TD [ts + '_tmaps']; pl = TD [ts + '_pals']; rgb = pal_rgb (pal)
	n = len (pl)
	im = Image.new ('RGB', (256, 32), rgb [0])
	idx = {}				# (x, y) -> (subpal, colour index)
	for m in range (n):
		mx = (m & 15) * 16; my = (m >> 4) * 16
		for q in range (4):
			t = tm [m * 4 + q]; qx = mx + (q & 1) * 8; qy = my + (q >> 1) * 8
			for y in range (8):
				for x in range (8):
					c = chr_pixel (t, x, y)
					s = pl [m] & 3
					im.putpixel ((qx + x, qy + y), rgb [s * 4 + c] if c else rgb [0])
					idx [(qx + x, qy + y)] = (s, c)
	return im, idx

def remap (pairs, name, out):
	# pairs: list of (from_rgb, to_rgb), one per pixel
	votes = {}
	for a, b in pairs:
		votes.setdefault (a, {}).setdefault (b, 0)
		votes [a][b] += 1
	frm = []; to = []
	for a, d in votes.items ():
		b = max (d, key = d.get)
		if len (d) > 1:
			print ('  %s: %s -> %s (also %s)' % (name, a, b, [k for k in d if k != b]))
		if a != b:
			frm.append (a); to.append (b)
	if not frm:
		frm = [(0, 0, 0)]; to = [(0, 0, 0)]
	im = Image.new ('RGB', (len (frm), 2))
	for i in range (len (frm)):
		im.putpixel ((i, 0), frm [i]); im.putpixel ((i, 1), to [i])
	im.save (out)

# Tilesets: picture with the base palette, variants as remaps. Everything
# is in SMS colours (2 bits a channel). Pixels with the same colour that the
# variants turn into different colours get distinct colours (the nearest
# unused SMS colour), so every variant is a plain remap.

def snap (c):
	return tuple (((v + 42) // 85) * 85 for v in c)

ALL_SMS = [(r * 85, g * 85, b * 85) for r in range (4) for g in range (4) for b in range (4)]

def cdist (a, b):
	return 3 * (a [0] - b [0]) ** 2 + 4 * (a [1] - b [1]) ** 2 + 2 * (a [2] - b [2]) ** 2

# Worlds 2 and 4 (and the final boss, ts4) cycle the colours of NES
# subpalette 3 (my/effects.h): in those tilesets they get colours of their
# own, listed at the end so my/extra_inits.h can find them.
CYCLING = ['ts2', 'ts4', 'ts4b']

TILESETS = [
	('ts0', 'palts0', []),
	('ts1', 'palts1', []),
	('ts2', 'palts2', ['palts2a']),
	('ts3', 'palts3', ['palts3a']),
	('ts4', 'palts4', ['palts4a', 'palts5c']),
	('ts4b', 'palts4', []),
	('ts5', 'palts5', ['palts5a']),
	('ts5b', 'palts5b', []),
]
for ts, base, variants in TILESETS:
	im, idx = render_ts (ts, base)
	brgb = [snap (c) for c in pal_rgb (base)]
	vrgbs = [[snap (c) for c in pal_rgb (v)] for v in variants]
	key = {}
	for (x, y), (s, c) in idx.items ():
		k = s * 4 + c if c else 0
		key [(x, y)] = (brgb [k],) + tuple (vr [k] for vr in vrgbs) + (k if ts in CYCLING and s == 3 and c else 0,)
	count = {}
	for k in key.values (): count [k] = count.get (k, 0) + 1
	colour = {}; used = set ()
	for k in sorted (count, key = lambda k: -count [k]):
		if k [0] not in used:
			colour [k] = k [0]
		else:
			colour [k] = min ((c for c in ALL_SMS if c not in used), key = lambda c: cdist (c, k [0]))
			print ('  %s: %s split as %s (variants %s)' % (ts, k [0], colour [k], k [1:]))
		used.add (colour [k])
	out = Image.new ('RGB', (256, 48), brgb [0])	# 16 x 3 metatiles (row 3 free)
	for (x, y), k in key.items ():
		out.putpixel ((x, y), colour [k])
	out.save ('../%s.png' % ts)
	print ('%s: %d metatiles, %d colours' % (ts, len (TD [ts + '_pals']), len (used)))
	if ts in CYCLING:
		cyc = {}
		for k, c in colour.items ():
			if k [-1]: cyc [k [-1]] = c
		print ('  %s cycling colours (NES 13, 14, 15): %s' % (ts, ', '.join ('0x%02X' % ((c [0] // 85) | ((c [1] // 85) << 2) | ((c [2] // 85) << 4)) for n, c in sorted (cyc.items ()))))
	for i, v in enumerate (variants):
		frm = []; to = []
		for k, c in colour.items ():
			if c != k [1 + i]:
				frm.append (c); to.append (k [1 + i])
		r = Image.new ('RGB', (max (1, len (frm)), 2))
		for j in range (len (frm)):
			r.putpixel ((j, 0), frm [j]); r.putpixel ((j, 1), to [j])
		r.save ('../remap_bg_%s_%s.png' % (ts, v [5:]))

# Sprites: ss.png is drawn in palss0. Remaps from the subpalette of every
# sprite tile (spritedata.h: x, y, tile, attr, ...)
SPR = c_arrays ('spritedata.h')
use = {}
for name, d in SPR.items ():
	if not name.startswith ('ss'): continue
	i = 0
	while i + 3 < len (d) and d [i] != 0x80:
		use [d [i + 3] & 3] = use.get (d [i + 3] & 3, 0) + 1
		i += 4
base = pal_rgb ('palss0')
for v in ['palss0a', 'palss1', 'palss2']:
	vrgb = pal_rgb (v); pairs = []
	for s, n in use.items ():
		for c in range (1, 4):
			pairs += [(base [s * 4 + c], vrgb [s * 4 + c])] * n
	remap (pairs, v, '../remap_spr_%s.png' % v [5:])
print ('sprite subpalettes used:', use)

# Fonts of the title, cutscenes and text screens: the NES font CHR (font1:
# the cutscene bank, tileset1.chr; the game font: tileset0.chr) drawn with
# subpalette 0 of the palette the NES showed them with.
def render_font (chrfile, pal, out):
	data = open (chrfile, 'rb').read ()
	rgb = pal_rgb (pal)
	im = Image.new ('RGB', (256, 16))
	for t in range (64):
		for y in range (8):
			lo = data [t * 16 + y]; hi = data [t * 16 + 8 + y]
			for x in range (8):
				c = ((lo >> (7 - x)) & 1) | (((hi >> (7 - x)) & 1) << 1)
				im.putpixel (((t & 31) * 8 + x, (t >> 5) * 8 + y), rgb [c])
	im.save (out)

render_font ('tileset1.chr', 'paltstitle', '../font_title.png')
render_font ('tileset1.chr', 'palcuts0', '../font_cuts.png')
render_font ('tileset0.chr', 'paltstitle', '../font_text.png')
