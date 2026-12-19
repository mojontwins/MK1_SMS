// apor2sms - Aportador projects (.apor) for the MK1_SMS build (no GUI, no FLTK).
// Copyleft 2026 The Mojon Twins
//
// Adapted from apor2mk1 (Churrera). Uses Aportador's own project code
// (project.cpp, json.cpp, base64.cpp), so it reads exactly what it writes.
//
//   apor2sms level.apor [options]
//     --info                       print the project's sizes (KEY=VALUE, one per line)
//     --map FILE                   raw .map (one byte per tile), for rawmapchrrom
//     --maplist FILE LOCK PREFIX   rawmapchrrom's list: one line for the last --map
//     --mapadd FILE LOCK PREFIX    the same, after the maps FILE already has (level 2 on)
//     --ene FILE                   ponedor .ene, for eneexp3
//     --behs FILE LABEL            C header with the tile behaviours: LABEL []
//     --header FILE PREFIX         C header: PREFIX_MAP_W, _MAP_H, _OBJECTS, _KEYS, _REFILLS
//
//   apor2sms --new level.apor [import options]   (import an old project)
//     --map-in FILE        raw .map
//     --ene-in FILE        .ene (2 or 3 byte hotspots: detected)
//     --behs-in FILE       behs.txt (comma separated behaviours)
//     --tileset-in FILE    tileset PNG
//     --size MW MH         map size in screens (default: from the .ene)
//     --fixmappy           subtract 1 from every map tile (Mappy's black tile)
//
// Exit code 0 on success; errors and warnings go to stderr.

#include "project.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// Fixed by the engine: 16 x 12 screens of 16 x 16 tiles, 3 enemies, 48 tiles
static const int SCR_W = 16, SCR_H = 12, TILE = 16, ENEMS = 3, MAX_TILES = 48;

// No FLTK here: only the size of the PNG is needed (tileCount)
static unsigned be32 (const uint8_t *p) { return (unsigned) p [0] << 24 | p [1] << 16 | p [2] << 8 | p [3]; }

bool decodeTileset (Tileset &ts, std::string &err) {
	const std::vector<uint8_t> &p = ts.png;
	static const uint8_t sig [8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
	if (p.size () < 24 || memcmp (p.data (), sig, 8) || memcmp (p.data () + 12, "IHDR", 4)) {
		err = "not a PNG";
		return false;
	}
	ts.imgW = (int) be32 (p.data () + 16);
	ts.imgH = (int) be32 (p.data () + 20);
	ts.rgb.clear ();
	ts.revision ++;
	return true;
}

static int fail (const std::string &s) {
	fprintf (stderr, "apor2sms: ERROR: %s\n", s.c_str ());
	return 1;
}

static void warning (const std::string &s) {
	fprintf (stderr, "apor2sms: warning: %s\n", s.c_str ());
}

static std::string at (int s, int x, int y) {
	return "screen " + std::to_string (s) + ", tile (" + std::to_string (x) + ", " + std::to_string (y) + ")";
}

static bool readRawMap (Project &p, const std::string &file, bool fixMappy, std::string &err) {
	std::vector<uint8_t> d;
	if (!readFile (file, d)) { err = "can't read " + file; return false; }
	size_t n = (size_t) p.widthTiles () * p.heightTiles ();
	if (d.size () != n) {
		err = file + ": " + std::to_string (d.size ()) + " bytes; a " + std::to_string (p.mapW) + "x" + std::to_string (p.mapH) +
			" map has " + std::to_string (n);
		return false;
	}
	for (size_t i = 0; i < n; i ++) p.map [i] = (uint8_t) (fixMappy && d [i] ? d [i] - 1 : d [i]);
	return true;
}

static int countHotspots (const Project &p, int type) {
	int n = 0;
	for (auto &h : p.hotspots) if (h.type == type) n ++;
	return n;
}

// What the engine can't do is an error; what looks like a mistake, a warning
static bool check (const Project &p, std::string &err) {
	if (p.scrW != SCR_W || p.scrH != SCR_H || p.tileW != TILE || p.tileH != TILE) {
		err = "MK1_SMS needs 16x16 tiles and 16x12 screens; this project has " + std::to_string (p.tileW) + "x" + std::to_string (p.tileH) +
			" tiles and " + std::to_string (p.scrW) + "x" + std::to_string (p.scrH) + " screens";
		return false;
	}
	if (p.enemiesPerScreen != ENEMS) { err = "MK1_SMS needs 3 enemies per screen; this project has " + std::to_string (p.enemiesPerScreen); return false; }
	if (p.subtilesets) { err = "MK1_SMS doesn't have subtilesets (Mapa > Propiedades)"; return false; }

	for (int y = 0; y < p.heightTiles (); y ++)
		for (int x = 0; x < p.widthTiles (); x ++)
			if (p.tile (x, y) >= MAX_TILES) {
				err = at (p.screenOf (x, y), x % SCR_W, y % SCR_H) + ": tile " + std::to_string (p.tile (x, y)) + "; the tilesets have 48 (0-47)";
				return false;
			}

	for (int s = 0; s < p.screens (); s ++)
		for (auto &e : p.enemies [s]) {
			int t = e.type & 0x3f;
			if (e.type == 255 || t < 1 || t > 4) continue;			// only the linear ones have a trip
			int step = e.n & 15;									// as enems_load does
			if (step > 1) step >>= 1;
			if (!step) continue;
			if ((abs (e.x2 - e.x) * 16) % step || (abs (e.y2 - e.y) * 16) % step)
				warning (at (s, e.x, e.y) + ": the enemy's trip is not a whole number of steps (speed " + std::to_string (e.n) + "): it will run away. Use 1, 2 or 4");
			if (t == 4 && e.x != e.x2 && e.y != e.y2)
				warning (at (s, e.x, e.y) + ": a platform that moves diagonally may not work well");
		}

	// The game uses the PNG in gfx/; the project has a copy, to draw the map
	if (!p.tilesets.empty ()) {
		const Tileset &ts = p.tilesets [p.currentTileset];
		std::vector<uint8_t> d;
		if (!ts.source.empty () && readFile (p.absPath (ts.source), d) && d != ts.png)
			warning (ts.source + " has changed: to see it in Aportador, Archivo > Reimportar el tileset actual");
	}
	return true;
}

static int usage () {
	fprintf (stderr,
		"usage: apor2sms level.apor [--info] [--map F] [--maplist F LOCK PREFIX] [--mapadd F LOCK PREFIX]\n"
		"                [--ene F] [--behs F LABEL] [--header F PREFIX]\n"
		"       apor2sms --new level.apor [--map-in F] [--ene-in F] [--behs-in F] [--tileset-in F]\n"
		"                [--size MW MH] [--fixmappy]\n");
	return 1;
}

static int newProject (int argc, char **argv) {
	if (argc < 3) return usage ();
	std::string out = argv [2], mapIn, eneIn, behsIn, tsIn, err, warn;
	int mw = 0, mh = 0;
	bool fixMappy = false;

	for (int i = 3; i < argc; i ++) {
		std::string a = argv [i];
		if (a == "--map-in" && i + 1 < argc) mapIn = argv [++ i];
		else if (a == "--ene-in" && i + 1 < argc) eneIn = argv [++ i];
		else if (a == "--behs-in" && i + 1 < argc) behsIn = argv [++ i];
		else if (a == "--tileset-in" && i + 1 < argc) tsIn = argv [++ i];
		else if (a == "--size" && i + 2 < argc) { mw = atoi (argv [i + 1]); mh = atoi (argv [i + 2]); i += 2; }
		else if (a == "--fixmappy") fixMappy = true;
		else return fail ("unknown option " + a);
	}

	if (!mw && !eneIn.empty ()) {
		std::vector<uint8_t> d;
		if (readFile (eneIn, d) && d.size () > 261) { mw = d [256]; mh = d [257]; }
	}
	if (mw <= 0 || mh <= 0) return fail ("map size unknown: use --size MW MH");

	Project p;
	p.reset (TILE, TILE, SCR_W, SCR_H, mw, mh);
	p.path = out;
	if (!tsIn.empty ()) {
		Tileset ts;
		ts.name = "SMS";
		// Relative to the project (relPath needs both paths absolute, or both
		// from the same folder)
		Project from; from.path = "/" + out;
		ts.source = tsIn [0] == '/' || (tsIn.size () > 1 && tsIn [1] == ':') ? p.relPath (tsIn) : from.relPath ("/" + tsIn);
		if (!readFile (tsIn, ts.png)) return fail ("can't read " + tsIn);
		if (!decodeTileset (ts, err)) return fail (tsIn + ": " + err);
		p.tilesets.push_back (ts);
	}
	if (!mapIn.empty () && !readRawMap (p, mapIn, fixMappy, err)) return fail (err);
	if (!eneIn.empty () && !p.readEne (eneIn, err, warn)) return fail (err);
	if (!warn.empty ()) warning (warn);
	if (!behsIn.empty ()) { int n; if (!p.readBehs (behsIn, err, n)) return fail (err); }
	p.hotspotBytes = 3;
	if (!check (p, err)) return fail (err);
	if (!p.save (out, err)) return fail (err);
	printf ("apor2sms: wrote %s (%dx%d screens)\n", out.c_str (), mw, mh);
	return 0;
}

int main (int argc, char **argv) {
	if (argc < 2) return usage ();
	if (!strcmp (argv [1], "--new")) return newProject (argc, argv);

	std::string err, lastMap;
	Project p;
	if (!p.load (argv [1], err)) return fail (std::string (argv [1]) + ": " + err);
	if (!check (p, err)) return fail (err);
	p.hotspotBytes = 3;				// what eneexp3 reads

	for (int i = 2; i < argc; i ++) {
		std::string a = argv [i];
		int left = argc - i - 1;
		if (a == "--info") {
			printf ("MAP_W=%d\nMAP_H=%d\nOBJECTS=%d\nKEYS=%d\nREFILLS=%d\n", p.mapW, p.mapH,
				countHotspots (p, 1), countHotspots (p, 2), countHotspots (p, 3));
		} else if (a == "--map" && left >= 1) {
			lastMap = argv [++ i];
			if (!p.writeMap (lastMap, err)) return fail (err);
		} else if (a == "--ene" && left >= 1) {
			if (!p.writeEne (argv [++ i], err)) return fail (err);
		} else if ((a == "--maplist" || a == "--mapadd") && left >= 3) {
			if (lastMap.empty ()) return fail (a + " goes after --map");
			FILE *f = fopen (argv [i + 1], a == "--mapadd" ? "a" : "w");
			if (!f) return fail (std::string ("can't write ") + argv [i + 1]);
			fprintf (f, "%s,%d,%d,%s,prefix=%s\n", lastMap.c_str (), p.mapW, p.mapH, argv [i + 2], argv [i + 3]);
			fclose (f);
			i += 3;
		} else if (a == "--behs" && left >= 2) {
			if (!p.behsDefined) warning ("the tiles have no behaviours (right click on the palette, in Aportador)");
			FILE *f = fopen (argv [i + 1], "w");
			if (!f) return fail (std::string ("can't write ") + argv [i + 1]);
			fprintf (f, "// Generated by apor2sms from %s. Don't edit: the behaviours\n// are in the project (Aportador: right click on the palette).\n\n", argv [1]);
			fprintf (f, "const unsigned char %s [] = {\n", argv [i + 2]);
			for (int t = 0; t < MAX_TILES; t ++) fprintf (f, "%s%2d%s", t % 16 ? "" : "\t", p.behs [t], t == MAX_TILES - 1 ? "\n" : t % 16 == 15 ? ",\n" : ",");
			fprintf (f, "};\n");
			fclose (f);
			i += 2;
		} else if (a == "--header" && left >= 2) {
			FILE *f = fopen (argv [i + 1], "w");
			if (!f) return fail (std::string ("can't write ") + argv [i + 1]);
			const char *x = argv [i + 2];
			fprintf (f, "// Generated by apor2sms from %s. Don't edit.\n\n", argv [1]);
			fprintf (f, "#define %s_MAP_W\t\t%d\n#define %s_MAP_H\t\t%d\n", x, p.mapW, x, p.mapH);
			fprintf (f, "#define %s_OBJECTS\t\t%d\n#define %s_KEYS\t\t%d\n#define %s_REFILLS\t\t%d\n", x, countHotspots (p, 1), x, countHotspots (p, 2), x, countHotspots (p, 3));
			fclose (f);
			i += 2;
		} else return fail ("unknown option, or too few arguments: " + a);
	}

	int n = 0;
	for (int s = 0; s < p.screens (); s ++) n += p.enemyCount (s);
	printf ("apor2sms: %s: %dx%d screens, %d enemies, %d objects, %d keys, %d refills\n", argv [1], p.mapW, p.mapH, n,
		countHotspots (p, 1), countHotspots (p, 2), countHotspots (p, 3));
	return 0;
}
