# fmp_update.py - brings a Mappy project (.fmp) up to date with its exported
# map (.MAP) and the tileset picture the SMS build uses.
#
#   python fmp_update.py levelNN.fmp levelNN.MAP ../gfx/tsN.png
#
# * The map in the .fmp becomes the one in the .MAP (one byte per tile,
#   metatile + 1, as Mappy exports it and the build reads it: fixmappy).
# * The .fmp's blocks become the metatiles of tsN.png (16 x 16 pixels each,
#   left to right, top to bottom; 16 x 3 = 48), so Mappy shows the SMS art.
#   Block 0 (Mappy's empty block) is kept.
#
# Run it after redrawing a tileset, so the maps are edited with the new art.
# Needs Python 3 and Pillow (pip install pillow).

import struct, sys
from PIL import Image

def chunks (d):
	out = []; p = 12
	while p < len (d):
		n = d [p:p + 4]; l = struct.unpack ('>I', d [p + 4:p + 8]) [0]
		out.append ([n, bytearray (d [p + 8:p + 8 + l])]); p += 8 + l
	return out

def main ():
	if len (sys.argv) != 4:
		print ('usage: fmp_update.py map.fmp map.MAP tileset.png'); sys.exit (1)
	fmp, mapf, png = sys.argv [1:]
	d = open (fmp, 'rb').read ()
	if d [:4] != b'FORM' or d [8:12] != b'FMAP': print ('not a Mappy .fmp'); sys.exit (1)
	ch = chunks (d)
	get = lambda n: next (c for c in ch if c [0] == n)
	hd = get (b'MPHD') [1]
	w, h = struct.unpack ('<HH', hd [4:8])
	bw, bh, depth, strsize = struct.unpack ('<HHHH', hd [12:20])
	if (bw, bh, depth, strsize) != (16, 16, 24, 32): print ('expected 16 x 16 blocks, 24 bits'); sys.exit (1)

	m = open (mapf, 'rb').read ()
	if len (m) != w * h: print ('%s: %d bytes, the .fmp map is %d x %d' % (mapf, len (m), w, h)); sys.exit (1)

	im = Image.open (png).convert ('RGB')
	cols = im.size [0] // 16; n = cols * (im.size [1] // 16)
	if max (m) > n: print ('warning: the map uses metatile %d, the picture has %d' % (max (m) - 1, n))

	# Blocks: 0 = Mappy's empty block (kept), 1..n = metatiles 0..n-1
	gfx = get (b'BGFX') [1] [:768]
	bk = get (b'BKDT') [1] [:32]
	for t in range (n):
		x0 = (t % cols) * 16; y0 = (t // cols) * 16
		gfx += bytes (c for y in range (16) for x in range (16) for c in im.getpixel ((x0 + x, y0 + y)))
		bk += struct.pack ('<I', (t + 1) * 768) + bytes (28)
	get (b'BGFX') [1] = gfx
	get (b'BKDT') [1] = bk
	hd [20:24] = struct.pack ('<HH', n + 1, n + 1)		# block structures, block graphics

	get (b'BODY') [1] = bytearray (struct.pack ('<%dh' % len (m), *[v * 32 for v in m]))

	out = b''.join (c [0] + struct.pack ('>I', len (c [1])) + bytes (c [1]) for c in ch)
	open (fmp, 'wb').write (b'FORM' + struct.pack ('>I', len (out) + 4) + b'FMAP' + out)
	print ('%s: %d x %d tiles, %d blocks' % (fmp, w, h, n))

main ()
