// project.cpp - Ver project.h.
// Copyleft 2026 The Mojon Twins
//
// El fichero .apor es JSON, legible a ojo:
//
//   {
//     "aportador": 1,                       versión del formato
//     "tile": {"w": 16, "h": 16},
//     "screen": {"w": 15, "h": 10},
//     "map": {"w": 1, "h": 24, "rows": [[0, 1, 2, ...], ...]},
//     "enemies_per_screen": 3,
//     "behaviours": [0, 8, 8, ...],         (si se han definido)
//     "screens": [{"hotspot": [x, y, tipo], "enemies": [[tipo, x, y, x2, y2, n, s1, s2], ...]}, ...],
//     "tilesets": [{"name": "ZX", "double_width": false, "source": "...", "png": "base64"}],
//     "current_tileset": 0,
//     "subtilesets": true, "screen_strips": [0, -1, ...],     (MK1v6, si se usan)
//     "strips": [{"name": "w0r1", "source": "...", "png": "base64", "behs": [16 números], "beh_export": "..."}],
//     "exports": {"map": "...", "ene": "...", "behs": "...", "hotspot_bytes": 3}
//   }
//
// Con "map_from": "otro.apor" (relativo a este), el mapa (las filas), los
// comportamientos, los tilesets y los strips son los de ese otro .apor: este
// no los lleva ("map" solo con w y h), y al guardar se guardan en aquel.
// Para niveles que comparten mapa y no enemigos.
//
// Cada fila del mapa va en una línea.

#include "project.h"
#include "base64.h"
#include "json.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

static const int FORMAT = 1;

bool readFile (const std::string &file, std::vector<uint8_t> &data) {
	std::ifstream f (file, std::ios::binary);
	if (!f) return false;
	data.assign (std::istreambuf_iterator<char> (f), std::istreambuf_iterator<char> ());
	return true;
}

void Project::reset (int tw, int th, int sw, int sh, int mw, int mh) {
	*this = Project ();
	tileW = tw; tileH = th; scrW = sw; scrH = sh; mapW = mw; mapH = mh;
	map.assign (widthTiles () * heightTiles (), 0);
	enemies.assign (screens (), std::vector<Enemy> (enemiesPerScreen));
	hotspots.assign (screens (), Hotspot ());
	screenStrip.assign (screens (), -1);
}

void Project::resizeMap (int mw, int mh) {
	std::vector<uint8_t> nm (mw * scrW * mh * scrH, 0);
	int ow = widthTiles (), oh = heightTiles ();
	int nw = mw * scrW, nh = mh * scrH;
	for (int y = 0; y < nh && y < oh; y ++)
		for (int x = 0; x < nw && x < ow; x ++)
			nm [y * nw + x] = map [y * ow + x];
	// Enemigos y hotspots: por pantalla (x, y)
	std::vector<std::vector<Enemy>> ne (mw * mh, std::vector<Enemy> (enemiesPerScreen));
	std::vector<Hotspot> nh2 (mw * mh);
	std::vector<int> ns (mw * mh, -1);
	for (int y = 0; y < mh && y < mapH; y ++)
		for (int x = 0; x < mw && x < mapW; x ++) {
			ne [y * mw + x] = enemies [y * mapW + x];
			nh2 [y * mw + x] = hotspots [y * mapW + x];
			ns [y * mw + x] = screenStrip [y * mapW + x];
		}
	map = nm; enemies = ne; hotspots = nh2; screenStrip = ns;
	mapW = mw; mapH = mh;
	dirty = true;
}

void Project::setEnemiesPerScreen (int n) {
	enemiesPerScreen = n;
	for (auto &e : enemies) e.resize (n);
	dirty = true;
}

int Project::tileCount (const Tileset &ts) const {
	int sw = ts.doubleWidth ? tileW / 2 : tileW;
	if (sw <= 0 || tileH <= 0 || ts.imgW < sw) return 0;
	return (ts.imgW / sw) * (ts.imgH / tileH);
}

// --- Rutas ----------------------------------------------------------------

static std::string dirOf (const std::string &p) {
	size_t i = p.find_last_of ("/\\");
	return i == std::string::npos ? "" : p.substr (0, i + 1);
}

static bool isAbs (const std::string &p) {
	return !p.empty () && (p [0] == '/' || p [0] == '\\' || (p.size () > 1 && p [1] == ':'));
}

static std::string norm (std::string p) {
	for (auto &c : p) if (c == '\\') c = '/';
	return p;
}

std::string Project::relPath (const std::string &abs) const {
	if (path.empty () || !isAbs (abs)) return norm (abs);
	std::string a = norm (abs), b = norm (dirOf (path));
	// Parte común, por directorios
	size_t i = 0, lastSlash = 0;
	while (i < a.size () && i < b.size () && a [i] == b [i]) { if (a [i] == '/') lastSlash = i + 1; i ++; }
	if (lastSlash == 0) return a;				// Otra unidad (Windows)
	std::string rest = a.substr (lastSlash), up;
	for (size_t k = lastSlash; k < b.size (); k ++) if (b [k] == '/') up += "../";
	return up + rest;
}

std::string Project::absPath (const std::string &rel) const {
	if (rel.empty () || isAbs (rel) || path.empty ()) return rel;
	return norm (dirOf (path)) + rel;
}

// --- Guardar y cargar -----------------------------------------------------

// El .apor del mapa compartido (mf, absoluto), relativo al proyecto (file)
static std::string mapFromRel (const std::string &mf, const std::string &file) {
	namespace fs = std::filesystem;
	fs::path dir = fs::absolute (fs::path (file)).lexically_normal ().parent_path ();
	fs::path r = fs::path (mf).lexically_relative (dir);
	return r.empty () ? mf : r.generic_string ();
}

void Project::takeMapOf (const Project &o) {
	// Los enemigos y hotspots, a su pantalla (x, y) en el tamaño nuevo
	std::vector<std::vector<Enemy>> ne (o.mapW * o.mapH, std::vector<Enemy> (enemiesPerScreen));
	std::vector<Hotspot> nh (o.mapW * o.mapH);
	for (int y = 0; y < mapH && y < o.mapH; y ++)
		for (int x = 0; x < mapW && x < o.mapW; x ++) {
			ne [y * o.mapW + x] = enemies [y * mapW + x];
			nh [y * o.mapW + x] = hotspots [y * mapW + x];
		}
	enemies = ne;
	hotspots = nh;
	tileW = o.tileW; tileH = o.tileH; scrW = o.scrW; scrH = o.scrH; mapW = o.mapW; mapH = o.mapH;
	map = o.map;
	behs = o.behs;
	behsDefined = o.behsDefined;
	tilesets = o.tilesets;
	currentTileset = o.currentTileset;
	subtilesets = o.subtilesets;
	strips = o.strips;
	screenStrip = o.screenStrip;
}

bool Project::save (const std::string &file, std::string &err) {
	// Las rutas de exportación se guardan relativas al nuevo sitio
	std::string oldPath = path;
	std::string em = absPath (exportMap), ee = absPath (exportEne), eb = absPath (exportBehs), es = absPath (exportSts);
	// (el mapa compartido: su ruta de verdad, para apuntarlo luego relativo
	// al sitio nuevo, aunque las rutas que nos den sean relativas)
	std::string mf;
	if (!mapFrom.empty ()) {
		namespace fs = std::filesystem;
		mf = fs::absolute (fs::path (absPath (mapFrom))).lexically_normal ().generic_string ();
	}
	// El mapa, a su .apor (sus enemigos y hotspots se quedan como están)
	if (!mf.empty ()) {
		Project o;
		if (!o.load (mf, err)) { err = "el mapa compartido (" + mf + "): " + err; return false; }
		if (!o.mapFrom.empty ()) { err = mf + " tiene a su vez map_from"; return false; }
		o.takeMapOf (*this);
		if (!o.save (mf, err)) { err = "el mapa compartido (" + mf + "): " + err; return false; }
	}
	path = file;

	Json j = Json::object ();
	j.set ("aportador", FORMAT);
	Json t = Json::object (); t.set ("w", tileW); t.set ("h", tileH); j.set ("tile", t);
	Json s = Json::object (); s.set ("w", scrW); s.set ("h", scrH); j.set ("screen", s);
	if (!mf.empty ()) j.set ("map_from", mapFromRel (mf, file));
	Json m = Json::object ();
	m.set ("w", mapW); m.set ("h", mapH);
	if (mf.empty ()) {
		Json rows = Json::array ();
		for (int y = 0; y < heightTiles (); y ++) {
			Json r = Json::array ();
			for (int x = 0; x < widthTiles (); x ++) r.push (tile (x, y));
			rows.push (r);
		}
		m.set ("rows", rows);
	}
	j.set ("map", m);
	j.set ("enemies_per_screen", enemiesPerScreen);
	if (behsDefined && mf.empty ()) {
		Json b = Json::array ();
		for (int v : behs) b.push (v);
		j.set ("behaviours", b);
	}
	Json scr = Json::array ();
	for (int i = 0; i < screens (); i ++) {
		Json o = Json::object ();
		Json h = Json::array (); h.push (hotspots [i].x); h.push (hotspots [i].y); h.push (hotspots [i].type);
		o.set ("hotspot", h);
		Json en = Json::array ();
		for (auto &e : enemies [i]) {
			Json a = Json::array ();
			for (int v : {e.type, e.x, e.y, e.x2, e.y2, e.n, e.s1, e.s2}) a.push (v);
			en.push (a);
		}
		o.set ("enemies", en);
		scr.push (o);
	}
	j.set ("screens", scr);
	if (subtilesets && mf.empty ()) {
		j.set ("subtilesets", true);
		Json st = Json::array ();
		for (int v : screenStrip) st.push (v);
		j.set ("screen_strips", st);
		Json sa = Json::array ();
		for (auto &s : strips) {
			Json o = Json::object ();
			o.set ("name", s.img.name);
			o.set ("source", s.img.source);
			o.set ("png", base64Encode (s.img.png));
			Json b = Json::array ();
			for (int v : s.behs) b.push (v);
			o.set ("behs", b);
			if (!s.exportBeh.empty ()) o.set ("beh_export", s.exportBeh);
			sa.push (o);
		}
		j.set ("strips", sa);
	}
	Json tss = Json::array ();
	if (mf.empty ()) for (auto &ts : tilesets) {
		Json o = Json::object ();
		o.set ("name", ts.name);
		o.set ("double_width", ts.doubleWidth);
		o.set ("source", ts.source);
		o.set ("png", base64Encode (ts.png));
		tss.push (o);
	}
	j.set ("tilesets", tss);
	j.set ("current_tileset", currentTileset);
	Json ex = Json::object ();
	ex.set ("map", relPath (em));
	ex.set ("ene", relPath (ee));
	ex.set ("behs", relPath (eb));
	if (!es.empty ()) ex.set ("sts", relPath (es));
	ex.set ("hotspot_bytes", hotspotBytes);
	j.set ("exports", ex);

	std::string text = jsonWrite (j);
	// A un temporal y luego encima: si algo falla, no se pierde el bueno
	std::string tmp = file + ".tmp";
	{
		std::ofstream f (tmp, std::ios::binary);
		if (!f) { path = oldPath; err = "no puedo escribir " + tmp; return false; }
		f << text;
		if (!f) { path = oldPath; err = "error escribiendo " + tmp; return false; }
	}
	std::remove (file.c_str ());
	if (std::rename (tmp.c_str (), file.c_str ())) { path = oldPath; err = "no puedo renombrar " + tmp; return false; }
	exportMap = relPath (em); exportEne = relPath (ee); exportBehs = relPath (eb); exportSts = relPath (es);
	mapFrom = mf.empty () ? "" : mapFromRel (mf, file);
	dirty = false;
	return true;
}

bool Project::load (const std::string &file, std::string &err) {
	std::vector<uint8_t> data;
	if (!readFile (file, data)) { err = "no puedo abrir " + file; return false; }
	Json j;
	if (!jsonParse (std::string (data.begin (), data.end ()), j, err)) return false;
	if (j.getInt ("aportador", 0) < 1) { err = "no es un proyecto de Aportador"; return false; }
	if (j.getInt ("aportador", 0) > FORMAT) { err = "el proyecto es de una versión más nueva de Aportador"; return false; }

	Project p;
	const Json *t = j.get ("tile"), *s = j.get ("screen"), *m = j.get ("map");
	if (!t || !s || !m) { err = "faltan tile, screen o map"; return false; }
	p.reset (t->getInt ("w", 16), t->getInt ("h", 16), s->getInt ("w", 15), s->getInt ("h", 10),
	         m->getInt ("w", 1), m->getInt ("h", 1));
	if (p.tileW < 1 || p.tileH < 1 || p.scrW < 1 || p.scrH < 1 || p.mapW < 1 || p.mapH < 1)
		{ err = "tamaños imposibles"; return false; }
	const Json *rows = m->get ("rows");
	if (rows && rows->type == Json::Array) {
		for (int y = 0; y < p.heightTiles () && y < (int) rows->a.size (); y ++) {
			const Json &r = rows->a [y];
			for (int x = 0; x < p.widthTiles () && x < (int) r.a.size (); x ++)
				p.setTile (x, y, (uint8_t) r.a [x].asInt ());
		}
	}
	p.setEnemiesPerScreen (j.getInt ("enemies_per_screen", 3));
	if (const Json *b = j.get ("behaviours")) {
		p.behsDefined = true;
		for (int i = 0; i < 256 && i < (int) b->a.size (); i ++) p.behs [i] = b->a [i].asInt ();
	}
	if (const Json *scr = j.get ("screens")) {
		for (int i = 0; i < p.screens () && i < (int) scr->a.size (); i ++) {
			const Json &o = scr->a [i];
			if (const Json *h = o.get ("hotspot")) if (h->a.size () >= 3) {
				p.hotspots [i].x = h->a [0].asInt (); p.hotspots [i].y = h->a [1].asInt (); p.hotspots [i].type = h->a [2].asInt ();
			}
			int slot = 0;
			if (const Json *en = o.get ("enemies")) for (auto &a : en->a) if (a.a.size () >= 8 && slot < p.enemiesPerScreen) {
				Enemy e;
				e.type = a.a [0].asInt (); e.x = a.a [1].asInt (); e.y = a.a [2].asInt (); e.x2 = a.a [3].asInt ();
				e.y2 = a.a [4].asInt (); e.n = a.a [5].asInt (); e.s1 = a.a [6].asInt (); e.s2 = a.a [7].asInt ();
				p.enemies [i][slot ++] = e;
			}
		}
	}
	p.subtilesets = j.getBool ("subtilesets");
	if (const Json *st = j.get ("screen_strips"))
		for (int i = 0; i < p.screens () && i < (int) st->a.size (); i ++) p.screenStrip [i] = st->a [i].asInt ();
	if (const Json *sa = j.get ("strips")) {
		for (auto &o : sa->a) {
			Strip s;
			s.img.name = o.getString ("name", "?");
			s.img.source = o.getString ("source");
			if (!base64Decode (o.getString ("png"), s.img.png)) { err = "el PNG del strip " + s.img.name + " está mal"; return false; }
			if (!decodeTileset (s.img, err)) { err = "strip " + s.img.name + ": " + err; return false; }
			if (const Json *b = o.get ("behs"))
				for (int i = 0; i < 16 && i < (int) b->a.size (); i ++) s.behs [i] = b->a [i].asInt ();
			s.exportBeh = o.getString ("beh_export");
			p.strips.push_back (s);
		}
	}
	if (const Json *tss = j.get ("tilesets")) {
		for (auto &o : tss->a) {
			Tileset ts;
			ts.name = o.getString ("name", "?");
			ts.doubleWidth = o.getBool ("double_width");
			ts.source = o.getString ("source");
			if (!base64Decode (o.getString ("png"), ts.png)) { err = "el PNG del tileset " + ts.name + " está mal"; return false; }
			if (!decodeTileset (ts, err)) { err = "tileset " + ts.name + ": " + err; return false; }
			p.tilesets.push_back (ts);
		}
	}
	p.currentTileset = j.getInt ("current_tileset", 0);
	if (p.currentTileset >= (int) p.tilesets.size ()) p.currentTileset = 0;
	if (const Json *ex = j.get ("exports")) {
		p.exportMap = ex->getString ("map");
		p.exportEne = ex->getString ("ene");
		p.exportBehs = ex->getString ("behs");
		p.exportSts = ex->getString ("sts");
		p.hotspotBytes = ex->getInt ("hotspot_bytes", 3) == 2 ? 2 : 3;
	}
	p.path = file;
	// El mapa de otro .apor
	p.mapFrom = j.getString ("map_from");
	if (!p.mapFrom.empty ()) {
		std::string mf = p.absPath (p.mapFrom);
		Project o;
		if (!o.load (mf, err)) { err = "el mapa compartido (" + p.mapFrom + "): " + err; return false; }
		if (!o.mapFrom.empty ()) { err = p.mapFrom + " tiene a su vez map_from"; return false; }
		p.takeMapOf (o);
	}
	p.dirty = false;
	*this = p;
	return true;
}

// --- Exportar -------------------------------------------------------------

bool Project::writeMap (const std::string &file, std::string &err) const {
	std::ofstream f (file, std::ios::binary);
	if (!f) { err = "no puedo escribir " + file; return false; }
	f.write ((const char *) map.data (), map.size ());
	if (!f) { err = "error escribiendo " + file; return false; }
	return true;
}

// El .ene de ponedor:
//
//   127 bytes  fichero del mapa (texto, relleno con ceros)
//     1 byte   "adjust" (ponedor resta 1 a los tiles del mapa si es 1)
//   128 bytes  fichero del tileset
//     5 bytes  ancho y alto del mapa (pantallas), de la pantalla (tiles),
//              enemigos por pantalla
//   por pantalla, por filas, y por enemigo: tipo, x, y, x2, y2, n, s1, s2
//              (los huecos, todo a 0)
//   por pantalla: x, y, tipo (3 bytes) o xy (x * 16 + y), tipo (2 bytes)

static void putStr (std::ofstream &f, const std::string &s, size_t n) {
	std::string t = s.substr (0, n);
	t.resize (n, '\0');
	f.write (t.data (), n);
}

bool Project::writeEne (const std::string &file, std::string &err) const {
	std::ofstream f (file, std::ios::binary);
	if (!f) { err = "no puedo escribir " + file; return false; }
	// En la cabecera, las rutas relativas al .ene
	Project tmp; tmp.path = file;
	std::string mf = exportMap.empty () ? "" : tmp.relPath (absPath (exportMap));
	std::string tf;
	if (!tilesets.empty ()) tf = tmp.relPath (absPath (tilesets [currentTileset].source));
	for (auto &c : mf) if (c == '/') c = '\\';
	for (auto &c : tf) if (c == '/') c = '\\';
	putStr (f, mf, 127);
	f.put (0);
	putStr (f, tf, 128);
	if (mapW > 255 || mapH > 255 || scrW > 255 || scrH > 255 || enemiesPerScreen > 255)
		{ err = "el .ene solo admite tamaños hasta 255"; return false; }
	f.put ((char) mapW); f.put ((char) mapH); f.put ((char) scrW); f.put ((char) scrH); f.put ((char) enemiesPerScreen);
	for (int s = 0; s < screens (); s ++)
		for (int i = 0; i < enemiesPerScreen; i ++) {
			Enemy e = enemies [s][i];
			for (int v : {e.type, e.x, e.y, e.x2, e.y2, e.n, e.s1, e.s2}) f.put ((char) v);
		}
	for (int s = 0; s < screens (); s ++) {
		const Hotspot &h = hotspots [s];
		int x = h.type ? h.x : 0, y = h.type ? h.y : 0;
		if (hotspotBytes == 2) {
			if (x > 15 || y > 15) { err = "con hotspots de 2 bytes, x e y tienen que ser menores que 16"; return false; }
			f.put ((char) (x * 16 + y));
		} else { f.put ((char) x); f.put ((char) y); }
		f.put ((char) h.type);
	}
	if (!f) { err = "error escribiendo " + file; return false; }
	return true;
}

bool Project::readEne (const std::string &file, std::string &err, std::string &warn) {
	std::vector<uint8_t> d;
	if (!readFile (file, d)) { err = "no puedo abrir " + file; return false; }
	if (d.size () < 261) { err = "es demasiado corto para ser un .ene"; return false; }
	int mw = d [256], mh = d [257], sw = d [258], sh = d [259], ne = d [260];
	int ns = mw * mh;
	size_t base = 261 + (size_t) ns * ne * 8;
	int hb;
	warn.clear ();
	if (d.size () == base + ns * 3) hb = 3;
	else if (d.size () == base + ns * 2) hb = 2;
	else if (d.size () > base + ns * 2) {
		// Algunos .ene viejos llevan algo más al final: se ignora
		hb = d.size () >= base + ns * 3 ? 3 : 2;
		warn += "El .ene tiene " + std::to_string (d.size () - base - ns * hb) + " bytes de más al final (se ignoran); hotspots de " +
			std::to_string (hb) + " bytes.\n";
	} else { err = "el tamaño no cuadra con la cabecera (" + std::to_string (mw) + "x" + std::to_string (mh) + " pantallas)"; return false; }
	if (mw != mapW || mh != mapH) warn += "El .ene es de " + std::to_string (mw) + "x" + std::to_string (mh) + " pantallas y el mapa de " +
		std::to_string (mapW) + "x" + std::to_string (mapH) + ": solo se leen las que coinciden.\n";
	if (sw != scrW || sh != scrH) warn += "El .ene es de pantallas de " + std::to_string (sw) + "x" + std::to_string (sh) + " tiles.\n";
	for (auto &e : enemies) e.assign (ne, Enemy ());
	for (auto &h : hotspots) h = Hotspot ();
	enemiesPerScreen = ne;
	size_t p = 261;
	for (int sy = 0; sy < mh; sy ++)
		for (int sx = 0; sx < mw; sx ++)
			for (int i = 0; i < ne; i ++, p += 8) {
				if (sx >= mapW || sy >= mapH) continue;
				// Tal cual, también los huecos vacíos (tipo 0)
				Enemy e;
				e.type = d [p]; e.x = d [p + 1]; e.y = d [p + 2]; e.x2 = d [p + 3]; e.y2 = d [p + 4];
				e.n = d [p + 5]; e.s1 = d [p + 6]; e.s2 = d [p + 7];
				enemies [sy * mapW + sx][i] = e;
			}
	for (int sy = 0; sy < mh; sy ++)
		for (int sx = 0; sx < mw; sx ++) {
			Hotspot h;
			if (hb == 3) { h.x = d [p]; h.y = d [p + 1]; h.type = d [p + 2]; p += 3; }
			else { h.x = d [p] >> 4; h.y = d [p] & 15; h.type = d [p + 1]; p += 2; }
			if (h.type == 0) h.x = h.y = 0;
			if (sx < mapW && sy < mapH) hotspots [sy * mapW + sx] = h;
		}
	hotspotBytes = hb;
	dirty = true;
	return true;
}

// --- Comportamientos --------------------------------------------------------

bool Project::readBehs (const std::string &file, std::string &err, int &count) {
	std::vector<uint8_t> d;
	if (!readFile (file, d)) { err = "no puedo abrir " + file; return false; }
	std::string t (d.begin (), d.end ());
	// Un config.h: solo lo que hay entre las llaves de comportamiento_tiles
	size_t k = t.find ("comportamiento_tiles");
	if (k != std::string::npos) {
		size_t a = t.find ('{', k), b = t.find ('}', a);
		if (a == std::string::npos || b == std::string::npos) { err = "no encuentro la tabla comportamiento_tiles"; return false; }
		t = t.substr (a + 1, b - a - 1);
	}
	// Fuera comentarios (// y ;, hasta el final de la línea)
	std::string clean;
	bool skip = false;
	for (size_t i = 0; i < t.size (); i ++) {
		if (t [i] == '\n') skip = false;
		if ((t [i] == '/' && i + 1 < t.size () && t [i + 1] == '/') || t [i] == ';') skip = true;
		if (!skip) clean += t [i];
	}
	std::vector<int> v;
	size_t i = 0;
	while (i < clean.size ()) {
		if (isdigit ((unsigned char) clean [i])) {
			size_t j = i;
			while (j < clean.size () && isalnum ((unsigned char) clean [j])) j ++;
			v.push_back ((int) strtol (clean.substr (i, j - i).c_str (), nullptr, 0));
			i = j;
		} else i ++;
	}
	if (v.empty ()) { err = "no hay ningún número"; return false; }
	std::fill (behs.begin (), behs.end (), 0);
	for (size_t n = 0; n < v.size () && n < 256; n ++) behs [n] = v [n] & 255;
	behsDefined = true;
	dirty = true;
	count = (int) std::min<size_t> (v.size (), 256);
	return true;
}

int Project::behsToWrite () const {
	int n = 48;
	for (auto &ts : tilesets) n = std::max (n, std::min (256, tileCount (ts)));
	return n;
}

bool Project::writeBehs (const std::string &file, std::string &err) const {
	std::ofstream f (file, std::ios::binary);
	if (!f) { err = "no puedo escribir " + file; return false; }
	int n = behsToWrite ();
	for (int i = 0; i < n; i ++) f << (i ? "," : "") << behs [i];
	if (!f) { err = "error escribiendo " + file; return false; }
	return true;
}

// --- Subtilesets ----------------------------------------------------------

bool Project::screenUsesStrip (int scr, int exceptX, int exceptY) const {
	int sx = (scr % mapW) * scrW, sy = (scr / mapW) * scrH;
	for (int y = sy; y < sy + scrH; y ++)
		for (int x = sx; x < sx + scrW; x ++) {
			if (x == exceptX && y == exceptY) continue;
			int t = tile (x, y);
			if (t >= 16 && t <= 31) return true;
		}
	return false;
}

bool Project::checkSubtilesets (std::string &err) const {
	char b [256];
	int n = (int) strips.size ();
	for (int scr = 0; scr < screens (); scr ++) {
		int sx = (scr % mapW) * scrW, sy = (scr / mapW) * scrH;
		for (int y = sy; y < sy + scrH; y ++)
			for (int x = sx; x < sx + scrW; x ++)
				if (tile (x, y) > 31) {
					snprintf (b, sizeof b, "la pantalla %d tiene el tile %d en (%d, %d): con subtilesets el mapa solo lleva tiles de 0 a 31",
					          scr, tile (x, y), x - sx, y - sy);
					err = b; return false;
				}
		if (screenUsesStrip (scr) && screenStrip [scr] < 0) {
			snprintf (b, sizeof b, "la pantalla %d usa tiles 16-31 pero no tiene strip (Mapa > Strip de una pantalla)", scr);
			err = b; return false;
		}
		if (screenStrip [scr] >= n) {
			snprintf (b, sizeof b, "la pantalla %d usa el strip %d, pero solo hay %d", scr, screenStrip [scr], n);
			err = b; return false;
		}
	}
	return true;
}

bool Project::writeSts (const std::string &file, std::string &err) const {
	if (!checkSubtilesets (err)) return false;
	FILE *f = fopen (file.c_str (), "wb");
	if (!f) { err = "no puedo escribir " + file; return false; }
	fprintf (f, "# Strip de cada pantalla (Aportador): %d x %d pantallas, -1 = ninguno\n", mapW, mapH);
	for (size_t k = 0; k < strips.size (); k ++)
		fprintf (f, "# %d: %s\n", (int) k, strips [k].img.name.c_str ());
	for (int y = 0; y < mapH; y ++) {
		for (int x = 0; x < mapW; x ++)
			fprintf (f, "%d%s", screenStrip [y * mapW + x], (x == mapW - 1 && y == mapH - 1) ? "" : ", ");
		fprintf (f, "\n");
	}
	fclose (f);
	return true;
}

bool Project::readStripBeh (int k, const std::string &file, std::string &err) {
	std::vector<uint8_t> d;
	if (!readFile (file, d)) { err = "no puedo leer " + file; return false; }
	std::vector<int> v;
	std::string num;
	bool comment = false;
	for (size_t i = 0; i <= d.size (); i ++) {
		char c = i < d.size () ? (char) d [i] : ',';
		if (c == '#') comment = true;
		if (c == '\n') comment = false;
		if (comment) c = ',';
		if (c >= '0' && c <= '9') num += c;
		else if (!num.empty ()) { v.push_back (atoi (num.c_str ())); num.clear (); }
	}
	if (v.size () < 16) { err = file + ": tiene " + std::to_string (v.size ()) + " números, hacen falta 16"; return false; }
	for (int i = 0; i < 16; i ++) strips [k].behs [i] = v [i] & 255;
	return true;
}

bool Project::writeStripBeh (int k, const std::string &file, std::string &err) const {
	FILE *f = fopen (file.c_str (), "wb");
	if (!f) { err = "no puedo escribir " + file; return false; }
	for (int i = 0; i < 16; i ++) fprintf (f, "%d%s", strips [k].behs [i], i < 15 ? ", " : "\n");
	fclose (f);
	return true;
}

void Project::removeStrip (int k) {
	if (k < 0 || k >= (int) strips.size ()) return;
	strips.erase (strips.begin () + k);
	for (auto &s : screenStrip) {
		if (s == k) s = -1;
		else if (s > k) s --;
	}
}
