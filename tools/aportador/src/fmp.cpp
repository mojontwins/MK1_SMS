// fmp.cpp - Ver fmp.h.
// Copyleft 2026 The Mojon Twins
//
// El formato, de las fuentes de Mappy (mapfunc.c): "FORM", tamaño, "FMAP"
// y trozos (4 letras y su tamaño, big endian):
//   MPHD  cabecera: versión, lsb (orden de los bytes), maptype, ancho y alto
//         del mapa en bloques, tamaño del bloque, profundidad de color,
//         tamaño de la estructura de bloque, número de estructuras y de
//         gráficos
//   BKDT  estructuras de bloque: la primera palabra es el gráfico de fondo
//         (en maptype 0, en bytes desde el principio de BGFX)
//   BGFX  los gráficos de los bloques (8 bits con paleta CMAP, o 15/16, 24 o
//         32 bits por pixel)
//   CMAP  la paleta (8 bits)
//   BODY  la capa 0: un short por casilla (en maptype 0, en bytes desde el
//         principio de BKDT; negativo = animación; en 2 y 3, comprimido)

#include "fmp.h"
#include "project.h"

#include <algorithm>
#include <cstring>

namespace {

struct Reader {
	const std::vector<uint8_t> &d;
	bool lsb = true;
	uint32_t be32 (size_t p) const { return (d [p] << 24) | (d [p + 1] << 16) | (d [p + 2] << 8) | d [p + 3]; }
	int s16 (size_t p) const { return (int16_t) (lsb ? (d [p] | (d [p + 1] << 8)) : ((d [p] << 8) | d [p + 1])); }
	int s32 (size_t p) const {
		return (int32_t) (lsb ? (d [p] | (d [p + 1] << 8) | (d [p + 2] << 16) | ((uint32_t) d [p + 3] << 24))
		                      : (((uint32_t) d [p] << 24) | (d [p + 1] << 16) | (d [p + 2] << 8) | d [p + 3]));
	}
};

}

bool readFmp (const std::string &file, Fmp &out, std::string &err) {
	std::vector<uint8_t> d;
	if (!readFile (file, d)) { err = "no puedo abrir " + file; return false; }
	if (d.size () < 12 || memcmp (d.data (), "FORM", 4) || memcmp (d.data () + 8, "FMAP", 4)) { err = "no es un FMP de Mappy"; return false; }
	Reader r {d};
	// Los trozos
	size_t mphd = 0, bkdt = 0, bgfx = 0, cmap = 0, body = 0;
	size_t mphdSz = 0, bkdtSz = 0, bgfxSz = 0, cmapSz = 0, bodySz = 0;
	for (size_t p = 12; p + 8 <= d.size (); ) {
		uint32_t sz = r.be32 (p + 4);
		if (p + 8 + sz > d.size ()) { err = "el FMP está cortado"; return false; }
		std::string id ((const char *) &d [p], 4);
		if (id == "MPHD") { mphd = p + 8; mphdSz = sz; }
		else if (id == "BKDT") { bkdt = p + 8; bkdtSz = sz; }
		else if (id == "BGFX") { bgfx = p + 8; bgfxSz = sz; }
		else if (id == "CMAP") { cmap = p + 8; cmapSz = sz; }
		else if (id == "BODY") { body = p + 8; bodySz = sz; }
		p += 8 + sz;
	}
	if (!mphd || !bkdt || !body || mphdSz < 24) { err = "al FMP le falta MPHD, BKDT o BODY"; return false; }
	if (d [mphd] > 1) { err = "es un FMP demasiado nuevo"; return false; }
	r.lsb = d [mphd + 2] == 1;
	int type = d [mphd + 3];
	if (type > 3) { err = "tipo de mapa desconocido"; return false; }
	out.mapW = r.s16 (mphd + 4); out.mapH = r.s16 (mphd + 6);
	out.blockW = r.s16 (mphd + 12); out.blockH = r.s16 (mphd + 14);
	int depth = r.s16 (mphd + 16), bss = r.s16 (mphd + 18);
	int ngfx = r.s16 (mphd + 22);
	if (out.mapW <= 0 || out.mapH <= 0 || out.blockW <= 0 || out.blockH <= 0 || bss <= 0) { err = "cabecera imposible"; return false; }
	int bpp = (depth + 1) / 8;
	int gsz = out.blockW * out.blockH * bpp;

	// Estructuras de bloque: su gráfico de fondo
	std::vector<int> bg;
	for (size_t i = 0; i + 4 <= bkdtSz; i += bss) {
		int off = r.s32 (bkdt + i);
		bg.push_back (type == 0 ? off / gsz : off);
	}

	// La capa 0
	std::vector<int> strs;
	strs.reserve (out.mapW * out.mapH);
	size_t p = body, end = body + bodySz;
	auto word = [&] () { int v = p + 2 <= end ? r.s16 (p) : 0; p += 2; return v; };
	if (type < 2) {
		for (int i = 0; i < out.mapW * out.mapH; i ++) {
			int v = word ();
			if (v < 0) v = 0;					// Animaciones: como el bloque 0
			else if (type == 0) v /= bss;
			strs.push_back (v);
		}
	} else {
		// Comprimidos: por filas, k > 0 = k valores; k < 0 = -k veces el
		// siguiente (tipo 2) o una copia de -k desde un desplazamiento (3)
		for (int y = 0; y < out.mapH; y ++) {
			int x = 0;
			while (x < out.mapW && p < end) {
				int k = word ();
				if (k > 0) { while (k -- && x < out.mapW) { int v = word (); strs.push_back (std::max (0, v)); x ++; } }
				else if (k < 0) {
					if (type == 2) { int v = std::max (0, word ()); while (k ++ && x < out.mapW) { strs.push_back (v); x ++; } }
					else {
						int off = word ();
						long from = (long) strs.size () + off;
						while (k ++ && x < out.mapW) { strs.push_back (from >= 0 && from < (long) strs.size () ? strs [from] : 0); from ++; x ++; }
					}
				}
			}
			while (x ++ < out.mapW) strs.push_back (0);
		}
	}
	out.cells.resize (strs.size ());
	for (size_t i = 0; i < strs.size (); i ++)
		out.cells [i] = strs [i] < (int) bg.size () ? std::max (0, bg [strs [i]]) : 0;

	// Los gráficos
	out.gfx.clear ();
	if (bgfx) {
		int n = std::min<int> (ngfx > 0 ? ngfx : 0x7fffffff, (int) (bgfxSz / gsz));
		for (int g = 0; g < n; g ++) {
			std::vector<uint8_t> rgb (out.blockW * out.blockH * 3);
			const uint8_t *s = &d [bgfx + (size_t) g * gsz];
			for (int i = 0; i < out.blockW * out.blockH; i ++) {
				uint8_t *o = &rgb [i * 3];
				switch (bpp) {
					case 1: {
						int c = s [i];
						if (cmap && (size_t) c * 3 + 2 < cmapSz) { o [0] = d [cmap + c * 3]; o [1] = d [cmap + c * 3 + 1]; o [2] = d [cmap + c * 3 + 2]; }
						else o [0] = o [1] = o [2] = (uint8_t) c;
						break;
					}
					case 2: {
						// 16 bits (5-6-5) o 15 (5-5-5), el byte alto primero
						int v = (s [i * 2] << 8) | s [i * 2 + 1];
						if (depth == 15) { o [0] = ((v >> 10) & 31) << 3; o [1] = ((v >> 5) & 31) << 3; o [2] = (v & 31) << 3; }
						else { o [0] = ((v >> 11) & 31) << 3; o [1] = ((v >> 5) & 63) << 2; o [2] = (v & 31) << 3; }
						break;
					}
					case 3: o [0] = s [i * 3]; o [1] = s [i * 3 + 1]; o [2] = s [i * 3 + 2]; break;
					default: o [0] = s [i * 4 + 1]; o [1] = s [i * 4 + 2]; o [2] = s [i * 4 + 3]; break;
				}
			}
			out.gfx.push_back (rgb);
		}
	}
	return true;
}

int fmpShifted (const Fmp &f, const Tileset &ts, int tileW, int tileH) {
	if (f.blockW != tileW || f.blockH != tileH || ts.doubleWidth || ts.imgW < tileW || f.gfx.size () < 3) return -1;
	int cols = ts.imgW / tileW, n = cols * (ts.imgH / tileH);
	// Cuántos gráficos coinciden con el tile k (sin desplazar) o el k - 1
	auto same = [&] (int g, int t) {
		if (g < 0 || g >= (int) f.gfx.size () || t < 0 || t >= n) return false;
		int ox = (t % cols) * tileW, oy = (t / cols) * tileH;
		for (int y = 0; y < tileH; y ++)
			for (int x = 0; x < tileW; x ++)
				for (int c = 0; c < 3; c ++)
					if (f.gfx [g][(y * tileW + x) * 3 + c] != ts.rgb [((oy + y) * ts.imgW + ox + x) * 3 + c]) return false;
		return true;
	};
	int plain = 0, shifted = 0;
	int m = std::min<int> ((int) f.gfx.size (), 16);
	for (int g = 1; g < m; g ++) { plain += same (g, g); shifted += same (g, g - 1); }
	if (shifted > plain) return 1;
	if (plain > shifted) return 0;
	return -1;
}

// --- PNG ------------------------------------------------------------------

namespace {

uint32_t crcTable [256];
bool crcReady = false;

uint32_t crc32 (const uint8_t *p, size_t n, uint32_t c = 0xffffffff) {
	if (!crcReady) {
		for (uint32_t i = 0; i < 256; i ++) {
			uint32_t k = i;
			for (int j = 0; j < 8; j ++) k = (k & 1) ? 0xedb88320 ^ (k >> 1) : k >> 1;
			crcTable [i] = k;
		}
		crcReady = true;
	}
	for (size_t i = 0; i < n; i ++) c = crcTable [(c ^ p [i]) & 255] ^ (c >> 8);
	return c;
}

void put32 (std::vector<uint8_t> &o, uint32_t v) {
	o.push_back (v >> 24); o.push_back (v >> 16); o.push_back (v >> 8); o.push_back (v);
}

void chunk (std::vector<uint8_t> &o, const char *id, const std::vector<uint8_t> &data) {
	put32 (o, (uint32_t) data.size ());
	size_t start = o.size ();
	o.insert (o.end (), id, id + 4);
	o.insert (o.end (), data.begin (), data.end ());
	put32 (o, crc32 (&o [start], o.size () - start) ^ 0xffffffff);
}

}

std::vector<uint8_t> writePng (int w, int h, const std::vector<uint8_t> &rgb) {
	std::vector<uint8_t> o = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
	std::vector<uint8_t> ihdr;
	put32 (ihdr, w); put32 (ihdr, h);
	ihdr.insert (ihdr.end (), {8, 2, 0, 0, 0});		// 8 bits, RGB
	chunk (o, "IHDR", ihdr);
	// Las filas, cada una con su filtro (0 = ninguno)
	std::vector<uint8_t> raw;
	for (int y = 0; y < h; y ++) {
		raw.push_back (0);
		raw.insert (raw.end (), rgb.begin () + (size_t) y * w * 3, rgb.begin () + (size_t) (y + 1) * w * 3);
	}
	// zlib con bloques sin comprimir
	std::vector<uint8_t> z = {0x78, 0x01};
	for (size_t p = 0; p < raw.size () || p == 0; ) {
		size_t n = std::min<size_t> (65535, raw.size () - p);
		bool last = p + n >= raw.size ();
		z.push_back (last ? 1 : 0);
		z.push_back (n & 255); z.push_back (n >> 8);
		z.push_back (~n & 255); z.push_back ((~n >> 8) & 255);
		z.insert (z.end (), raw.begin () + p, raw.begin () + p + n);
		p += n;
		if (last) break;
	}
	uint32_t a = 1, b = 0;
	for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
	put32 (z, (b << 16) | a);
	chunk (o, "IDAT", z);
	chunk (o, "IEND", {});
	return o;
}
