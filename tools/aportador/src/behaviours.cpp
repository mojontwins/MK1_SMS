// behaviours.cpp - Ver behaviours.h.
// Copyleft 2026 The Mojon Twins

#include "behaviours.h"
#include "app.h"
#include "edit.h"
#include "form.h"
#include "mapview.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Window.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cstdio>

namespace behaviours {

namespace {

// Los bits de MK1
struct Bit { int v; const char *name; };
const Bit BITS [] = {
	{1, "1: mata"}, {2, "2: esconde"}, {4, "4: plataforma"}, {8, "8: obstáculo"},
	{16, "16: rompible"}, {32, "32"}, {64, "64"}, {128, "128"},
};

bool obstacle (int t) { return (app.proj.behs [t] & 8) != 0; }

std::vector<std::pair<int, int>> marks;
std::vector<Issue> issues;
Fl_Window *win = nullptr;
Fl_Hold_Browser *list = nullptr;
Fl_Box *summary = nullptr;

void pick (Fl_Widget *, void *) {
	int i = list->value () - 1;
	if (i < 0 || i >= (int) issues.size ()) return;
	marks = issues [i].cells;
	// Las casillas, en el tercio de arriba de la vista (abajo está esta ventana)
	Project &p = app.proj;
	int tw = p.tileW * app.mapZoom, th = p.tileH * app.mapZoom;
	long cx = 0, cy = 0;
	for (auto &c : marks) { cx += c.first; cy += c.second; }
	if (!marks.empty ()) { cx /= (long) marks.size (); cy /= (long) marks.size (); }
	MapCanvas *c = app.map->canvas;
	app.map->scrollTo ((int) cx * tw + tw / 2 - c->w () / 2, (int) cy * th + th / 2 - c->h () / 4);
	app.redrawAll ();
}

}

void editTile (int t) {
	Project &p = app.proj;
	std::vector<FormField> f;
	for (auto &b : BITS) f.push_back (FormField::check (b.name, (p.behs [t] & b.v) != 0));
	char intro [128];
	snprintf (intro, sizeof intro, "Tile %d: ahora %d. En MK1, 10 (obstáculo + esconde) son las cajas y los cerrojos; los bits altos, según el motor.", t, p.behs [t]);
	if (!runForm ("Comportamiento del tile", f, intro)) return;
	int v = 0;
	for (size_t i = 0; i < f.size (); i ++) if (f [i].ival) v |= BITS [i].v;
	if (v == p.behs [t] && p.behsDefined) return;
	p.behs [t] = v;
	p.behsDefined = true;
	app.modified ();
	char b [64]; snprintf (b, sizeof b, "Tile %d: comportamiento %d", t, v);
	app.setHud (b);
	app.redrawAll ();
}

void drawValue (int t, int x, int y, int w, int h) {
	drawBeh (app.proj.behs [t], x, y, w, h);
}

void editStripTile (int k, int i) {
	Project &p = app.proj;
	int cur = p.strips [k].behs [i];
	std::vector<FormField> f;
	for (auto &b : BITS) f.push_back (FormField::check (b.name, (cur & b.v) != 0));
	char intro [160];
	snprintf (intro, sizeof intro, "Strip %d (%s), tile %d (el %d del mapa): ahora %d.", k, p.strips [k].img.name.c_str (), i, 16 + i, cur);
	if (!runForm ("Comportamiento del tile", f, intro)) return;
	int v = 0;
	for (size_t j = 0; j < f.size (); j ++) if (f [j].ival) v |= BITS [j].v;
	if (v == cur) return;
	p.strips [k].behs [i] = v;
	app.modified ();
	char b [80]; snprintf (b, sizeof b, "Strip %d, tile %d: comportamiento %d", k, i, v);
	app.setHud (b);
	app.redrawAll ();
}

void drawBeh (int v, int x, int y, int w, int h) {
	if (!v) return;
	// Color según lo más importante
	Fl_Color c = (v & 1) ? fl_rgb_color (220, 0, 200) : (v & 8) ? fl_rgb_color (200, 30, 30) :
	             (v & 4) ? fl_rgb_color (0, 150, 0) : (v & 16) ? fl_rgb_color (220, 120, 0) : fl_rgb_color (0, 90, 200);
	char b [8]; snprintf (b, sizeof b, "%d", v);
	int fs = h >= 48 ? 12 : (h >= 32 ? 10 : 8);
	fl_font (FL_HELVETICA_BOLD, fs);
	int bw = (int) fl_width (b) + 3, bh = fs + 2;
	if (bw > w) bw = w;
	fl_color (c);
	fl_rectf (x, y + h - bh, bw, bh);
	fl_color (FL_WHITE);
	fl_draw (b, x, y + h - bh, bw, bh, FL_ALIGN_CENTER);
}

// --- Comprobador ------------------------------------------------------------

std::vector<Issue> check () {
	Project &p = app.proj;
	std::vector<Issue> out;
	// Agrupa casillas seguidas del mismo borde en un solo mensaje
	auto add = [&] (bool err, int scr, const std::string &where, std::vector<int> &runs,
	                std::vector<std::pair<int, int>> &cells) {
		if (runs.empty ()) return;
		std::string s = where;
		// "filas 2-4, 7"
		std::string list;
		for (size_t i = 0; i < runs.size (); ) {
			size_t j = i;
			while (j + 1 < runs.size () && runs [j + 1] == runs [j] + 1) j ++;
			if (!list.empty ()) list += ", ";
			list += std::to_string (runs [i]);
			if (j > i) list += "-" + std::to_string (runs [j]);
			i = j + 1;
		}
		out.push_back ({err, scr, s + list, cells});
		runs.clear ();
		cells.clear ();
	};
	int W = p.scrW, H = p.scrH;
	for (int sy = 0; sy < p.mapH; sy ++)
		for (int sx = 0; sx < p.mapW; sx ++) {
			int scr = sy * p.mapW + sx;
			int bx = sx * W, by = sy * H;		// Esquina de la pantalla en el mapa
			std::vector<int> runs;
			std::vector<std::pair<int, int>> cells;
			// A la derecha
			if (sx + 1 < p.mapW) {
				for (int y = 0; y < H; y ++) {
					int a = p.tile (bx + W - 1, by + y), b = p.tile (bx + W, by + y);
					if (obstacle (a) != obstacle (b)) {
						runs.push_back (y);
						cells.push_back ({bx + W - 1, by + y}); cells.push_back ({bx + W, by + y});
					}
				}
				add (true, scr, "Pantallas " + std::to_string (scr) + " y " + std::to_string (scr + 1) +
				     " (izquierda y derecha): obstáculo solo en un lado, filas ", runs, cells);
			} else {
				for (int y = 0; y < H; y ++)
					if (!obstacle (p.tile (bx + W - 1, by + y))) { runs.push_back (y); cells.push_back ({bx + W - 1, by + y}); }
				add (false, scr, "Pantalla " + std::to_string (scr) + ": se puede salir del mapa por la derecha, filas ", runs, cells);
			}
			// Abajo
			if (sy + 1 < p.mapH) {
				for (int x = 0; x < W; x ++) {
					int a = p.tile (bx + x, by + H - 1), b = p.tile (bx + x, by + H);
					if (obstacle (a) != obstacle (b)) {
						runs.push_back (x);
						cells.push_back ({bx + x, by + H - 1}); cells.push_back ({bx + x, by + H});
					}
				}
				add (true, scr, "Pantallas " + std::to_string (scr) + " y " + std::to_string (scr + p.mapW) +
				     " (arriba y abajo): obstáculo solo en un lado, columnas ", runs, cells);
			} else {
				for (int x = 0; x < W; x ++)
					if (!obstacle (p.tile (bx + x, by + H - 1))) { runs.push_back (x); cells.push_back ({bx + x, by + H - 1}); }
				add (false, scr, "Pantalla " + std::to_string (scr) + ": se puede salir del mapa por abajo, columnas ", runs, cells);
			}
			// Los bordes de la izquierda y de arriba del mapa
			if (sx == 0) {
				for (int y = 0; y < H; y ++)
					if (!obstacle (p.tile (bx, by + y))) { runs.push_back (y); cells.push_back ({bx, by + y}); }
				add (false, scr, "Pantalla " + std::to_string (scr) + ": se puede salir del mapa por la izquierda, filas ", runs, cells);
			}
			if (sy == 0) {
				for (int x = 0; x < W; x ++)
					if (!obstacle (p.tile (bx + x, by))) { runs.push_back (x); cells.push_back ({bx + x, by}); }
				add (false, scr, "Pantalla " + std::to_string (scr) + ": se puede salir del mapa por arriba, columnas ", runs, cells);
			}
		}
	// Primero los errores
	std::stable_partition (out.begin (), out.end (), [] (const Issue &i) { return i.error; });
	return out;
}

void showResults () {
	if (!app.proj.behsDefined) {
		fl_message_title ("Comprobar bordes");
		fl_alert ("Faltan los comportamientos de los tiles: Mapa > Importar comportamientos, o clic derecho en la paleta.");
		return;
	}
	issues = check ();
	if (!win) {
		win = new Fl_Window (760, 360, "Comprobar bordes de pantalla");
		summary = new Fl_Box (8, 6, 744, 24);
		summary->align (FL_ALIGN_INSIDE | FL_ALIGN_LEFT);
		list = new Fl_Hold_Browser (8, 34, 744, 284);
		list->callback (pick);
		Fl_Button *again = new Fl_Button (8, 324, 140, 28, "Volver a mirar");
		again->callback ([] (Fl_Widget *, void *) { showResults (); });
		Fl_Button *close = new Fl_Button (612, 324, 140, 28, "Cerrar");
		close->callback ([] (Fl_Widget *, void *) { marks.clear (); win->hide (); app.redrawAll (); });
		win->callback ([] (Fl_Widget *, void *) { marks.clear (); win->hide (); app.redrawAll (); });
		win->end ();
		win->resizable (list);
	}
	list->clear ();
	int errs = 0, warns = 0;
	for (auto &i : issues) {
		// @C1 = rojo, @C4 = azul (códigos de formato de Fl_Browser)
		std::string line = std::string (i.error ? "@C1ERROR  " : "@C4aviso  ") + i.text;
		list->add (line.c_str ());
		if (i.error) errs ++; else warns ++;
	}
	char b [160];
	if (issues.empty ()) snprintf (b, sizeof b, "Todo bien: ningún borde de pantalla con obstáculo solo en un lado.");
	else snprintf (b, sizeof b, "%d errores y %d avisos. Clic en una línea para ir a la pantalla (las casillas se marcan en rojo).", errs, warns);
	summary->copy_label (b);
	marks.clear ();
	if (!win->shown ()) win->position (app.win->x () + 60, app.win->y () + app.win->h () - win->h () - 60);
	win->show ();
	app.redrawAll ();
}

const std::vector<std::pair<int, int>> &marked () { return marks; }
bool hasMarks () { return !marks.empty (); }
void clearMarks () { marks.clear (); }

}
