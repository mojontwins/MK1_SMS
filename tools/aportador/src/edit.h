// edit.h - Deshacer, la selección, copiar y pegar, reemplazar e
// intercambiar tiles.
// Copyleft 2026 The Mojon Twins

#pragma once

#include "project.h"

#include <string>
#include <vector>

namespace edit {

// --- Deshacer -------------------------------------------------------------
// Antes de cada cambio se guarda una copia de lo que se edita (mapa,
// enemigos, hotspots y tamaños). Son pocos KB: se guardan las 200 últimas.
void checkpoint (const char *what);		// Antes de cambiar algo
bool undo ();
bool redo ();
void clearHistory ();					// Proyecto nuevo o cargado

// --- La selección (en tiles del mapa) -------------------------------------
bool selected (int x, int y);
bool hasSelection ();
void selectNone ();
void selectAll ();
void selectRect (int x0, int y0, int x1, int y1, bool add);
void setSelected (int x, int y, bool on);
int selectionCount ();
// Ajusta la selección al tamaño del mapa (tras cambiarlo)
void resizeSelection ();

// --- Portapapeles ---------------------------------------------------------
// Lo copiado: un rectángulo de tiles, con las casillas que estaban
// seleccionadas (las demás no se pegan).
struct Clip {
	int w = 0, h = 0;
	std::vector<int> tiles;				// -1 = casilla que no se pega
};
bool copy ();							// La selección al portapapeles
bool cut ();							// Copia y pone las casillas a 0
const Clip &clipboard ();
// Pega en (x, y) (esquina de arriba a la izquierda). Lo que se sale del
// mapa se ignora.
void paste (int x, int y);

// --- Tiles ----------------------------------------------------------------
// En la selección, o en todo el mapa si no hay. Devuelven cuántos cambian.
int fill (int t);
int replace (int from, int to);
int swap (int a, int b);

}
