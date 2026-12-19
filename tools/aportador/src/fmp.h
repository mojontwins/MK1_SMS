// fmp.h - Leer los mapas de Mappy (.fmp) y escribir PNG.
// Copyleft 2026 The Mojon Twins

#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Tileset;

// Un .fmp de Mappy (FMP 0.x): la capa 0 y los gráficos de los bloques.
struct Fmp {
	int mapW = 0, mapH = 0;				// En bloques (tiles)
	int blockW = 0, blockH = 0;			// Pixels por bloque
	// Por casilla, el gráfico del bloque: lo mismo que exporta Mappy en el
	// .map (getBlockValue BLKBG)
	std::vector<int> cells;
	// Los gráficos, en RGB: blockW x blockH x 3 cada uno
	std::vector<std::vector<uint8_t>> gfx;
};

bool readFmp (const std::string &file, Fmp &out, std::string &err);

// ¿Mappy metió un bloque negro al principio? Mira si el gráfico k + 1 del
// FMP es el tile k del tileset (en los primeros tiles). Devuelve 1 si sí, 0
// si no, -1 si no se puede saber (sin tileset, o tamaños distintos).
int fmpShifted (const Fmp &f, const Tileset &ts, int tileW, int tileH);

// Un PNG RGB (sin comprimir: deflate con bloques "stored"; así no hace
// falta zlib). Para hacer un tileset con los gráficos de un FMP.
std::vector<uint8_t> writePng (int w, int h, const std::vector<uint8_t> &rgb);
