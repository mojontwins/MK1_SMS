// app.h - El estado de la aplicación que comparten las ventanas.
// Copyleft 2026 The Mojon Twins

#pragma once

#include "project.h"
#include "tiles.h"

class MapArea;
class PaletteArea;
class Fl_Box;
class Fl_Double_Window;
class Fl_Menu_Bar;
class Fl_Choice;

struct App {
	Project proj;
	int curTile = 0;					// El tile con el que se pinta
	int mapZoom = 2, palZoom = 2;
	bool grid = false;					// Rejilla de tiles
	bool screenNumbers = true;			// Número de cada pantalla en su esquina
	// Modo: editar el mapa o poner enemigos y hotspots (ponedor)
	enum Mode { MAP, PONEDOR };
	Mode mode = MAP;
	bool showObjects = true;			// Enemigos y hotspots también en modo mapa
	bool pasting = false;				// Pegando: lo copiado sigue al ratón
	bool showBehs = false;				// Comportamientos encima de los tiles
	bool mk2 = false;					// --mk2: los enemigos de MK2 (el tipo es un byte XMMMMSNN)

	// Las imágenes de los tiles a cada zoom
	TileImages mapTiles, palTiles;
	// Los strips (subtilesets) en el mapa y en la paleta
	TileImages stripTiles [Project::MAX_STRIPS], palStripTiles [Project::MAX_STRIPS];

	Fl_Double_Window *win = nullptr;
	Fl_Menu_Bar *menu = nullptr;
	MapArea *map = nullptr;
	PaletteArea *pal = nullptr;
	Fl_Box *hud = nullptr;
	Fl_Choice *tilesetChoice = nullptr;

	// Avisos de cambios
	void projectChanged ();				// Proyecto nuevo o cargado: todo de nuevo
	void modified ();					// Algo ha cambiado: el título lleva "*"
	void redrawAll ();
	void updateTitle ();
	void setHud (const char *text);
	void refreshTilesets ();			// La lista de tilesets de la barra
	void setMode (Mode m);
};

extern App app;
