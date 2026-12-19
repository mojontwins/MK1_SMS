// palette.h - La paleta de tiles: todos los del tileset, separados, con su
// propio zoom. Un clic elige el tile con el que se pinta.
// Copyleft 2026 The Mojon Twins

#pragma once

#include <FL/Fl_Group.H>
#include <FL/Fl_Widget.H>

#include <vector>

class Fl_Scrollbar;

class PaletteCanvas : public Fl_Widget {
public:
	PaletteCanvas (int x, int y, int w, int h);
	void draw () override;
	int handle (int e) override;
	int sy = 0;
	int hover = -1;
	// Columnas que caben, alto total del contenido
	int columns () const;
	int contentHeight () const;
	int tileAt (int mx, int my) const;
	// Tiles (código: tile del tileset o STRIP_CODE + 16 * strip + tile) y
	// rótulos de los strips, en coordenadas del contenido
	struct Item { int code, x, y; };
	struct Label { int strip, y; };
	void layout (std::vector<Item> &items, std::vector<Label> &labels) const;
	mutable int contentH = 0;
};

class PaletteArea : public Fl_Group {
public:
	PaletteArea (int x, int y, int w, int h);
	void resize (int x, int y, int w, int h) override;
	void scrollTo (int y);
	void updateScrollbar ();
	PaletteCanvas *canvas;
	Fl_Scrollbar *vs;
};
