// behaviours.h - Los comportamientos de los tiles (cómo se ven y cómo se
// editan) y el comprobador de bordes de pantalla.
// Copyleft 2026 The Mojon Twins

#pragma once

#include <string>
#include <utility>
#include <vector>

namespace behaviours {

// Edita el comportamiento del tile t (un diálogo con los bits)
void editTile (int t);
// Dibuja el comportamiento del tile t en la esquina de (x, y, w, h)
void drawValue (int t, int x, int y, int w, int h);
// Lo mismo con el valor ya calculado (tiles de los strips)
void drawBeh (int v, int x, int y, int w, int h);
// Edita el comportamiento del tile i del strip k
void editStripTile (int k, int i);

// --- Comprobador ------------------------------------------------------------
// En cada borde entre dos pantallas que se tocan, el jugador que sale por
// una casilla entra por la de enfrente (sale por la derecha en x = 14 y
// entra en x = 0). Si una de las dos es obstáculo (bit 8) y la otra no, se
// puede quedar atascado: es un error. En los bordes del mapa, una casilla
// que no es obstáculo deja salir del mapa: es un aviso (a veces se hace
// a propósito: salir por la izquierda de la columna 0 lleva a la última
// pantalla de la fila de arriba).
struct Issue {
	bool error;
	int screen;								// Para ir a verla
	std::string text;
	std::vector<std::pair<int, int>> cells;	// Casillas del mapa implicadas
};
std::vector<Issue> check ();
// La ventana con la lista (se abre o se actualiza)
void showResults ();
// Las casillas marcadas (para dibujarlas en el mapa)
const std::vector<std::pair<int, int>> &marked ();
bool hasMarks ();
void clearMarks ();

}
