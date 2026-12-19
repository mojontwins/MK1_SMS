// ponedor.h - El modo ponedor: enemigos y hotspots sobre el mapa.
// Copyleft 2026 The Mojon Twins
//
// Como en ponedor:
// * Clic izquierdo en una casilla vacía: enemigo nuevo. Pide el tipo; luego
//   un segundo clic en la misma pantalla marca el final de la trayectoria
//   (mientras, una línea sigue al ratón) y pide n, s1 y s2. ESC cancela.
// * Clic izquierdo en el principio (cuadrado) o el final (círculo) de un
//   enemigo: lo edita (o lo borra). Arrastrándolo, se mueve ese extremo.
// * Clic derecho: el hotspot de la pantalla (tipo 0 = quitarlo). Se puede
//   arrastrar a otra casilla con el botón izquierdo.
// Los números van en hexadecimal, como en ponedor.

#pragma once

#include <string>

class MapCanvas;

namespace ponedor {
	// Dibuja enemigos y hotspots de las pantallas que se ven.
	// (ox, oy) = posición en pantalla del pixel (0, 0) del mapa.
	void draw (int ox, int oy, int tw, int th, int hoverX, int hoverY);
	// Eventos del ratón y el teclado en modo ponedor. (tx, ty): tile del
	// mapa bajo el ratón; in = dentro del mapa. Devuelve 1 si lo usa.
	int handle (MapCanvas *c, int event, int tx, int ty, bool in);
	// Qué hay en la casilla (para el HUD), o ""
	std::string info (int tx, int ty);
	// Se está poniendo un enemigo (esperando el segundo clic)
	bool laying ();
	void cancel ();
}
