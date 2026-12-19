// tiles.h - Las imágenes de los tiles, ya escaladas para dibujarlas.
// Copyleft 2026 The Mojon Twins

#pragma once

#include "project.h"

#include <vector>

class Fl_RGB_Image;

// Los tiles de un tileset a un zoom. Se rehace sola si cambia el tileset
// (su revisión), el tamaño de tile o el zoom.
class TileImages {
public:
	~TileImages () { clear (); }
	// Prepara las imágenes (si hace falta). Devuelve cuántos tiles hay.
	int prepare (const Project &p, const Tileset *ts, int zoom);
	// Dibuja el tile t en (x, y). Si el tileset no tiene ese tile, un
	// recuadro con el número.
	void draw (int t, int x, int y) const;
	int w () const { return tw; }		// Tamaño en pantalla de un tile
	int h () const { return th; }
	int count () const { return (int) imgs.size (); }

private:
	void clear ();
	std::vector<Fl_RGB_Image *> imgs;
	std::vector<std::vector<unsigned char>> data;
	const Tileset *src = nullptr;
	unsigned revision = 0;
	int zoom = 0, tw = 0, th = 0, tileW = 0, tileH = 0;
};
