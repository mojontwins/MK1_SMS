// edit.cpp - Ver edit.h.
// Copyleft 2026 The Mojon Twins

#include "edit.h"
#include "app.h"

#include <algorithm>
#include <deque>

namespace edit {

namespace {

// Lo que se guarda para deshacer
struct Snapshot {
	std::string what;
	int mapW, mapH, enemiesPerScreen;
	std::vector<uint8_t> map;
	std::vector<std::vector<Enemy>> enemies;
	std::vector<Hotspot> hotspots;
};

const size_t MAX_UNDO = 200;
std::deque<Snapshot> undoStack, redoStack;

Snapshot take (const char *what) {
	Project &p = app.proj;
	Snapshot s;
	s.what = what;
	s.mapW = p.mapW; s.mapH = p.mapH; s.enemiesPerScreen = p.enemiesPerScreen;
	s.map = p.map; s.enemies = p.enemies; s.hotspots = p.hotspots;
	return s;
}

void restore (const Snapshot &s) {
	Project &p = app.proj;
	p.mapW = s.mapW; p.mapH = s.mapH; p.enemiesPerScreen = s.enemiesPerScreen;
	p.map = s.map; p.enemies = s.enemies; p.hotspots = s.hotspots;
	resizeSelection ();
}

std::vector<uint8_t> sel;				// 1 = seleccionada
int selW = 0, selH = 0;
Clip clip;

}

// --- Deshacer -------------------------------------------------------------

void checkpoint (const char *what) {
	undoStack.push_back (take (what));
	if (undoStack.size () > MAX_UNDO) undoStack.pop_front ();
	redoStack.clear ();
}

bool undo () {
	if (undoStack.empty ()) return false;
	redoStack.push_back (take (undoStack.back ().what.c_str ()));
	restore (undoStack.back ());
	std::string m = "Deshecho: " + undoStack.back ().what;
	undoStack.pop_back ();
	app.modified ();
	app.setHud (m.c_str ());
	return true;
}

bool redo () {
	if (redoStack.empty ()) return false;
	undoStack.push_back (take (redoStack.back ().what.c_str ()));
	restore (redoStack.back ());
	std::string m = "Rehecho: " + redoStack.back ().what;
	redoStack.pop_back ();
	app.modified ();
	app.setHud (m.c_str ());
	return true;
}

void clearHistory () {
	undoStack.clear ();
	redoStack.clear ();
	selectNone ();
}

// --- Selección ------------------------------------------------------------

void resizeSelection () {
	Project &p = app.proj;
	if (selW == p.widthTiles () && selH == p.heightTiles ()) return;
	selW = p.widthTiles (); selH = p.heightTiles ();
	sel.assign (selW * selH, 0);
}

bool selected (int x, int y) {
	resizeSelection ();
	return x >= 0 && y >= 0 && x < selW && y < selH && sel [y * selW + x];
}

bool hasSelection () {
	resizeSelection ();
	return std::find (sel.begin (), sel.end (), 1) != sel.end ();
}

int selectionCount () {
	resizeSelection ();
	return (int) std::count (sel.begin (), sel.end (), 1);
}

void selectNone () { resizeSelection (); std::fill (sel.begin (), sel.end (), 0); }
void selectAll () { resizeSelection (); std::fill (sel.begin (), sel.end (), 1); }

void setSelected (int x, int y, bool on) {
	resizeSelection ();
	if (x >= 0 && y >= 0 && x < selW && y < selH) sel [y * selW + x] = on;
}

void selectRect (int x0, int y0, int x1, int y1, bool add) {
	resizeSelection ();
	if (!add) selectNone ();
	if (x0 > x1) std::swap (x0, x1);
	if (y0 > y1) std::swap (y0, y1);
	for (int y = std::max (0, y0); y <= y1 && y < selH; y ++)
		for (int x = std::max (0, x0); x <= x1 && x < selW; x ++)
			sel [y * selW + x] = 1;
}

// --- Portapapeles ---------------------------------------------------------

const Clip &clipboard () { return clip; }

bool copy () {
	if (!hasSelection ()) return false;
	Project &p = app.proj;
	int x0 = selW, y0 = selH, x1 = -1, y1 = -1;
	for (int y = 0; y < selH; y ++)
		for (int x = 0; x < selW; x ++)
			if (sel [y * selW + x]) { x0 = std::min (x0, x); y0 = std::min (y0, y); x1 = std::max (x1, x); y1 = std::max (y1, y); }
	clip.w = x1 - x0 + 1; clip.h = y1 - y0 + 1;
	clip.tiles.assign (clip.w * clip.h, -1);
	for (int y = y0; y <= y1; y ++)
		for (int x = x0; x <= x1; x ++)
			if (sel [y * selW + x]) clip.tiles [(y - y0) * clip.w + x - x0] = p.tile (x, y);
	return true;
}

bool cut () {
	if (!copy ()) return false;
	checkpoint ("cortar");
	Project &p = app.proj;
	for (int y = 0; y < selH; y ++)
		for (int x = 0; x < selW; x ++)
			if (sel [y * selW + x]) p.setTile (x, y, 0);
	app.modified ();
	return true;
}

void paste (int px, int py) {
	if (clip.w == 0) return;
	checkpoint ("pegar");
	Project &p = app.proj;
	for (int y = 0; y < clip.h; y ++)
		for (int x = 0; x < clip.w; x ++) {
			int t = clip.tiles [y * clip.w + x];
			int mx = px + x, my = py + y;
			if (t < 0 || mx < 0 || my < 0 || mx >= p.widthTiles () || my >= p.heightTiles ()) continue;
			p.setTile (mx, my, (uint8_t) t);
		}
	app.modified ();
}

// --- Tiles ----------------------------------------------------------------

// Recorre las casillas afectadas: las seleccionadas, o todas
template <class F> static int forCells (F f) {
	Project &p = app.proj;
	bool any = hasSelection ();
	int n = 0;
	for (int y = 0; y < p.heightTiles (); y ++)
		for (int x = 0; x < p.widthTiles (); x ++)
			if (!any || sel [y * selW + x]) n += f (x, y);
	return n;
}

int fill (int t) {
	checkpoint ("rellenar");
	Project &p = app.proj;
	int n = forCells ([&] (int x, int y) {
		if (p.tile (x, y) == t) return 0;
		p.setTile (x, y, (uint8_t) t);
		return 1;
	});
	if (n) app.modified ();
	return n;
}

int replace (int from, int to) {
	checkpoint ("reemplazar");
	Project &p = app.proj;
	int n = forCells ([&] (int x, int y) {
		if (p.tile (x, y) != from) return 0;
		p.setTile (x, y, (uint8_t) to);
		return 1;
	});
	if (n) app.modified ();
	return n;
}

int swap (int a, int b) {
	checkpoint ("intercambiar");
	Project &p = app.proj;
	int n = forCells ([&] (int x, int y) {
		int t = p.tile (x, y);
		if (t == a) { p.setTile (x, y, (uint8_t) b); return 1; }
		if (t == b) { p.setTile (x, y, (uint8_t) a); return 1; }
		return 0;
	});
	if (n) app.modified ();
	return n;
}

}
