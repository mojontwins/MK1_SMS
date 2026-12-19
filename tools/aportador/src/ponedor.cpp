// ponedor.cpp - Ver ponedor.h.
// Copyleft 2026 The Mojon Twins

#include "ponedor.h"
#include "app.h"
#include "edit.h"
#include "form.h"
#include "mapview.h"

#include <FL/Fl.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cstdio>

namespace {

// Colores (los de ponedor)
const Fl_Color C_START  = fl_rgb_color (255, 220, 120);
const Fl_Color C_START2 = fl_rgb_color (255, 200, 100);
const Fl_Color C_LINE   = fl_rgb_color (255, 230, 200);
const Fl_Color C_HOT    = fl_rgb_color (255, 100, 10);
const Fl_Color C_TEXT   = fl_rgb_color (40, 40, 40);

// Estado
bool layingEnemy = false;				// Esperando el segundo clic
int layScr = 0;
Enemy layE;

// Lo que se ha cogido con el ratón
enum Grab { NONE, START, END, HOTSPOT };
Grab grab = NONE;
int grabScr = 0, grabIdx = 0;
bool grabMoved = false;

// Pantalla y casilla dentro de ella de un tile del mapa
void split (int tx, int ty, int &scr, int &cx, int &cy) {
	Project &p = app.proj;
	scr = (ty / p.scrH) * p.mapW + tx / p.scrW;
	cx = tx % p.scrW; cy = ty % p.scrH;
}

std::string hex (int v) { char b [8]; snprintf (b, sizeof b, "%X", v); return b; }

void label (const std::string &t, int x, int y, int w, int h, Fl_Color fg) {
	fl_color (fg);
	fl_draw (t.c_str (), x, y, w, h, FL_ALIGN_CENTER);
}

// --- MK2 (--mk2): el tipo es un byte XMMMMSNN: MMMM el movimiento, S que
// dispara, NN el sprite (0-3). Nadie lo escribe a mano: el diálogo pide el
// movimiento, el sprite y si dispara. Los tipos 1-7 son los de MK1, que
// apor2mk1 traduce (mk2Byte hace lo mismo para enseñarlos).

static const int MK2_MOVES [] = {1, 2, 3, 4, 8, 9, 10};
static const char *MK2_NAMES [] = {"Lineal", "Volador", "Perseguidor", "Nube", "Plataforma móvil", "Gota", "Flecha"};
static const char MK2_LETTERS [] = "LVPNMGF";
static const int MK2_N = 7;

static int mk2Byte (int t) {
	if (t <= 0 || t >= 8) return t;
	if (t <= 3) return (1 << 3) | (t - 1);
	if (t == 4) return (8 << 3) | 3;
	if (t == 6) return (2 << 3) | 2;
	if (t == 7) return 3 << 3;
	return (1 << 3) | (t & 3);
}

static int mk2Move (int b) {
	for (int i = 0; i < MK2_N; i ++) if (MK2_MOVES [i] == ((b >> 3) & 15)) return i;
	return -1;
}

// "Lineal, sprite 1, dispara"
static std::string mk2Desc (int t) {
	int b = mk2Byte (t), m = mk2Move (b);
	char s [96];
	snprintf (s, sizeof s, "%s%s, sprite %d%s", m >= 0 ? MK2_NAMES [m] : "Movimiento ", m >= 0 ? "" : std::to_string ((b >> 3) & 15).c_str (),
	          b & 3, b & 4 ? ", dispara" : "");
	return s;
}

// Lo que se dibuja en el enemigo: el tipo en hexadecimal, o (MK2) la letra
// del movimiento y el sprite, y ! si dispara
static std::string typeLabel (int t) {
	if (!app.mk2) return hex (t);
	int b = mk2Byte (t), m = mk2Move (b);
	std::string s (1, m >= 0 ? MK2_LETTERS [m] : '?');
	s += std::to_string (b & 3);
	if (b & 4) s += "!";
	return s;
}

// Los campos del diálogo de MK2: movimiento, sprite, dispara, velocidad
static void mk2Fields (std::vector<FormField> &f, int t, int n) {
	int b = mk2Byte (t), m = mk2Move (b);
	std::vector<std::string> o;
	for (int i = 0; i < MK2_N; i ++) o.push_back (std::to_string (MK2_MOVES [i]) + ": " + MK2_NAMES [i]);
	// (un movimiento que no está en la lista se queda)
	if (m < 0) { o.push_back (std::to_string ((b >> 3) & 15) + ": otro (código propio)"); m = MK2_N; }
	f.push_back (FormField::choice ("Movimiento", o, m));
	f.back ().help = "Volador, perseguidor, nube, gota, flecha: con su ENABLE_ en config.h";
	f.push_back (FormField::integer ("Sprite", b & 3, 0, 3));
	f.back ().help = "Los sprites 9-10, 11-12, 13-14 o 15-16 del spriteset";
	f.push_back (FormField::check ("Dispara (ENABLE_SHOOTERS)", (b & 4) != 0));
	f.push_back (FormField::integer ("Velocidad", n, 0, 127));
	f.back ().help = "Píxeles por frame; el recorrido, múltiplo de ella";
}

// El byte de los campos (desde i: los de mk2Fields)
static int mk2FromFields (const std::vector<FormField> &f, int i, int old) {
	int m = f [i].ival;
	int mv = m < MK2_N ? MK2_MOVES [m] : (mk2Byte (old) >> 3) & 15;
	return (mv << 3) | (f [i + 2].ival ? 4 : 0) | (f [i + 1].ival & 3);
}

// Edita un enemigo que ya está. Devuelve false si se borra.
// (0 = cancelado, 1 = cambiado, 2 = borrado)
int editEnemy (Enemy &e) {
	Project &p = app.proj;
	if (app.mk2) {
		std::vector<FormField> f;
		mk2Fields (f, e.type, e.n);
		f.push_back (FormField::integer ("x", e.x, 0, p.scrW - 1));
		f.push_back (FormField::integer ("y", e.y, 0, p.scrH - 1));
		f.push_back (FormField::integer ("x final", e.x2, 0, p.scrW - 1));
		f.push_back (FormField::integer ("y final", e.y2, 0, p.scrH - 1));
		int r = runFormEx ("Enemigo (MK2)", f, "Cómo se mueve, su sprite y si dispara; va y viene entre el principio y el final.", "Borrar");
		if (r == 1) {
			e.type = mk2FromFields (f, 0, e.type);
			e.n = f [3].ival;
			e.x = f [4].ival; e.y = f [5].ival; e.x2 = f [6].ival; e.y2 = f [7].ival;
		}
		return r;
	}
	std::vector<FormField> f = {
		FormField::hexa ("Tipo", e.type),
		FormField::integer ("x", e.x, 0, p.scrW - 1),
		FormField::integer ("y", e.y, 0, p.scrH - 1),
		FormField::integer ("x final", e.x2, 0, p.scrW - 1),
		FormField::integer ("y final", e.y2, 0, p.scrH - 1),
		FormField::hexa ("n", e.n),
		FormField::hexa ("s1", e.s1),
		FormField::hexa ("s2", e.s2),
	};
	f [0].minv = 1;
	int r = runFormEx ("Enemigo", f, "Tipo, n, s1 y s2 en hexadecimal; las casillas, dentro de la pantalla.", "Borrar");
	if (r == 1) {
		e.type = f [0].ival; e.x = f [1].ival; e.y = f [2].ival; e.x2 = f [3].ival; e.y2 = f [4].ival;
		e.n = f [5].ival; e.s1 = f [6].ival; e.s2 = f [7].ival;
	}
	return r;
}

// El hotspot de la pantalla scr, en (cx, cy)
void editHotspot (int scr, int cx, int cy) {
	Hotspot &h = app.proj.hotspots [scr];
	bool same = h.type && h.x == cx && h.y == cy;
	std::vector<FormField> f = { FormField::hexa ("Tipo", same ? h.type : 0) };
	f [0].help = "0 = sin hotspot. Se dibuja con el tile 16 + tipo (el 3, con el 16)";
	char intro [96];
	snprintf (intro, sizeof intro, "El hotspot de la pantalla %d, en (%d, %d). Solo hay uno por pantalla.", scr, cx, cy);
	if (!runForm ("Hotspot", f, intro)) return;
	if (f [0].ival == 0 && !same) return;
	edit::checkpoint ("hotspot");
	h.type = f [0].ival;
	h.x = h.type ? cx : 0; h.y = h.type ? cy : 0;
	app.modified ();
}

// ¿Hay un enemigo (su principio o su final) o el hotspot en la casilla?
Grab find (int scr, int cx, int cy, int &idx) {
	Project &p = app.proj;
	auto &en = p.enemies [scr];
	for (int i = 0; i < (int) en.size (); i ++) if (en [i].type && en [i].x == cx && en [i].y == cy) { idx = i; return START; }
	for (int i = 0; i < (int) en.size (); i ++) if (en [i].type && en [i].x2 == cx && en [i].y2 == cy) { idx = i; return END; }
	const Hotspot &h = p.hotspots [scr];
	if (h.type && h.x == cx && h.y == cy) return HOTSPOT;
	return NONE;
}

}

namespace ponedor {

bool laying () { return layingEnemy; }
void cancel () { layingEnemy = false; grab = NONE; app.map->canvas->redraw (); }

void draw (int ox, int oy, int tw, int th, int hoverX, int hoverY) {
	Project &p = app.proj;
	int sw = p.scrW * tw, sh = p.scrH * th;
	MapCanvas *c = app.map->canvas;
	int fs = std::max (8, std::min (14, th / 2));
	// Cuadrado del principio: 3/4 del tile
	int bw = std::max (8, tw * 3 / 4), bh = std::max (8, th * 3 / 4);
	auto cellX = [&] (int scrX, int cx) { return ox + scrX * sw + cx * tw; };
	auto cellY = [&] (int scrY, int cy) { return oy + scrY * sh + cy * th; };

	for (int sy = 0; sy < p.mapH; sy ++)
		for (int sx = 0; sx < p.mapW; sx ++) {
			int x0 = ox + sx * sw, y0 = oy + sy * sh;
			if (x0 + sw < c->x () || y0 + sh < c->y () || x0 > c->x () + c->w () || y0 > c->y () + c->h ()) continue;
			int scr = sy * p.mapW + sx;

			// El hotspot: el tile de verdad y el número
			const Hotspot &h = p.hotspots [scr];
			if (h.type) {
				int hx = cellX (sx, h.x), hy = cellY (sy, h.y);
				int t = h.type == 3 ? 16 : 16 + h.type;
				app.mapTiles.draw (t, hx, hy);
				fl_color (C_HOT);
				fl_line_style (FL_SOLID, 2);
				fl_rect (hx + 1, hy + 1, tw - 2, th - 2);
				fl_line_style (0);
				fl_font (FL_HELVETICA_BOLD, fs);
				std::string n = hex (h.type);
				int nw = (int) fl_width (n.c_str ()) + 4;
				fl_color (C_HOT);
				fl_rectf (hx + tw - nw - 1, hy + 1, nw, fs + 2);
				label (n, hx + tw - nw - 1, hy + 1, nw, fs + 2, FL_WHITE);
			}

			// Los enemigos: la trayectoria, el principio y el final
			for (auto &e : p.enemies [scr]) {
				if (!e.type) continue;
				int ax = cellX (sx, e.x) + tw / 2, ay = cellY (sy, e.y) + th / 2;
				int bx = cellX (sx, e.x2) + tw / 2, by = cellY (sy, e.y2) + th / 2;
				fl_color (FL_BLACK);
				fl_line_style (FL_SOLID, 4);
				fl_line (ax, ay, bx, by);
				fl_color (C_LINE);
				fl_line_style (FL_SOLID, 2);
				fl_line (ax, ay, bx, by);
				fl_line_style (0);
				// Final: círculo con n
				int r = std::min (tw, th) * 3 / 8;
				fl_color (FL_BLACK);
				fl_pie (bx - r - 1, by - r - 1, 2 * r + 2, 2 * r + 2, 0, 360);
				fl_color (C_START);
				fl_pie (bx - r, by - r, 2 * r, 2 * r, 0, 360);
				fl_font (FL_HELVETICA_BOLD, fs);
				label (hex (e.n), bx - r, by - r, 2 * r, 2 * r, C_TEXT);
				// Principio: cuadrado con el tipo
				int qx = ax - bw / 2, qy = ay - bh / 2;
				fl_color (FL_BLACK);
				fl_rectf (qx - 1, qy - 1, bw + 2, bh + 2);
				fl_color (C_START);
				fl_rectf (qx, qy, bw, bh);
				fl_color (C_START2);
				fl_rect (qx, qy, bw, bh);
				label (typeLabel (e.type), qx, qy, bw, bh, C_TEXT);
			}
		}

	// Enemigo a medio poner: la línea hasta el ratón
	if (layingEnemy) {
		int sx = layScr % p.mapW, sy = layScr / p.mapW;
		int ax = cellX (sx, layE.x) + tw / 2, ay = cellY (sy, layE.y) + th / 2;
		if (hoverX >= 0) {
			int hs, hx, hy;
			split (hoverX, hoverY, hs, hx, hy);
			if (hs == layScr) {
				int bx = ox + hoverX * tw + tw / 2, by = oy + hoverY * th + th / 2;
				fl_color (C_LINE);
				fl_line_style (FL_DASH, 2);
				fl_line (ax, ay, bx, by);
				fl_line_style (0);
			}
		}
		fl_color (FL_BLACK);
		fl_rectf (ax - bw / 2 - 1, ay - bh / 2 - 1, bw + 2, bh + 2);
		fl_color (C_START);
		fl_rectf (ax - bw / 2, ay - bh / 2, bw, bh);
		fl_font (FL_HELVETICA_BOLD, fs);
		label (typeLabel (layE.type), ax - bw / 2, ay - bh / 2, bw, bh, C_TEXT);
	}
}

std::string info (int tx, int ty) {
	Project &p = app.proj;
	int scr, cx, cy;
	split (tx, ty, scr, cx, cy);
	std::string s;
	char b [160];
	auto &en = p.enemies [scr];
	for (int i = 0; i < (int) en.size (); i ++) {
		const Enemy &e = en [i];
		if (e.type && (e.x == cx && e.y == cy) || (e.x2 == cx && e.y2 == cy)) {
			if (app.mk2) snprintf (b, sizeof b, "   ·   Enemigo %d: %s, (%d, %d) a (%d, %d), velocidad %d",
			          i, mk2Desc (e.type).c_str (), e.x, e.y, e.x2, e.y2, e.n);
			else snprintf (b, sizeof b, "   ·   Enemigo %d: tipo %X, (%d, %d) a (%d, %d), n %X, s1 %X, s2 %X",
			          i, e.type, e.x, e.y, e.x2, e.y2, e.n, e.s1, e.s2);
			s += b;
			break;
		}
	}
	const Hotspot &h = p.hotspots [scr];
	if (h.type && h.x == cx && h.y == cy) {
		snprintf (b, sizeof b, "   ·   Hotspot tipo %X", h.type);
		s += b;
	}
	if (s.empty ()) {
		snprintf (b, sizeof b, "   ·   %d/%d enemigos", p.enemyCount (scr), p.enemiesPerScreen);
		s = b;
	}
	return s;
}

int handle (MapCanvas *c, int e, int tx, int ty, bool in) {
	Project &p = app.proj;
	int scr = 0, cx = 0, cy = 0;
	if (in) split (tx, ty, scr, cx, cy);

	switch (e) {
		case FL_KEYBOARD:
			if (Fl::event_key () == FL_Escape && (layingEnemy || grab != NONE)) { cancel (); return 1; }
			return 0;

		case FL_PUSH:
			if (!in) return 1;
			if (Fl::event_button () == FL_RIGHT_MOUSE) {
				if (layingEnemy) { cancel (); return 1; }
				editHotspot (scr, cx, cy);
				c->redraw ();
				return 1;
			}
			if (Fl::event_button () != FL_LEFT_MOUSE) return 0;
			if (layingEnemy) {
				// El final de la trayectoria
				if (scr != layScr) {
					app.setHud ("El final tiene que estar en la misma pantalla que el principio (ESC cancela)");
					return 1;
				}
				layE.x2 = cx; layE.y2 = cy;
				layingEnemy = false;
				c->redraw ();
				std::vector<FormField> f = {
					FormField::hexa ("n", layE.n), FormField::hexa ("s1", layE.s1), FormField::hexa ("s2", layE.s2),
				};
				f [0].help = "En MK1, la velocidad";
				if (runForm ("Enemigo nuevo", f, "En hexadecimal.")) {
					layE.n = f [0].ival; layE.s1 = f [1].ival; layE.s2 = f [2].ival;
					// En el primer hueco libre, como ponedor
					edit::checkpoint ("poner un enemigo");
					for (auto &slot : p.enemies [layScr]) if (!slot.type) { slot = layE; break; }
					app.modified ();
				}
				c->redraw ();
				return 1;
			}
			{
				int idx = 0;
				grab = find (scr, cx, cy, idx);
				grabScr = scr; grabIdx = idx; grabMoved = false;
				if (grab != NONE) return 1;
			}
			// Enemigo nuevo
			if (p.enemyCount (scr) >= p.enemiesPerScreen) {
				fl_message ("Ya hay %d enemigos en la pantalla %d, que es el máximo (Mapa > Propiedades).", p.enemiesPerScreen, scr);
				return 1;
			}
			if (app.mk2) {
				std::vector<FormField> f;
				mk2Fields (f, 1 << 3, 1);
				if (!runForm ("Enemigo nuevo (MK2)", f, "Cómo se mueve, su sprite y si dispara. Luego, un clic en el final de la trayectoria.")) return 1;
				layE = Enemy ();
				layE.type = mk2FromFields (f, 0, 1 << 3); layE.n = f [3].ival; layE.x = cx; layE.y = cy;
				layScr = scr;
				layingEnemy = true;
				app.setHud ("Clic en el final de la trayectoria (ESC o botón derecho cancelan)");
				c->redraw ();
			} else {
				std::vector<FormField> f = { FormField::hexa ("Tipo", 1) };
				f [0].minv = 1;
				if (!runForm ("Enemigo nuevo", f, "El tipo, en hexadecimal. Luego, un clic en el final de la trayectoria.")) return 1;
				layE = Enemy ();
				layE.type = f [0].ival; layE.x = cx; layE.y = cy;
				layScr = scr;
				layingEnemy = true;
				app.setHud ("Clic en el final de la trayectoria (ESC o botón derecho cancelan)");
				c->redraw ();
			}
			return 1;

		case FL_DRAG:
			if (grab == NONE || !in || scr != grabScr) return 1;
			{
				int ox, oy;
				Enemy *en = grab == HOTSPOT ? nullptr : &p.enemies [grabScr][grabIdx];
				Hotspot &h = p.hotspots [grabScr];
				if (grab == START) { ox = en->x; oy = en->y; }
				else if (grab == END) { ox = en->x2; oy = en->y2; }
				else { ox = h.x; oy = h.y; }
				if (ox == cx && oy == cy) return 1;
				if (!grabMoved) edit::checkpoint (grab == HOTSPOT ? "mover el hotspot" : "mover un enemigo");
				if (grab == START) { en->x = cx; en->y = cy; }
				else if (grab == END) { en->x2 = cx; en->y2 = cy; }
				else { h.x = cx; h.y = cy; }
				grabMoved = true;
				app.modified ();
				c->redraw ();
			}
			return 1;

		case FL_RELEASE:
			if (grab != NONE && !grabMoved) {
				Grab g = grab;
				grab = NONE;
				if (g == HOTSPOT) editHotspot (grabScr, p.hotspots [grabScr].x, p.hotspots [grabScr].y);
				else {
					Enemy en = p.enemies [grabScr][grabIdx];
					int r = editEnemy (en);
					if (r == 1) { edit::checkpoint ("editar un enemigo"); p.enemies [grabScr][grabIdx] = en; app.modified (); }
					else if (r == 2) { edit::checkpoint ("borrar un enemigo"); p.enemies [grabScr][grabIdx] = Enemy (); app.modified (); }
				}
				c->redraw ();
			}
			grab = NONE;
			return 1;
	}
	return 0;
}

}
