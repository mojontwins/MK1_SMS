// mapview.cpp - Ver mapview.h.
// Copyleft 2026 The Mojon Twins
//
// Ratón: botón izquierdo pinta con el tile actual; el derecho borra (pone el
// tile 0); ALT + izquierdo coge el tile que hay debajo; el central (o ESPACIO + izquierdo) arrastra la vista. La
// rueda mueve la vista (con MAYÚSCULAS, de lado; con CTRL, cambia el zoom).
// Teclado: los cursores saltan de pantalla en pantalla.

#include "mapview.h"
#include "app.h"
#include "behaviours.h"
#include "edit.h"
#include "ponedor.h"

#include <FL/Fl.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cstdio>
#include <cstring>

static const int SB = 16;				// Grosor de las barras de scroll

// Colores
static const Fl_Color C_BACK   = fl_rgb_color (40, 40, 48);
static const Fl_Color C_SCREEN = fl_rgb_color (255, 200, 0);
static const Fl_Color C_GRID   = fl_rgb_color (110, 110, 130);
static const Fl_Color C_HOVER  = FL_WHITE;

MapCanvas::MapCanvas (int x, int y, int w, int h) : Fl_Widget (x, y, w, h) {}

bool MapCanvas::tileAt (int mx, int my, int &tx, int &ty) const {
	int tw = app.proj.tileW * app.mapZoom, th = app.proj.tileH * app.mapZoom;
	int px = mx - x () + sx, py = my - y () + sy;
	if (px < 0 || py < 0) return false;
	tx = px / tw; ty = py / th;
	return tx < app.proj.widthTiles () && ty < app.proj.heightTiles ();
}

void MapCanvas::draw () {
	Project &p = app.proj;
	int z = app.mapZoom;
	app.mapTiles.prepare (p, p.tileset (), z);
	for (size_t k = 0; k < p.strips.size () && k < Project::MAX_STRIPS; k ++) app.stripTiles [k].prepare (p, &p.strips [k].img, z);
	int tw = p.tileW * z, th = p.tileH * z;
	int mw = p.widthTiles () * tw, mh = p.heightTiles () * th;

	fl_push_clip (x (), y (), w (), h ());
	fl_color (C_BACK);
	fl_rectf (x (), y (), w (), h ());

	// Los tiles que se ven
	// (el scroll puede ser negativo: hay margen alrededor del mapa)
	int x0 = std::max (0, sx / tw), y0 = std::max (0, sy / th);
	int x1 = std::min (p.widthTiles () - 1, (sx + w ()) / tw);
	int y1 = std::min (p.heightTiles () - 1, (sy + h ()) / th);
	for (int ty = y0; ty <= y1; ty ++)
		for (int tx = x0; tx <= x1; tx ++)
			drawMapTile (p.screenOf (tx, ty), p.tile (tx, ty), x () + tx * tw - sx, y () + ty * th - sy);
	if (app.showBehs)
		for (int ty = y0; ty <= y1; ty ++)
			for (int tx = x0; tx <= x1; tx ++)
				behaviours::drawBeh (p.behOf (p.screenOf (tx, ty), p.tile (tx, ty)), x () + tx * tw - sx, y () + ty * th - sy, tw, th);

	// Rejilla de tiles
	if (app.grid) {
		fl_color (C_GRID);
		fl_line_style (FL_DOT, 1);
		for (int tx = x0; tx <= x1 + 1; tx ++) {
			int lx = x () + tx * tw - sx;
			fl_line (lx, y () + std::max (0, -sy), lx, y () + std::min (h (), mh - sy));
		}
		for (int ty = y0; ty <= y1 + 1; ty ++) {
			int ly = y () + ty * th - sy;
			fl_line (x () + std::max (0, -sx), ly, x () + std::min (w (), mw - sx), ly);
		}
		fl_line_style (0);
	}

	// Límites de las pantallas, y su número
	int sw = p.scrW * tw, sh = p.scrH * th;
	fl_color (C_SCREEN);
	fl_line_style (FL_SOLID, z >= 2 ? 2 : 1);
	for (int i = 0; i <= p.mapW; i ++) {
		int lx = x () + i * sw - sx;
		if (lx >= x () - 2 && lx <= x () + w () + 2) fl_line (lx, y () - sy, lx, y () + mh - sy);
	}
	for (int i = 0; i <= p.mapH; i ++) {
		int ly = y () + i * sh - sy;
		if (ly >= y () - 2 && ly <= y () + h () + 2) fl_line (x () - sx, ly, x () + mw - sx, ly);
	}
	fl_line_style (0);
	if (app.screenNumbers) {
		fl_font (FL_HELVETICA_BOLD, 12);
		for (int j = 0; j < p.mapH; j ++)
			for (int i = 0; i < p.mapW; i ++) {
				int lx = x () + i * sw - sx, ly = y () + j * sh - sy;
				if (lx + sw < x () || ly + sh < y () || lx > x () + w () || ly > y () + h ()) continue;
				char b [16]; snprintf (b, sizeof b, " %d ", j * p.mapW + i);
				int bw = (int) fl_width (b), bh = 15;
				fl_color (fl_rgb_color (0, 0, 0));
				fl_rectf (lx + 3, ly + 3, bw, bh);
				fl_color (C_SCREEN);
				fl_draw (b, lx + 3, ly + 3 + bh - 4);
			}
	}

	// Las casillas que señala el comprobador
	if (behaviours::hasMarks ()) {
		fl_color (fl_rgb_color (255, 30, 30));
		fl_line_style (FL_SOLID, 3);
		for (auto &c : behaviours::marked ())
			fl_rect (x () + c.first * tw - sx + 1, y () + c.second * th - sy + 1, tw - 2, th - 2);
		fl_line_style (0);
	}

	// La selección y lo que se va a pegar
	if (app.mode == App::MAP) {
		drawSelection (tw, th);
		if (app.pasting) drawPastePreview (tw, th);
	}

	// Enemigos y hotspots
	if (app.mode == App::PONEDOR || app.showObjects)
		ponedor::draw (x () - sx, y () - sy, tw, th, hoverX, hoverY);

	// El tile bajo el ratón
	if (hoverX >= 0) {
		fl_color (C_HOVER);
		fl_rect (x () + hoverX * tw - sx, y () + hoverY * th - sy, tw, th);
	}
	fl_pop_clip ();
}

// Las casillas seleccionadas: rayadas, con un borde alrededor
void MapCanvas::drawSelection (int tw, int th) {
	if (!edit::hasSelection ()) return;
	Project &p = app.proj;
	int x0 = std::max (0, sx / tw), y0 = std::max (0, sy / th);
	int x1 = std::min (p.widthTiles () - 1, (sx + w ()) / tw);
	int y1 = std::min (p.heightTiles () - 1, (sy + h ()) / th);
	Fl_Color c = fl_rgb_color (0, 220, 255);
	for (int ty = y0; ty <= y1; ty ++)
		for (int tx = x0; tx <= x1; tx ++) {
			if (!edit::selected (tx, ty)) continue;
			int cx = x () + tx * tw - sx, cy = y () + ty * th - sy;
			// Rayas en diagonal
			fl_push_clip (cx, cy, tw, th);
			fl_color (c);
			int step = std::max (4, tw / 4);
			for (int d = -th; d < tw; d += step) fl_line (cx + d, cy + th, cx + d + th, cy);
			fl_pop_clip ();
			// Borde donde la vecina no está seleccionada
			fl_line_style (FL_SOLID, 2);
			if (!edit::selected (tx - 1, ty)) fl_line (cx, cy, cx, cy + th - 1);
			if (!edit::selected (tx + 1, ty)) fl_line (cx + tw - 1, cy, cx + tw - 1, cy + th - 1);
			if (!edit::selected (tx, ty - 1)) fl_line (cx, cy, cx + tw - 1, cy);
			if (!edit::selected (tx, ty + 1)) fl_line (cx, cy + th - 1, cx + tw - 1, cy + th - 1);
			fl_line_style (0);
		}
}

// Lo que se va a pegar, en el ratón (esquina de arriba a la izquierda)
void MapCanvas::drawPastePreview (int tw, int th) {
	if (hoverX < 0) return;
	const edit::Clip &c = edit::clipboard ();
	for (int j = 0; j < c.h; j ++)
		for (int i = 0; i < c.w; i ++) {
			int t = c.tiles [j * c.w + i];
			if (t < 0) continue;
			int px = hoverX + i, py = hoverY + j;
			int scr = (px < app.proj.widthTiles () && py < app.proj.heightTiles ()) ? app.proj.screenOf (px, py) : 0;
			drawMapTile (scr, t, x () + px * tw - sx, y () + py * th - sy);
		}
	fl_color (FL_WHITE);
	fl_line_style (FL_DASH, 2);
	fl_rect (x () + hoverX * tw - sx, y () + hoverY * th - sy, c.w * tw, c.h * th);
	fl_line_style (0);
}

// Un tile del mapa: los 16-31 de una pantalla con strip, del strip
void MapCanvas::drawMapTile (int scr, int t, int px, int py) {
	int k = app.proj.stripFor (scr, t);
	if (k >= 0) app.stripTiles [k].draw (t - 16, px, py);
	else app.mapTiles.draw (t, px, py);
}

void MapCanvas::paint (int tx, int ty, int t) {
	if (tx == lastPaintX && ty == lastPaintY) return;
	lastPaintX = tx; lastPaintY = ty;
	Project &p = app.proj;
	if (p.subtilesets) {
		// t es el tile actual: un tile del tileset, o STRIP_CODE + 16 * k + i
		// para el tile i del strip k, que en el mapa es el 16 + i y deja la
		// pantalla con el strip k (si puede)
		int scr = p.screenOf (tx, ty);
		if (t >= 32 && t <= 47) { app.setHud ("Los tiles 32-47 son el strip de objetos: no van en el mapa"); return; }
		if (t >= Project::STRIP_CODE) {
			int k = (t - Project::STRIP_CODE) / 16;
			if (k >= (int) p.strips.size ()) return;
			if (p.screenStrip [scr] != k) {
				if (p.screenStrip [scr] >= 0 && p.screenUsesStrip (scr, tx, ty)) {
					char b [220];
					snprintf (b, sizeof b, "La pantalla %d usa el strip %d (%s): este tile es del strip %d (cámbialo en Mapa > Strips > Strip de una pantalla)",
					          scr, p.screenStrip [scr], p.strips [p.screenStrip [scr]].img.name.c_str (), k);
					app.setHud (b);
					return;
				}
				p.screenStrip [scr] = k;
				app.modified ();
				redraw ();
			}
			t = 16 + (t - Project::STRIP_CODE) % 16;
		} else if (t > 47) {
			app.setHud ("Con subtilesets el mapa solo lleva los tiles 0-31 del tileset y los de los strips");
			return;
		}
	} else if (t >= Project::STRIP_CODE) return;
	if (p.tile (tx, ty) == t) return;
	p.setTile (tx, ty, (uint8_t) t);
	app.modified ();
	redraw ();
}

void MapCanvas::updateHud () {
	Project &p = app.proj;
	char b [256];
	if (hoverX < 0) {
		snprintf (b, sizeof b, "Mapa de %d x %d pantallas de %d x %d tiles   ·   Tile actual: %d",
		          p.mapW, p.mapH, p.scrW, p.scrH, app.curTile);
	} else {
		int scX = hoverX / p.scrW, scY = hoverY / p.scrH;
		int inX = hoverX % p.scrW, inY = hoverY % p.scrH;
		snprintf (b, sizeof b,
		          "Pantalla %d (%d, %d)   ·   Tile (%d, %d)   ·   Pixel (%d, %d)   ·   Tile nº %d   ·   En el mapa (%d, %d)",
		          scY * p.mapW + scX, scX, scY, inX, inY, inX * p.tileW, inY * p.tileH,
		          p.tile (hoverX, hoverY), hoverX, hoverY);
		if (p.subtilesets) {
			int st = p.screenStrip [scY * p.mapW + scX];
			size_t l = strlen (b);
			if (st < 0 || st >= (int) p.strips.size ()) snprintf (b + l, sizeof b - l, "   ·   Sin strip");
			else snprintf (b + l, sizeof b - l, "   ·   Strip %d (%s)", st, p.strips [st].img.name.c_str ());
		}
		if (app.mode == App::PONEDOR) {
			std::string s = b + ponedor::info (hoverX, hoverY);
			app.setHud (s.c_str ());
			return;
		}
	}
	app.setHud (b);
}

int MapCanvas::handle (int e) {
	MapArea *area = (MapArea *) parent ();
	switch (e) {
		case FL_ENTER:
			return 1;
		case FL_LEAVE:
			mouseX = mouseY = -1;
			hoverX = hoverY = -1;
			updateHud ();
			redraw ();
			return 1;
		case FL_FOCUS: case FL_UNFOCUS:
			return 1;
		case FL_MOVE: {
			mouseX = Fl::event_x (); mouseY = Fl::event_y ();
			int tx, ty;
			if (!tileAt (Fl::event_x (), Fl::event_y (), tx, ty)) tx = ty = -1;
			if (tx != hoverX || ty != hoverY) { hoverX = tx; hoverY = ty; updateHud (); redraw (); }
			return 1;
		}
		case FL_PUSH: {
			take_focus ();
			dragButton = Fl::event_button ();
			if (dragButton == FL_LEFT_MOUSE && Fl::event_key (' ')) dragButton = FL_MIDDLE_MOUSE;
			int tx, ty;
			bool in = tileAt (Fl::event_x (), Fl::event_y (), tx, ty);
			if (dragButton == FL_MIDDLE_MOUSE) {
				panX = Fl::event_x (); panY = Fl::event_y (); panSX = sx; panSY = sy;
			} else if (app.mode == App::MAP && app.pasting) {
				// Pegando: el izquierdo pega (y se sigue pegando); el derecho termina
				if (dragButton == FL_RIGHT_MOUSE) { app.pasting = false; app.setHud ("Pegado terminado"); }
				else if (in) edit::paste (tx, ty);
				dragButton = 0;
				redraw ();
			} else if (app.mode == App::MAP && dragButton == FL_LEFT_MOUSE && Fl::event_state (FL_SHIFT)) {
				// Selección por rectángulo
				if (in) { selecting = 1; selX0 = tx; selY0 = ty; edit::selectRect (tx, ty, tx, ty, false); redraw (); }
			} else if (app.mode == App::MAP && dragButton == FL_LEFT_MOUSE && Fl::event_state (FL_CTRL)) {
				// Selección casilla a casilla: la primera dice si se añade o se quita
				if (in) { selecting = 2; selOn = !edit::selected (tx, ty); edit::setSelected (tx, ty, selOn); redraw (); }
			} else if (app.mode == App::PONEDOR) {
				ponedor::handle (this, e, tx, ty, in);
				// Tras un diálogo el botón ya no está pulsado
				if (!Fl::event_buttons ()) dragButton = 0;
				updateHud ();
			} else if (dragButton == FL_LEFT_MOUSE && Fl::event_state (FL_ALT)) {
				// ALT + izquierdo: coger el tile que hay debajo
				if (in) {
					{
						int scr = app.proj.screenOf (tx, ty), t = app.proj.tile (tx, ty), k = app.proj.stripFor (scr, t);
						app.curTile = k >= 0 ? Project::STRIP_CODE + 16 * k + t - 16 : t;
					}
					app.redrawAll ();
					updateHud ();
				}
				dragButton = 0;
			} else if (in && (dragButton == FL_LEFT_MOUSE || dragButton == FL_RIGHT_MOUSE)) {
				// El izquierdo pinta con el tile actual; el derecho borra (tile 0)
				edit::checkpoint (dragButton == FL_RIGHT_MOUSE ? "borrar" : "pintar");
				lastPaintX = lastPaintY = -1;
				paint (tx, ty, dragButton == FL_RIGHT_MOUSE ? 0 : app.curTile);
			}
			return 1;
		}
		case FL_DRAG: {
			mouseX = Fl::event_x (); mouseY = Fl::event_y ();
			int tx, ty;
			bool in = tileAt (Fl::event_x (), Fl::event_y (), tx, ty);
			if (dragButton == FL_MIDDLE_MOUSE) {
				area->scrollTo (panSX - (Fl::event_x () - panX), panSY - (Fl::event_y () - panY));
				return 1;
			}
			if (in && (tx != hoverX || ty != hoverY)) { hoverX = tx; hoverY = ty; updateHud (); }
			if (app.mode == App::PONEDOR) { if (dragButton) ponedor::handle (this, e, tx, ty, in); redraw (); return 1; }
			if (selecting == 1 && in) { edit::selectRect (selX0, selY0, tx, ty, false); redraw (); return 1; }
			if (selecting == 2 && in) { edit::setSelected (tx, ty, selOn); redraw (); return 1; }
			if (selecting || app.pasting) return 1;
			if (dragButton == FL_LEFT_MOUSE && in) paint (tx, ty, app.curTile);
			if (dragButton == FL_RIGHT_MOUSE && in) paint (tx, ty, 0);
			redraw ();
			return 1;
		}
		case FL_RELEASE:
			if (app.mode == App::PONEDOR && dragButton && dragButton != FL_MIDDLE_MOUSE) {
				int tx, ty;
				bool in = tileAt (Fl::event_x (), Fl::event_y (), tx, ty);
				dragButton = 0;
				ponedor::handle (this, e, tx, ty, in);
				updateHud ();
			}
			dragButton = 0;
			lastPaintX = lastPaintY = -1;
			if (selecting) {
				selecting = 0;
				char b [64]; snprintf (b, sizeof b, "%d casillas seleccionadas (CTRL+C copia)", edit::selectionCount ());
				app.setHud (b);
			}
			return 1;
		case FL_MOUSEWHEEL: {
			if (Fl::event_state (FL_CTRL)) {
				int z = app.mapZoom + (Fl::event_dy () < 0 ? 1 : -1);
				if (z >= 1 && z <= 4) area->setZoom (z, Fl::event_x () - x (), Fl::event_y () - y ());
				return 1;
			}
			int step = app.proj.tileH * app.mapZoom * 2;
			int dx = Fl::event_dx (), dy = Fl::event_dy ();
			if (Fl::event_state (FL_SHIFT)) { dx = dy; dy = 0; }
			area->scrollTo (sx + dx * step, sy + dy * step);
			return 1;
		}
		case FL_KEYBOARD: {
			int k = Fl::event_key ();
			if (app.mode == App::PONEDOR && ponedor::handle (this, e, -1, -1, false)) return 1;
			if (k == FL_Escape) {
				// ESC: deja de pegar, o quita la selección
				if (app.pasting) app.pasting = false;
				else edit::selectNone ();
				redraw ();
				return 1;
			}
			int cx, cy;
			centerScreen (cx, cy);
			if (k == FL_Left)  { showScreen (cx - 1, cy); return 1; }
			if (k == FL_Right) { showScreen (cx + 1, cy); return 1; }
			if (k == FL_Up)    { showScreen (cx, cy - 1); return 1; }
			if (k == FL_Down)  { showScreen (cx, cy + 1); return 1; }
			return 0;
		}
	}
	return Fl_Widget::handle (e);
}

void MapCanvas::refreshHover () {
	if (mouseX < 0) return;
	int tx, ty;
	if (!tileAt (mouseX, mouseY, tx, ty)) tx = ty = -1;
	if (tx != hoverX || ty != hoverY) { hoverX = tx; hoverY = ty; updateHud (); }
}

void MapCanvas::centerScreen (int &scrX, int &scrY) const {
	Project &p = app.proj;
	int sw = p.scrW * p.tileW * app.mapZoom, sh = p.scrH * p.tileH * app.mapZoom;
	scrX = std::max (0, std::min (p.mapW - 1, (sx + w () / 2) / sw));
	scrY = std::max (0, std::min (p.mapH - 1, (sy + h () / 2) / sh));
}

void MapCanvas::showScreen (int scrX, int scrY) {
	Project &p = app.proj;
	scrX = std::max (0, std::min (p.mapW - 1, scrX));
	scrY = std::max (0, std::min (p.mapH - 1, scrY));
	int sw = p.scrW * p.tileW * app.mapZoom, sh = p.scrH * p.tileH * app.mapZoom;
	// Centrada en la vista
	((MapArea *) parent ())->scrollTo (scrX * sw + sw / 2 - w () / 2, scrY * sh + sh / 2 - h () / 2);
}

// --- El grupo: lienzo y barras ----------------------------------------------

MapArea::MapArea (int x, int y, int w, int h) : Fl_Group (x, y, w, h) {
	canvas = new MapCanvas (x, y, w - SB, h - SB);
	hs = new Fl_Scrollbar (x, y + h - SB, w - SB, SB);
	hs->type (FL_HORIZONTAL);
	hs->callback (scrollCb, this);
	vs = new Fl_Scrollbar (x + w - SB, y, SB, h - SB);
	vs->callback (scrollCb, this);
	end ();
	resizable (canvas);
}

void MapArea::resize (int x, int y, int w, int h) {
	Fl_Widget::resize (x, y, w, h);
	canvas->resize (x, y, w - SB, h - SB);
	hs->resize (x, y + h - SB, w - SB, SB);
	vs->resize (x + w - SB, y, SB, h - SB);
	scrollTo (canvas->sx, canvas->sy);
}

void MapArea::scrollTo (int nx, int ny) {
	Project &p = app.proj;
	int mw = p.widthTiles () * p.tileW * app.mapZoom, mh = p.heightTiles () * p.tileH * app.mapZoom;
	// Un poco de margen alrededor del mapa
	int m = 32;
	nx = std::max (-m, std::min (nx, std::max (-m, mw + m - canvas->w ())));
	ny = std::max (-m, std::min (ny, std::max (-m, mh + m - canvas->h ())));
	if (mw + 2 * m <= canvas->w ()) nx = -(canvas->w () - mw) / 2;
	if (mh + 2 * m <= canvas->h ()) ny = -(canvas->h () - mh) / 2;
	canvas->sx = nx; canvas->sy = ny;
	canvas->refreshHover ();
	updateScrollbars ();
	canvas->redraw ();
}

void MapArea::updateScrollbars () {
	Project &p = app.proj;
	int m = 32;
	int mw = p.widthTiles () * p.tileW * app.mapZoom + 2 * m, mh = p.heightTiles () * p.tileH * app.mapZoom + 2 * m;
	hs->value (canvas->sx + m, canvas->w (), 0, std::max (mw, canvas->w ()));
	vs->value (canvas->sy + m, canvas->h (), 0, std::max (mh, canvas->h ()));
	hs->linesize (p.tileW * app.mapZoom);
	vs->linesize (p.tileH * app.mapZoom);
}

void MapArea::scrollCb (Fl_Widget *, void *d) {
	MapArea *a = (MapArea *) d;
	a->scrollTo (a->hs->value () - 32, a->vs->value () - 32);
}

void MapArea::setZoom (int z, int px, int py) {
	if (z < 1 || z > 4 || z == app.mapZoom) return;
	if (px < 0) { px = canvas->w () / 2; py = canvas->h () / 2; }
	// El punto del mapa bajo (px, py), en pixels del mapa a zoom 1
	double mx = (canvas->sx + px) / (double) app.mapZoom, my = (canvas->sy + py) / (double) app.mapZoom;
	app.mapZoom = z;
	scrollTo ((int) (mx * z) - px, (int) (my * z) - py);
	app.redrawAll ();
}
