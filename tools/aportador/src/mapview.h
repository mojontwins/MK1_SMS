// mapview.h - El mapa entero, con scroll, zoom y las líneas de pantalla.
// Copyleft 2026 The Mojon Twins

#pragma once

#include <FL/Fl_Group.H>
#include <FL/Fl_Widget.H>

class Fl_Scrollbar;

class MapCanvas : public Fl_Widget {
public:
	MapCanvas (int x, int y, int w, int h);
	void draw () override;
	int handle (int e) override;

	int sx = 0, sy = 0;					// Scroll, en pixels de pantalla
	int hoverX = -1, hoverY = -1;		// Tile del mapa bajo el ratón (-1 = fuera)

	// Lleva la vista a la pantalla (x, y) del mapa
	void showScreen (int scrX, int scrY);
	// Vuelve a mirar qué hay bajo el ratón (tras mover la vista)
	void refreshHover ();
	// La pantalla que más se ve (la del centro de la vista)
	void centerScreen (int &scrX, int &scrY) const;

private:
	bool tileAt (int mx, int my, int &tx, int &ty) const;
	// Pinta (tx, ty) con el tile t (el actual, o el 0 para borrar)
	void paint (int tx, int ty, int t);
	void drawMapTile (int scr, int t, int px, int py);
	void updateHud ();
	int dragButton = 0, panX = 0, panY = 0, panSX = 0, panSY = 0;
	int lastPaintX = -1, lastPaintY = -1;
	int mouseX = -1, mouseY = -1;		// Última posición del ratón (-1 = fuera)
	// Seleccionando: 1 = rectángulo (MAYÚSCULAS), 2 = casillas (CTRL)
	int selecting = 0, selX0 = 0, selY0 = 0;
	bool selOn = true;					// CTRL + arrastrar: añadir o quitar
	void drawSelection (int tw, int th);
	void drawPastePreview (int tw, int th);
};

class MapArea : public Fl_Group {
public:
	MapArea (int x, int y, int w, int h);
	void resize (int x, int y, int w, int h) override;
	// Ajusta las barras al tamaño del mapa y al scroll del lienzo
	void updateScrollbars ();
	// Cambia el zoom manteniendo el punto (px, py) de la vista en su sitio
	void setZoom (int z, int px = -1, int py = -1);
	void scrollTo (int x, int y);

	MapCanvas *canvas;
	Fl_Scrollbar *hs, *vs;

private:
	static void scrollCb (Fl_Widget *w, void *d);
};
