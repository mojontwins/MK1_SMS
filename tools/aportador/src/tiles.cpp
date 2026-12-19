// tiles.cpp - Ver tiles.h. También decodifica los PNG (decodeTileset).
// Copyleft 2026 The Mojon Twins

#include "tiles.h"

#include <FL/Fl.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_draw.H>

#include <cstdio>

bool decodeTileset (Tileset &ts, std::string &err) {
	Fl_PNG_Image img (nullptr, ts.png.data (), (int) ts.png.size ());
	if (img.fail () || img.w () <= 0 || img.h () <= 0) { err = "no es un PNG válido"; return false; }
	int d = img.d (), ld = img.ld () ? img.ld () : img.w () * d;
	const unsigned char *px = (const unsigned char *) img.data () [0];
	ts.imgW = img.w (); ts.imgH = img.h ();
	ts.rgb.assign (ts.imgW * ts.imgH * 3, 0);
	for (int y = 0; y < ts.imgH; y ++)
		for (int x = 0; x < ts.imgW; x ++) {
			const unsigned char *s = px + y * ld + x * d;
			unsigned char *o = &ts.rgb [(y * ts.imgW + x) * 3];
			if (d >= 3) {
				// Con alfa, lo transparente se ve negro
				bool clear = d == 4 && s [3] < 128;
				o [0] = clear ? 0 : s [0]; o [1] = clear ? 0 : s [1]; o [2] = clear ? 0 : s [2];
			} else {
				bool clear = d == 2 && s [1] < 128;
				o [0] = o [1] = o [2] = clear ? 0 : s [0];
			}
		}
	static unsigned rev = 0;
	ts.revision = ++ rev;
	return true;
}

void TileImages::clear () {
	for (auto *i : imgs) delete i;
	imgs.clear ();
	data.clear ();
}

int TileImages::prepare (const Project &p, const Tileset *ts, int z) {
	if (ts == src && ts && ts->revision == revision && z == zoom && p.tileW == tileW && p.tileH == tileH)
		return count ();
	clear ();
	src = ts; zoom = z; tileW = p.tileW; tileH = p.tileH;
	tw = p.tileW * z; th = p.tileH * z;
	if (!ts) { revision = 0; return 0; }
	revision = ts->revision;
	// Ancho de un tile en el PNG (la mitad si los pixels son dobles)
	int sw = ts->doubleWidth ? p.tileW / 2 : p.tileW;
	if (sw < 1) sw = 1;
	int cols = ts->imgW / sw, rows = ts->imgH / p.tileH;
	int n = cols * rows;
	if (n > 256) n = 256;			// Un mapa tiene 256 tiles como mucho
	data.resize (n);
	for (int t = 0; t < n; t ++) {
		int ox = (t % cols) * sw, oy = (t / cols) * p.tileH;
		auto &d = data [t];
		d.resize (tw * th * 3);
		for (int y = 0; y < th; y ++) {
			int sy = oy + y / z;
			for (int x = 0; x < tw; x ++) {
				// Al zoom, y otra vez a la mitad si los pixels son dobles
				int sx = ox + (ts->doubleWidth ? x / (2 * z) : x / z);
				const unsigned char *s = &ts->rgb [(sy * ts->imgW + sx) * 3];
				unsigned char *o = &d [(y * tw + x) * 3];
				o [0] = s [0]; o [1] = s [1]; o [2] = s [2];
			}
		}
		imgs.push_back (new Fl_RGB_Image (d.data (), tw, th, 3));
	}
	return n;
}

void TileImages::draw (int t, int x, int y) const {
	if (t >= 0 && t < (int) imgs.size ()) {
		imgs [t]->draw (x, y);
		return;
	}
	// Un tile que el tileset no tiene: rayado con el número
	fl_color (fl_rgb_color (80, 0, 80));
	fl_rectf (x, y, tw, th);
	fl_color (fl_rgb_color (255, 0, 255));
	fl_rect (x, y, tw, th);
	if (tw >= 16) {
		char b [8]; snprintf (b, sizeof b, "%d", t);
		fl_font (FL_HELVETICA, tw >= 32 ? 12 : 9);
		fl_draw (b, x, y, tw, th, FL_ALIGN_CENTER);
	}
}
