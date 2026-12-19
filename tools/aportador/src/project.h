// project.h - El proyecto de Aportador: mapa, tilesets, enemigos, hotspots,
// comportamientos y adónde se exporta cada cosa. Todo va en un fichero
// .apor (JSON, ver project.cpp).
// Copyleft 2026 The Mojon Twins

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Un tileset: el PNG tal cual (se guarda dentro del proyecto) y, ya
// decodificado, en RGB. Los tiles se cuentan por filas, de izquierda a
// derecha y de arriba abajo, empezando por el 0, sin añadir nada.
struct Tileset {
	std::string name;					// "ZX", "CPC", "GB"...
	std::string source;					// De dónde se importó (para reimportar)
	bool doubleWidth = false;			// Pixels el doble de anchos (CPC modo 0)
	std::vector<uint8_t> png;			// El fichero PNG
	// Decodificado (no se guarda): imgW x imgH pixels RGB
	int imgW = 0, imgH = 0;
	std::vector<uint8_t> rgb;
	// Revisión: cambia cada vez que se decodifica (para las cachés de dibujo)
	unsigned revision = 0;
};

// Un strip intercambiable (subtilesets, MK1v6): 16 tiles en su propio PNG
// (normalmente 256x16, como w0r1.png en Key to Time), con sus 16
// comportamientos, que se exportan en un .beh (16 números separados por
// comas) para la herramienta strip.
struct Strip {
	Tileset img;
	std::vector<int> behs = std::vector<int> (16, 0);
	std::string exportBeh;				// .beh (relativo al proyecto si se puede)
};

// Un enemigo, como en ponedor y en el .ene: tipo, casilla de inicio (x, y)
// y de final (x2, y2) dentro de la pantalla, y tres números más que
// interpreta cada motor (n, s1, s2; en MK1, n es la velocidad). Cada
// pantalla tiene enemiesPerScreen huecos; type 0 = hueco vacío (el orden
// importa: el motor y los scripts cuentan los enemigos por su hueco).
struct Enemy {
	int type = 0, x = 0, y = 0, x2 = 0, y2 = 0, n = 0, s1 = 0, s2 = 0;
};

// Hotspot: uno por pantalla, en una casilla. type 0 = no hay. Se dibuja con
// el tile 16 + type (el tipo 3, con el 16).
struct Hotspot {
	int x = 0, y = 0, type = 0;
};

struct Project {
	// Tamaños (los de MK1 por defecto)
	int tileW = 16, tileH = 16;			// Pixels por tile
	int scrW = 15, scrH = 10;			// Tiles por pantalla
	int mapW = 1, mapH = 1;				// Pantallas
	int enemiesPerScreen = 3;

	// El mapa entero, fila a fila: (mapW * scrW) x (mapH * scrH) tiles
	std::vector<uint8_t> map;

	std::vector<Tileset> tilesets;
	int currentTileset = 0;

	// Comportamiento de cada tile (256; solo se exportan los que hay)
	std::vector<int> behs = std::vector<int> (256, 0);
	bool behsDefined = false;

	// Por pantalla
	std::vector<std::vector<Enemy>> enemies;
	std::vector<Hotspot> hotspots;

	// Subtilesets (MK1v6, ENABLE_SUBTILESETS). Los tiles 16-31 del mapa salen
	// de uno de los strips de la lista, el que elige cada pantalla; los
	// tiles 0-15 y 32-47 son los del tileset. Los tiles 32-47 son el strip de
	// objetos, que no va en el mapa.
	bool subtilesets = false;
	std::vector<Strip> strips;			// Como mucho MAX_STRIPS
	std::vector<int> screenStrip;		// Strip de cada pantalla (-1 = ninguno)
	static const int MAX_STRIPS = 16;
	// En la paleta (y en el tile actual), los tiles de los strips van a
	// partir de STRIP_CODE: STRIP_CODE + 16 * strip + tile
	static const int STRIP_CODE = 256;

	// El mapa de otro proyecto (relativo a este si se puede; "" = el suyo):
	// el mapa, los comportamientos, los tilesets y los strips son los de
	// ese .apor, y se guardan en él; este guarda sus enemigos y hotspots.
	// Así varios niveles con el mismo mapa y distintos enemigos tienen una
	// sola copia del mapa. Ese .apor no puede tener a su vez map_from.
	std::string mapFrom;

	// Exportación: rutas (relativas al proyecto si se puede) y formato
	std::string exportMap, exportEne, exportBehs, exportSts;
	int hotspotBytes = 3;				// .ene con hotspots de 3 bytes (o 2)

	// --- Lo que no se guarda ---
	std::string path;					// El .apor ("" = sin guardar)
	bool dirty = false;

	int widthTiles () const { return mapW * scrW; }
	int heightTiles () const { return mapH * scrH; }
	int screens () const { return mapW * mapH; }

	uint8_t tile (int x, int y) const { return map [y * widthTiles () + x]; }
	void setTile (int x, int y, uint8_t t) { map [y * widthTiles () + x] = t; }

	// Un proyecto nuevo y vacío (todo a 0)
	void reset (int tw, int th, int sw, int sh, int mw, int mh);
	// Cambia el tamaño del mapa en pantallas: lo que había se queda en su
	// sitio (arriba a la izquierda) y lo nuevo, a 0.
	void resizeMap (int mw, int mh);

	// El tileset que se está viendo (o nullptr)
	Tileset *tileset () { return currentTileset < (int) tilesets.size () ? &tilesets [currentTileset] : nullptr; }
	// Cuántos tiles tiene un tileset con el tamaño de tile del proyecto
	int tileCount (const Tileset &ts) const;

	bool load (const std::string &file, std::string &err);
	bool save (const std::string &file, std::string &err);

	// Lo que va en el .apor de mapFrom (el mapa y lo que va con él), de otro
	// proyecto: los enemigos y hotspots se quedan, en su pantalla (x, y)
	void takeMapOf (const Project &o);

	// Exportación (fase 1: el mapa en el formato .MAP de Mappy: un byte por
	// tile, fila a fila de todo el mapa)
	bool writeMap (const std::string &file, std::string &err) const;
	// El .ene de ponedor (hotspots de hotspotBytes bytes). mapFile y
	// tilesFile van en la cabecera, para que ponedor lo pueda abrir.
	bool writeEne (const std::string &file, std::string &err) const;
	// Lee un .ene: enemigos y hotspots (no toca el mapa). Si las pantallas
	// no coinciden, se queda con las que caben y lo dice en warn. Los
	// hotspots de 2 o 3 bytes se detectan por el tamaño del fichero.
	bool readEne (const std::string &file, std::string &err, std::string &warn);
	// Comportamientos: behs.txt (números separados por comas), o el
	// config.h de MK1 (la tabla comportamiento_tiles), o cualquier lista de
	// números. Se escriben como behs.txt: tantos como tiles tiene el
	// tileset, y al menos 48 (los que lee buildlevel).
	bool readBehs (const std::string &file, std::string &err, int &count);
	bool writeBehs (const std::string &file, std::string &err) const;
	int behsToWrite () const;

	// --- Subtilesets ---
	// Pantalla de una casilla del mapa
	int screenOf (int tx, int ty) const { return (ty / scrH) * mapW + tx / scrW; }
	// El strip con el que se ve el tile t del mapa en la pantalla scr, o -1
	// si se ve con el tileset
	int stripFor (int scr, int t) const {
		if (!subtilesets || t < 16 || t > 31) return -1;
		int k = screenStrip [scr];
		return (k >= 0 && k < (int) strips.size ()) ? k : -1;
	}
	// Comportamiento del tile t del mapa en la pantalla scr
	int behOf (int scr, int t) const {
		int k = stripFor (scr, t);
		return k >= 0 ? strips [k].behs [t - 16] : behs [t];
	}
	// Comportamiento de un código de la paleta (tile del tileset o de un strip)
	int behOfCode (int c) const {
		if (c >= STRIP_CODE) return strips [(c - STRIP_CODE) / 16].behs [(c - STRIP_CODE) % 16];
		return behs [c];
	}
	// Lee o escribe el .beh de un strip
	bool readStripBeh (int k, const std::string &file, std::string &err);
	bool writeStripBeh (int k, const std::string &file, std::string &err) const;
	// Quita un strip: las pantallas que lo usaban se quedan sin strip y las
	// que usaban uno posterior pasan al anterior
	void removeStrip (int k);
	// ¿Usa la pantalla tiles 16-31? (sin contar la casilla exceptX, exceptY)
	bool screenUsesStrip (int scr, int exceptX = -1, int exceptY = -1) const;
	// Comprueba el mapa para exportarlo con subtilesets: tiles de 0 a 31,
	// cada pantalla que usa 16-31 con su strip, y que el strip exista.
	bool checkSubtilesets (std::string &err) const;
	// El .sts para mklevel: el strip de cada pantalla, separados por comas
	// (-1 = ninguno)
	bool writeSts (const std::string &file, std::string &err) const;

	// Enemigos que hay en una pantalla (huecos ocupados)
	int enemyCount (int scr) const { int n = 0; for (auto &e : enemies [scr]) if (e.type) n ++; return n; }
	// Cambia los huecos por pantalla (los que sobran se pierden)
	void setEnemiesPerScreen (int n);

	// Rutas: relativa al proyecto para guardarla, absoluta para usarla
	std::string relPath (const std::string &abs) const;
	std::string absPath (const std::string &rel) const;
};

// Decodifica el PNG del tileset (rgb, imgW, imgH). En tileset.cpp, con FLTK.
bool decodeTileset (Tileset &ts, std::string &err);
bool readFile (const std::string &file, std::vector<uint8_t> &data);
