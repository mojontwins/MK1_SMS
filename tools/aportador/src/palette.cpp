// palette.cpp - Ver palette.h.
// Copyleft 2026 The Mojon Twins

#include "palette.h"
#include "app.h"
#include "behaviours.h"

#include <FL/Fl.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cstdio>

static const int SB = 16;
static const int GAP = 4;				// Separación entre tiles
static const int PAD = 6;				// Margen alrededor

PaletteCanvas::PaletteCanvas (int x, int y, int w, int h) : Fl_Widget (x, y, w, h) {}

int PaletteCanvas::columns () const {
	int tw = app.proj.tileW * app.palZoom;
	return std::max (1, (w () - 2 * PAD + GAP) / (tw + GAP));
}

static const int LABEL = 16;			// Alto del rótulo de cada strip

// Dónde va cada tile en la paleta (coordenadas del contenido): los del
// tileset, y con subtilesets, cada strip en sus propias filas con su rótulo.
void PaletteCanvas::layout (std::vector<Item> &items, std::vector<Label> &labels) const {
	Project &p = app.proj;
	items.clear (); labels.clear ();
	int tw = p.tileW * app.palZoom, th = p.tileH * app.palZoom, cols = columns ();
	int n = app.palTiles.count (), y = PAD;
	for (int t = 0; t < n; t ++)
		items.push_back ({t, PAD + (t % cols) * (tw + GAP), y + (t / cols) * (th + GAP)});
	y += ((n + cols - 1) / cols) * (th + GAP);
	if (p.subtilesets)
		for (size_t k = 0; k < p.strips.size () && k < Project::MAX_STRIPS; k ++) {
			labels.push_back ({(int) k, y + 2});
			y += LABEL;
			int sn = std::min (16, app.palStripTiles [k].count ());
			for (int i = 0; i < sn; i ++)
				items.push_back ({Project::STRIP_CODE + 16 * (int) k + i, PAD + (i % cols) * (tw + GAP), y + (i / cols) * (th + GAP)});
			y += ((sn + cols - 1) / cols) * (th + GAP);
		}
	contentH = y + PAD;
}

int PaletteCanvas::contentHeight () const {
	std::vector<Item> items; std::vector<Label> labels;
	layout (items, labels);
	return contentH;
}

int PaletteCanvas::tileAt (int mx, int my) const {
	int tw = app.proj.tileW * app.palZoom, th = app.proj.tileH * app.palZoom;
	int px = mx - x (), py = my - y () + sy;
	std::vector<Item> items; std::vector<Label> labels;
	layout (items, labels);
	for (auto &it : items)
		if (px >= it.x && px < it.x + tw && py >= it.y && py < it.y + th) return it.code;
	return -1;
}

void PaletteCanvas::draw () {
	Project &p = app.proj;
	int n = app.palTiles.prepare (p, p.tileset (), app.palZoom);
	for (size_t k = 0; k < p.strips.size () && k < Project::MAX_STRIPS; k ++) app.palStripTiles [k].prepare (p, &p.strips [k].img, app.palZoom);
	int tw = p.tileW * app.palZoom, th = p.tileH * app.palZoom;
	fl_push_clip (x (), y (), w (), h ());
	fl_color (fl_rgb_color (30, 30, 36));
	fl_rectf (x (), y (), w (), h ());
	std::vector<Item> items; std::vector<Label> labels;
	layout (items, labels);
	fl_font (FL_HELVETICA, 11);
	for (auto &l : labels) {
		char b [96];
		snprintf (b, sizeof b, "Strip %d: %s", l.strip, p.strips [l.strip].img.name.c_str ());
		fl_color (fl_rgb_color (200, 200, 120));
		fl_draw (b, x () + PAD, y () + l.y - sy, w () - 2 * PAD, LABEL - 2, FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
	}
	for (auto &it : items) {
		int tx = x () + it.x, ty = y () + it.y - sy;
		if (ty + th < y () || ty > y () + h ()) continue;
		if (it.code >= Project::STRIP_CODE) {
			int k = (it.code - Project::STRIP_CODE) / 16, i = (it.code - Project::STRIP_CODE) % 16;
			app.palStripTiles [k].draw (i, tx, ty);
		} else {
			app.palTiles.draw (it.code, tx, ty);
			if (p.subtilesets && it.code >= 32 && it.code <= 47) {
				// El strip de objetos: no se pinta en el mapa
				fl_color (fl_rgb_color (90, 90, 90));
				fl_line (tx, ty, tx + tw - 1, ty + th - 1);
			}
		}
		if (app.showBehs) behaviours::drawBeh (p.behOfCode (it.code), tx, ty, tw, th);
		if (it.code == app.curTile) {
			fl_color (fl_rgb_color (255, 200, 0));
			fl_rect (tx - 2, ty - 2, tw + 4, th + 4);
			fl_rect (tx - 3, ty - 3, tw + 6, th + 6);
		} else if (it.code == hover) {
			fl_color (FL_WHITE);
			fl_rect (tx - 2, ty - 2, tw + 4, th + 4);
		}
	}
	if (n == 0) {
		fl_color (FL_GRAY);
		fl_font (FL_HELVETICA, 12);
		fl_draw ("Sin tileset.\nArchivo > Importar tileset", x (), y (), w (), 60, FL_ALIGN_CENTER | FL_ALIGN_WRAP);
	}
	fl_pop_clip ();
}

int PaletteCanvas::handle (int e) {
	switch (e) {
		case FL_ENTER: return 1;
		case FL_LEAVE: hover = -1; redraw (); return 1;
		case FL_MOVE: {
			int t = tileAt (Fl::event_x (), Fl::event_y ());
			if (t != hover) {
				hover = t;
				char b [160];
				if (t >= Project::STRIP_CODE)
					snprintf (b, sizeof b, "Paleta: strip %d, tile %d (en el mapa, el %d; comportamiento %d; clic derecho para cambiarlo)",
					          (t - Project::STRIP_CODE) / 16, (t - Project::STRIP_CODE) % 16, 16 + (t - Project::STRIP_CODE) % 16, app.proj.behOfCode (t));
				else if (t >= 0) snprintf (b, sizeof b, "Paleta: tile nº %d (comportamiento %d; clic derecho para cambiarlo)   ·   Tile actual: %d", t, app.proj.behs [t], app.curTile);
				else snprintf (b, sizeof b, "Tile actual: %d", app.curTile);
				app.setHud (b);
				redraw ();
			}
			return 1;
		}
		case FL_PUSH: {
			int t = tileAt (Fl::event_x (), Fl::event_y ());
			if (t < 0) return 1;
			// Derecho: su comportamiento
			if (Fl::event_button () == FL_RIGHT_MOUSE) {
				if (t >= Project::STRIP_CODE) behaviours::editStripTile ((t - Project::STRIP_CODE) / 16, (t - Project::STRIP_CODE) % 16);
				else behaviours::editTile (t);
				return 1;
			}
			app.curTile = t;
			app.redrawAll ();
			return 1;
		}
		case FL_MOUSEWHEEL: {
			if (Fl::event_state (FL_CTRL)) {
				int z = app.palZoom + (Fl::event_dy () < 0 ? 1 : -1);
				if (z >= 1 && z <= 4) { app.palZoom = z; app.redrawAll (); }
				return 1;
			}
			((PaletteArea *) parent ())->scrollTo (sy + Fl::event_dy () * (app.proj.tileH * app.palZoom + GAP));
			return 1;
		}
	}
	return Fl_Widget::handle (e);
}

PaletteArea::PaletteArea (int x, int y, int w, int h) : Fl_Group (x, y, w, h) {
	canvas = new PaletteCanvas (x, y, w - SB, h);
	vs = new Fl_Scrollbar (x + w - SB, y, SB, h);
	vs->callback ([] (Fl_Widget *, void *d) {
		PaletteArea *a = (PaletteArea *) d;
		a->scrollTo (a->vs->value ());
	}, this);
	end ();
	resizable (canvas);
}

void PaletteArea::resize (int x, int y, int w, int h) {
	Fl_Widget::resize (x, y, w, h);
	canvas->resize (x, y, w - SB, h);
	vs->resize (x + w - SB, y, SB, h);
	scrollTo (canvas->sy);
}

void PaletteArea::scrollTo (int y) {
	int ch = canvas->contentHeight ();
	y = std::max (0, std::min (y, ch - canvas->h ()));
	canvas->sy = y;
	updateScrollbar ();
	canvas->redraw ();
}

void PaletteArea::updateScrollbar () {
	vs->value (canvas->sy, canvas->h (), 0, std::max (canvas->contentHeight (), canvas->h ()));
	vs->linesize (app.proj.tileH * app.palZoom + GAP);
}
