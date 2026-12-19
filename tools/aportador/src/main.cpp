// Aportador - Editor de mapas, enemigos y hotspots para MK1.
// Copyleft 2026 The Mojon Twins
//
// main.cpp: la ventana principal (menús, barra de herramientas, mapa,
// paleta y HUD) y las acciones de los menús.
//
// Uso: aportador [--mk2] [proyecto.apor]
// (--mk2: los enemigos de MK2 v1: el diálogo pide el movimiento, el sprite
// y si dispara, y escribe el byte XMMMMSNN)
// Para las pruebas: aportador proyecto.apor --shot salida.ppm [--delay ms]
// guarda la ventana en un PPM y sale.

#include "app.h"
#include "behaviours.h"
#include "edit.h"
#include "fmp.h"
#include "form.h"
#include "mapview.h"
#include "palette.h"
#include "ponedor.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_Radio_Light_Button.H>
#include <FL/Fl_Tile.H>
#include <FL/Fl_Toggle_Button.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <string>

App app;

static const char *VERSION = "0.1";

// --- App ------------------------------------------------------------------

void App::updateTitle () {
	std::string t = "Aportador - ";
	if (proj.path.empty ()) t += "(sin guardar)";
	else {
		size_t i = proj.path.find_last_of ("/\\");
		t += i == std::string::npos ? proj.path : proj.path.substr (i + 1);
	}
	if (proj.dirty) t += " *";
	if (!proj.mapFrom.empty ()) t += " - el mapa es el de " + proj.mapFrom;
	win->copy_label (t.c_str ());
}

void App::modified () {
	if (!proj.dirty) { proj.dirty = true; updateTitle (); }
}

void App::setHud (const char *text) {
	hud->copy_label (text);
}

void App::redrawAll () {
	map->updateScrollbars ();
	map->canvas->redraw ();
	pal->scrollTo (pal->canvas->sy);
	pal->canvas->redraw ();
}

void App::refreshTilesets () {
	tilesetChoice->clear ();
	for (auto &ts : proj.tilesets) {
		// "/" separa submenús en FLTK
		std::string n = ts.name;
		for (auto &c : n) if (c == '/') c = '-';
		tilesetChoice->add (n.c_str ());
	}
	if (proj.tilesets.empty ()) tilesetChoice->add ("(ninguno)");
	tilesetChoice->value (proj.tilesets.empty () ? 0 : proj.currentTileset);
}

void App::projectChanged () {
	if (curTile < 0) curTile = 0;
	if (curTile >= Project::STRIP_CODE && (curTile - Project::STRIP_CODE) / 16 >= (int) proj.strips.size ()) curTile = 0;
	edit::clearHistory ();
	pasting = false;
	refreshTilesets ();
	updateTitle ();
	map->scrollTo (-32, -32);
	pal->scrollTo (0);
	redrawAll ();
	// Los cursores van al mapa sin tener que pinchar antes
	map->canvas->take_focus ();
	char b [128];
	snprintf (b, sizeof b, "Mapa de %d x %d pantallas de %d x %d tiles de %d x %d pixels",
	          proj.mapW, proj.mapH, proj.scrW, proj.scrH, proj.tileW, proj.tileH);
	setHud (b);
}

static Fl_Radio_Light_Button *modeMap, *modePon;

void App::setMode (Mode m) {
	if (ponedor::laying ()) ponedor::cancel ();
	mode = m;
	modeMap->value (m == MAP);
	modePon->value (m == PONEDOR);
	setHud (m == MAP ? "Modo mapa: botón izquierdo pinta, derecho borra (tile 0), ALT + izquierdo coge el tile"
	                 : "Modo ponedor: clic izquierdo pone o edita enemigos, derecho el hotspot de la pantalla");
	redrawAll ();
}

// --- Ficheros -------------------------------------------------------------

// Elige un fichero. save = para escribir. Devuelve "" si se cancela.
static std::string chooseFile (const char *title, const char *filter, bool save, const std::string &start = "") {
	Fl_Native_File_Chooser fc;
	fc.title (title);
	fc.type (save ? Fl_Native_File_Chooser::BROWSE_SAVE_FILE : Fl_Native_File_Chooser::BROWSE_FILE);
	fc.filter (filter);
	if (save) fc.options (Fl_Native_File_Chooser::SAVEAS_CONFIRM | Fl_Native_File_Chooser::USE_FILTER_EXT);
	if (!start.empty ()) {
		size_t i = start.find_last_of ("/\\");
		if (i != std::string::npos) { fc.directory (start.substr (0, i).c_str ()); fc.preset_file (start.substr (i + 1).c_str ()); }
		else fc.preset_file (start.c_str ());
	} else if (!app.proj.path.empty ()) {
		size_t i = app.proj.path.find_last_of ("/\\");
		if (i != std::string::npos) fc.directory (app.proj.path.substr (0, i).c_str ());
	}
	if (fc.show () != 0) return "";
	return fc.filename ();
}

// Si hay cambios sin guardar, pregunta. Devuelve false si se cancela.
static bool saveProject (bool as);
static bool confirmDiscard () {
	if (!app.proj.dirty) return true;
	int r = fl_choice ("El proyecto tiene cambios sin guardar.", "Cancelar", "Guardar", "Descartar");
	if (r == 0) return false;
	if (r == 1) return saveProject (false);
	return true;
}

static bool saveProject (bool as) {
	std::string f = app.proj.path;
	if (as || f.empty ()) {
		f = chooseFile ("Guardar proyecto", "Proyectos de Aportador\t*.apor", true, f);
		if (f.empty ()) return false;
		if (f.find ('.', f.find_last_of ("/\\") + 1) == std::string::npos) f += ".apor";
	}
	std::string err;
	if (!app.proj.save (f, err)) { fl_alert ("No se ha podido guardar:\n%s", err.c_str ()); return false; }
	app.updateTitle ();
	app.setHud (("Guardado en " + f).c_str ());
	return true;
}

static void openProject (const std::string &f) {
	Project p;
	std::string err;
	if (!p.load (f, err)) { fl_alert ("No se ha podido abrir %s:\n%s", f.c_str (), err.c_str ()); return; }
	app.proj = p;
	app.curTile = 0;
	app.projectChanged ();
}

// --- Acciones de los menús --------------------------------------------------

// El mapa de otro proyecto (map_from): niveles con el mismo mapa y distintos
// enemigos. El mapa, los comportamientos y los tilesets pasan a ser los de
// ese .apor, y se guardan en él; los enemigos y hotspots se quedan aquí
static void cbShareMap (Fl_Widget *, void *) {
	if (app.proj.path.empty ()) { fl_alert ("Guarda antes el proyecto: el otro se apunta relativo a este."); return; }
	std::string f = chooseFile ("El mapa de otro proyecto", "Proyectos de Aportador\t*.apor", false);
	if (f.empty ()) return;
	Project o;
	std::string err;
	if (!o.load (f, err)) { fl_alert ("No se ha podido abrir %s:\n%s", f.c_str (), err.c_str ()); return; }
	if (!o.mapFrom.empty ()) { fl_alert ("Ese proyecto usa a su vez el mapa de %s: elige ese.", o.mapFrom.c_str ()); return; }
	if (fl_choice ("El mapa de este proyecto (y sus comportamientos y tilesets) pasa a ser el de\n%s,\ny lo que cambies en el mapa se guardará allí. Los enemigos y los hotspots se quedan.",
		"Cancelar", "Usar ese mapa", nullptr, f.c_str ()) != 1) return;
	app.proj.takeMapOf (o);
	app.proj.mapFrom = app.proj.relPath (f);
	app.proj.dirty = true;
	app.projectChanged ();
	app.updateTitle ();
}

// Deja de compartir: el mapa se queda en este proyecto, como copia suya
static void cbUnshareMap (Fl_Widget *, void *) {
	if (app.proj.mapFrom.empty ()) { fl_message ("Este proyecto tiene su propio mapa."); return; }
	if (fl_choice ("El mapa de %s se copia en este proyecto, que deja de usar aquel: lo que cambies ya no le llegará a los demás que lo usen.",
		"Cancelar", "Copiarlo aquí", nullptr, app.proj.mapFrom.c_str ()) != 1) return;
	app.proj.mapFrom.clear ();
	app.proj.dirty = true;
	app.updateTitle ();
}

static void cbNew (Fl_Widget *, void *) {
	if (!confirmDiscard ()) return;
	std::vector<FormField> f = {
		FormField::integer ("Ancho del tile (pixels)", 16, 1, 256),
		FormField::integer ("Alto del tile (pixels)", 16, 1, 256),
		FormField::integer ("Ancho de la pantalla (tiles)", 15, 1, 256),
		FormField::integer ("Alto de la pantalla (tiles)", 10, 1, 256),
		FormField::integer ("Ancho del mapa (pantallas)", 1, 1, 256),
		FormField::integer ("Alto del mapa (pantallas)", 1, 1, 256),
		FormField::integer ("Enemigos por pantalla", 3, 0, 32),
	};
	if (!runForm ("Proyecto nuevo", f, "Los valores por defecto son los de MK1.")) return;
	app.proj.reset (f [0].ival, f [1].ival, f [2].ival, f [3].ival, f [4].ival, f [5].ival);
	app.proj.setEnemiesPerScreen (f [6].ival);
	app.proj.dirty = false;
	app.curTile = 0;
	app.projectChanged ();
}

static void cbOpen (Fl_Widget *, void *) {
	if (!confirmDiscard ()) return;
	std::string f = chooseFile ("Abrir proyecto", "Proyectos de Aportador\t*.apor", false);
	if (!f.empty ()) openProject (f);
}

static void cbSave (Fl_Widget *, void *) { saveProject (false); }
static void cbSaveAs (Fl_Widget *, void *) { saveProject (true); }

static std::string baseName (const std::string &f) {
	size_t i = f.find_last_of ("/\\");
	std::string b = i == std::string::npos ? f : f.substr (i + 1);
	size_t d = b.find_last_of ('.');
	return d == std::string::npos ? b : b.substr (0, d);
}

// Importa un PNG como tileset nuevo, o encima de uno que ya hay (reimportar)
static void importTileset (int replace) {
	std::string f = chooseFile ("Importar tileset", "PNG\t*.png", false,
	                            replace >= 0 ? app.proj.absPath (app.proj.tilesets [replace].source) : "");
	if (f.empty ()) return;
	Tileset ts;
	if (!readFile (f, ts.png)) { fl_alert ("No puedo leer %s", f.c_str ()); return; }
	std::string err;
	if (!decodeTileset (ts, err)) { fl_alert ("%s: %s", f.c_str (), err.c_str ()); return; }
	std::vector<FormField> ff = {
		FormField::text ("Nombre", replace >= 0 ? app.proj.tilesets [replace].name : baseName (f)),
		FormField::check ("Pixels el doble de anchos", replace >= 0 && app.proj.tilesets [replace].doubleWidth),
	};
	ff [1].help = "Para los tilesets de CPC en modo 0";
	char intro [256];
	snprintf (intro, sizeof intro, "%s: %d x %d pixels. Los tiles se cuentan por filas desde el 0, tal cual.",
	          baseName (f).c_str (), ts.imgW, ts.imgH);
	if (!runForm (replace >= 0 ? "Reimportar tileset" : "Importar tileset", ff, intro)) return;
	ts.name = ff [0].sval.empty () ? baseName (f) : ff [0].sval;
	ts.doubleWidth = ff [1].ival;
	ts.source = app.proj.relPath (f);
	if (replace >= 0) app.proj.tilesets [replace] = ts;
	else { app.proj.tilesets.push_back (ts); app.proj.currentTileset = (int) app.proj.tilesets.size () - 1; }
	int n = app.proj.tileCount (ts);
	app.modified ();
	app.refreshTilesets ();
	app.redrawAll ();
	char b [128];
	snprintf (b, sizeof b, "Tileset %s: %d tiles%s", ts.name.c_str (), n > 256 ? 256 : n, n > 256 ? " (solo se usan los 256 primeros)" : "");
	app.setHud (b);
}

static void cbImportTileset (Fl_Widget *, void *) { importTileset (-1); }
static void cbReimportTileset (Fl_Widget *, void *) {
	if (app.proj.tilesets.empty ()) { fl_message ("No hay ningún tileset."); return; }
	importTileset (app.proj.currentTileset);
}
static void cbRemoveTileset (Fl_Widget *, void *) {
	if (app.proj.tilesets.empty ()) return;
	if (fl_choice ("¿Quitar el tileset %s del proyecto?", "Cancelar", "Quitar", nullptr,
	               app.proj.tilesets [app.proj.currentTileset].name.c_str ()) != 1) return;
	app.proj.tilesets.erase (app.proj.tilesets.begin () + app.proj.currentTileset);
	app.proj.currentTileset = 0;
	app.modified ();
	app.refreshTilesets ();
	app.redrawAll ();
}

// Exporta el mapa. Si ya se exportó antes, al mismo sitio sin preguntar.
static void exportMap (bool ask) {
	std::string f = app.proj.absPath (app.proj.exportMap);
	if (ask || f.empty ()) {
		f = chooseFile ("Exportar mapa (.map)", "Mapas\t*.{map,MAP}", true, f);
		if (f.empty ()) return;
		if (f.find ('.', f.find_last_of ("/\\") + 1) == std::string::npos) f += ".map";
		app.proj.exportMap = app.proj.relPath (f);
		app.modified ();
	}
	std::string err;
	if (!app.proj.writeMap (f, err)) { fl_alert ("No se ha podido exportar el mapa:\n%s", err.c_str ()); return; }
	app.setHud (("Mapa exportado a " + f).c_str ());
}
static void cbExportMap (Fl_Widget *, void *) { exportMap (false); }
static void cbExportMapAs (Fl_Widget *, void *) { exportMap (true); }

// Exporta enemigos y hotspots (.ene). Igual: la primera vez pregunta.
static bool exportEne (bool ask) {
	std::string f = app.proj.absPath (app.proj.exportEne);
	if (ask || f.empty ()) {
		f = chooseFile ("Exportar enemigos y hotspots (.ene)", "Enemigos de ponedor\t*.ene", true, f);
		if (f.empty ()) return false;
		if (f.find ('.', f.find_last_of ("/\\") + 1) == std::string::npos) f += ".ene";
		app.proj.exportEne = app.proj.relPath (f);
		app.modified ();
	}
	std::string err;
	if (!app.proj.writeEne (f, err)) { fl_alert ("No se han podido exportar los enemigos:\n%s", err.c_str ()); return false; }
	app.setHud (("Enemigos y hotspots exportados a " + f).c_str ());
	return true;
}
static void cbExportEne (Fl_Widget *, void *) { exportEne (false); }
static void cbExportEneAs (Fl_Widget *, void *) { exportEne (true); }

// Exporta los comportamientos (behs.txt). Igual: la primera vez pregunta.
static bool exportBehs (bool ask) {
	std::string f = app.proj.absPath (app.proj.exportBehs);
	if (ask || f.empty ()) {
		f = chooseFile ("Exportar comportamientos (behs.txt)", "Texto\t*.txt", true, f.empty () ? "behs.txt" : f);
		if (f.empty ()) return false;
		app.proj.exportBehs = app.proj.relPath (f);
		app.modified ();
	}
	std::string err;
	if (!app.proj.writeBehs (f, err)) { fl_alert ("No se han podido exportar los comportamientos:\n%s", err.c_str ()); return false; }
	char b [512]; snprintf (b, sizeof b, "Comportamientos (%d) exportados a %s", app.proj.behsToWrite (), f.c_str ());
	app.setHud (b);
	return true;
}
static void cbExportBehs (Fl_Widget *, void *) { exportBehs (false); }
static void cbExportBehsAs (Fl_Widget *, void *) { exportBehs (true); }

// Exporta el strip de cada pantalla (.sts, para mklevel). Solo con subtilesets.
static bool exportSts (bool ask) {
	std::string f = app.proj.absPath (app.proj.exportSts);
	if (ask || f.empty ()) {
		f = chooseFile ("Exportar los strips de cada pantalla (.sts)", "Strips por pantalla\t*.sts", true, f);
		if (f.empty ()) return false;
		if (f.find ('.', f.find_last_of ("/\\") + 1) == std::string::npos) f += ".sts";
		app.proj.exportSts = app.proj.relPath (f);
		app.modified ();
	}
	std::string err;
	if (!app.proj.writeSts (f, err)) { fl_alert ("No se han podido exportar los strips:\n%s", err.c_str ()); return false; }
	app.setHud (("Strips por pantalla exportados a " + f).c_str ());
	return true;
}
static void cbExportSts (Fl_Widget *, void *) {
	if (!app.proj.subtilesets) { fl_alert ("El proyecto no usa subtilesets (Mapa > Propiedades)."); return; }
	exportSts (false);
}
static void cbExportStsAs (Fl_Widget *, void *) {
	if (!app.proj.subtilesets) { fl_alert ("El proyecto no usa subtilesets (Mapa > Propiedades)."); return; }
	exportSts (true);
}

// --- Strips (subtilesets) ----------------------------------------------------

static bool needSubtilesets () {
	if (app.proj.subtilesets) return true;
	fl_alert ("El proyecto no usa subtilesets (Mapa > Propiedades).");
	return false;
}

// El .beh que va con el PNG de un strip: mismo nombre, extensión .beh
static std::string behBeside (const std::string &png) {
	size_t s = png.find_last_of ("/\\"), d = png.find_last_of ('.');
	return (d == std::string::npos || (s != std::string::npos && d < s) ? png : png.substr (0, d)) + ".beh";
}

// Elige un strip de la lista (devuelve -1 si se cancela)
static int chooseStrip (const char *title) {
	Project &p = app.proj;
	if (p.strips.empty ()) { fl_message ("No hay ningún strip (Mapa > Strips > Añadir strip)."); return -1; }
	std::string intro = "Strips:";
	for (size_t k = 0; k < p.strips.size (); k ++) intro += "\n  " + std::to_string (k) + ": " + p.strips [k].img.name;
	std::vector<FormField> f = { FormField::integer ("Strip", 0, 0, (int) p.strips.size () - 1) };
	if (!runForm (title, f, intro.c_str ())) return -1;
	return f [0].ival;
}

// Añade un strip desde un PNG (replace = -1) o lo reimporta encima de uno.
// Si junto al PNG hay un .beh con el mismo nombre, se cargan sus
// comportamientos.
static void importStrip (int replace) {
	Project &p = app.proj;
	if (!needSubtilesets ()) return;
	if (replace < 0 && (int) p.strips.size () >= Project::MAX_STRIPS) {
		fl_alert ("Ya hay %d strips, que es el máximo.", Project::MAX_STRIPS); return;
	}
	std::string f = chooseFile (replace >= 0 ? "Reimportar strip" : "Añadir strip", "PNG\t*.png", false,
	                            replace >= 0 ? p.absPath (p.strips [replace].img.source) : "");
	if (f.empty ()) return;
	Strip st;
	if (replace >= 0) st = p.strips [replace];
	if (!readFile (f, st.img.png)) { fl_alert ("No puedo leer %s", f.c_str ()); return; }
	std::string err;
	if (!decodeTileset (st.img, err)) { fl_alert ("%s: %s", f.c_str (), err.c_str ()); return; }
	int n = p.tileCount (st.img);
	if (replace < 0) st.img.name = baseName (f);
	st.img.source = p.relPath (f);
	std::string beh = behBeside (f), msg;
	bool haveBeh = false;
	if (FILE *bf = fopen (beh.c_str (), "rb")) { fclose (bf); haveBeh = true; }
	if (replace < 0) p.strips.push_back (st);
	else p.strips [replace] = st;
	int k = replace >= 0 ? replace : (int) p.strips.size () - 1;
	if (haveBeh) {
		if (p.readStripBeh (k, beh, err)) { msg = ", comportamientos de " + baseName (beh) + ".beh"; p.strips [k].exportBeh = p.relPath (beh); }
		else fl_alert ("No se han cargado los comportamientos:\n%s", err.c_str ());
	}
	if (n < 16) fl_alert ("%s solo tiene %d tiles; un strip tiene 16 (los que faltan se ven vacíos).", f.c_str (), n);
	app.modified ();
	app.redrawAll ();
	char b [512];
	snprintf (b, sizeof b, "Strip %d: %s (%d tiles%s)", k, p.strips [k].img.name.c_str (), n, msg.c_str ());
	app.setHud (b);
}
static void cbAddStrip (Fl_Widget *, void *) { importStrip (-1); }
static void cbReimportStrip (Fl_Widget *, void *) {
	if (!needSubtilesets ()) return;
	int k = chooseStrip ("Reimportar un strip");
	if (k >= 0) importStrip (k);
}
static void cbRemoveStrip (Fl_Widget *, void *) {
	Project &p = app.proj;
	if (!needSubtilesets ()) return;
	int k = chooseStrip ("Quitar un strip");
	if (k < 0) return;
	if (fl_choice ("¿Quitar el strip %s? Las pantallas que lo usan se quedan sin strip y los strips de después bajan un número.",
	               "Cancelar", "Quitar", nullptr, p.strips [k].img.name.c_str ()) != 1) return;
	p.removeStrip (k);
	app.curTile = 0;
	app.modified ();
	app.redrawAll ();
}

// Escribe el .beh de cada strip: donde se exportó la última vez o, si no,
// junto a su PNG
static bool exportStripBehs () {
	Project &p = app.proj;
	for (size_t k = 0; k < p.strips.size (); k ++) {
		Strip &s = p.strips [k];
		if (s.exportBeh.empty ()) { s.exportBeh = p.relPath (behBeside (p.absPath (s.img.source))); app.modified (); }
		std::string err;
		if (!p.writeStripBeh ((int) k, p.absPath (s.exportBeh), err)) { fl_alert ("No se han podido exportar los comportamientos:\n%s", err.c_str ()); return false; }
	}
	return true;
}
static void cbExportStripBehs (Fl_Widget *, void *) {
	if (!needSubtilesets ()) return;
	if (app.proj.strips.empty ()) { fl_message ("No hay ningún strip."); return; }
	if (!exportStripBehs ()) return;
	char b [128]; snprintf (b, sizeof b, "Comportamientos de %d strips exportados (un .beh junto a cada PNG)", (int) app.proj.strips.size ());
	app.setHud (b);
}

// El strip de una pantalla (la que hay bajo el ratón, o se pregunta)
static void cbScreenStrip (Fl_Widget *, void *) {
	Project &p = app.proj;
	if (!p.subtilesets) { fl_alert ("El proyecto no usa subtilesets (Mapa > Propiedades)."); return; }
	int scr = 0;
	MapCanvas *c = app.map->canvas;
	if (c->hoverX >= 0) scr = p.screenOf (c->hoverX, c->hoverY);
	else { int cx, cy; c->centerScreen (cx, cy); scr = cy * p.mapW + cx; }
	int strips = (int) p.strips.size ();
	std::vector<FormField> f = {
		FormField::integer ("Pantalla", scr, 0, p.screens () - 1),
		FormField::integer ("Strip (-1 = ninguno)", p.screenStrip [scr], -1, strips > 0 ? strips - 1 : 0),
	};
	char intro [1024];
	std::string in = "Los tiles 16-31 de la pantalla se ven con su strip. Strips:";
	for (int k = 0; k < strips; k ++) in += "\n  " + std::to_string (k) + ": " + p.strips [k].img.name;
	if (!strips) in += " ninguno (Mapa > Strips > Añadir strip)";
	snprintf (intro, sizeof intro, "%s", in.c_str ());
	if (!runForm ("Strip de una pantalla", f, intro)) return;
	if (p.screenStrip [f [0].ival] != f [1].ival) {
		p.screenStrip [f [0].ival] = f [1].ival;
		app.modified ();
		app.redrawAll ();
	}
}

// Exporta todo lo que se puede: el mapa, el .ene y, si están definidos,
// los comportamientos
static void cbExportAll (Fl_Widget *, void *) {
	if (app.proj.subtilesets) {
		std::string err;
		if (!app.proj.checkSubtilesets (err)) { fl_alert ("No se exporta nada:\n%s", err.c_str ()); return; }
	}
	exportMap (false);
	if (!exportEne (false)) return;
	std::string s = "Exportado: " + app.proj.absPath (app.proj.exportMap) + " y " + app.proj.absPath (app.proj.exportEne);
	if (app.proj.behsDefined) {
		if (!exportBehs (false)) return;
		s += " y " + app.proj.absPath (app.proj.exportBehs);
	}
	if (app.proj.subtilesets) {
		if (!exportSts (false)) return;
		s += " y " + app.proj.absPath (app.proj.exportSts);
		if (!app.proj.strips.empty ()) {
			if (!exportStripBehs ()) return;
			s += " y los .beh de los strips";
		}
	}
	app.setHud (s.c_str ());
}

// --- Importar mapas ----------------------------------------------------------

// Pone en el proyecto un mapa de w x h tiles (las casillas, con "shift"
// restado). Cambia el tamaño del mapa en pantallas. Devuelve los tiles que
// no caben en un byte (y se quedan en 255).
static int putMap (int w, int h, const std::vector<int> &cells, int shift) {
	Project &p = app.proj;
	p.resizeMap (w / p.scrW, h / p.scrH);
	edit::resizeSelection ();
	int big = 0;
	for (int y = 0; y < h; y ++)
		for (int x = 0; x < w; x ++) {
			int t = std::max (0, cells [y * w + x] - shift);
			if (t > 255) { t = 255; big ++; }
			p.setTile (x, y, (uint8_t) t);
		}
	return big;
}

// Los gráficos de un FMP como tileset (16 por fila), sin el bloque negro de
// Mappy si se ha restado
static void tilesetFromFmp (const Fmp &f, int shift, const std::string &file) {
	int n = (int) f.gfx.size () - shift;
	if (n <= 0) return;
	if (n > 256) n = 256;
	int cols = std::min (16, n), rows = (n + cols - 1) / cols;
	int w = cols * f.blockW, h = rows * f.blockH;
	std::vector<uint8_t> rgb (w * h * 3, 0);
	for (int t = 0; t < n; t ++) {
		const auto &g = f.gfx [t + shift];
		int ox = (t % cols) * f.blockW, oy = (t / cols) * f.blockH;
		for (int y = 0; y < f.blockH; y ++)
			memcpy (&rgb [((oy + y) * w + ox) * 3], &g [y * f.blockW * 3], f.blockW * 3);
	}
	Tileset ts;
	ts.name = baseName (file) + " (FMP)";
	ts.source = app.proj.relPath (file);
	ts.png = writePng (w, h, rgb);
	std::string err;
	if (!decodeTileset (ts, err)) { fl_alert ("No se ha podido hacer el tileset: %s", err.c_str ()); return; }
	app.proj.tilesets.push_back (ts);
	app.proj.currentTileset = (int) app.proj.tilesets.size () - 1;
}

// Importa un .fmp de Mappy, en el proyecto o como proyecto nuevo
static void importFmp (bool asNew, const std::string &given = "", bool quiet = false) {
	if (asNew && !quiet && !confirmDiscard ()) return;
	std::string f = given.empty () ? chooseFile ("Importar un mapa de Mappy (.fmp)", "Mapas de Mappy\t*.{fmp,FMP}", false) : given;
	if (f.empty ()) return;
	Fmp fmp;
	std::string err;
	if (!readFmp (f, fmp, err)) { fl_alert ("No se ha podido leer %s:\n%s", f.c_str (), err.c_str ()); return; }
	Project &p = app.proj;
	int sw = p.scrW, sh = p.scrH;
	if (!asNew && (fmp.blockW != p.tileW || fmp.blockH != p.tileH)) {
		fl_alert ("El FMP es de tiles de %d x %d pixels, y el proyecto de %d x %d.", fmp.blockW, fmp.blockH, p.tileW, p.tileH);
		return;
	}
	// ¿Metió Mappy un bloque negro al principio?
	int guess = (!asNew && p.tileset ()) ? fmpShifted (fmp, *p.tileset (), p.tileW, p.tileH) : -1;
	std::vector<FormField> ff;
	if (asNew) {
		ff.push_back (FormField::integer ("Ancho de la pantalla (tiles)", 15, 1, 256));
		ff.push_back (FormField::integer ("Alto de la pantalla (tiles)", 10, 1, 256));
	}
	ff.push_back (FormField::check ("Restar 1 a los tiles", guess == 1));
	ff.back ().help = guess < 0 ? "Si Mappy añadió un tile negro al principio (como fixmappy)"
	                            : (guess ? "Parece que sí: el tile 0 del FMP no está en el tileset" : "Parece que no: los tiles coinciden con el tileset");
	ff.push_back (FormField::check ("Sus gráficos, como tileset", asNew || !p.tileset ()));
	char intro [256];
	snprintf (intro, sizeof intro, "%s: %d x %d tiles de %d x %d pixels, %d gráficos.",
	          baseName (f).c_str (), fmp.mapW, fmp.mapH, fmp.blockW, fmp.blockH, (int) fmp.gfx.size ());
	if (!quiet && !runForm (asNew ? "Proyecto nuevo desde un FMP" : "Importar un FMP", ff, intro)) return;
	size_t k = 0;
	if (asNew) { sw = ff [0].ival; sh = ff [1].ival; k = 2; }
	int shift = ff [k].ival ? 1 : 0;
	bool gfx = ff [k + 1].ival;
	if (fmp.mapW % sw || fmp.mapH % sh) {
		fl_alert ("El mapa (%d x %d tiles) no es un número entero de pantallas de %d x %d.", fmp.mapW, fmp.mapH, sw, sh);
		return;
	}
	if (asNew) {
		p.reset (fmp.blockW, fmp.blockH, sw, sh, fmp.mapW / sw, fmp.mapH / sh);
		p.setEnemiesPerScreen (3);
		edit::clearHistory ();
	} else edit::checkpoint ("importar un FMP");
	int big = putMap (fmp.mapW, fmp.mapH, fmp.cells, shift);
	if (gfx) tilesetFromFmp (fmp, shift, f);
	p.dirty = true;
	if (asNew) app.projectChanged ();
	app.updateTitle ();
	app.refreshTilesets ();
	app.redrawAll ();
	if (big) fl_alert ("%d casillas tenían tiles por encima del 255 (se quedan en 255).", big);
	char b [256];
	snprintf (b, sizeof b, "Importado %s: %d x %d pantallas%s%s", baseName (f).c_str (), p.mapW, p.mapH,
	          shift ? ", restando 1" : "", gfx ? ", con sus gráficos como tileset" : "");
	app.setHud (b);
}
static void cbImportFmp (Fl_Widget *, void *) { importFmp (false); }
static void cbNewFromFmp (Fl_Widget *, void *) { importFmp (true); }

// Importa un .map (un byte por tile, fila a fila de todo el mapa)
static void cbImportMap (Fl_Widget *, void *) {
	std::string f = chooseFile ("Importar un mapa (.map)", "Mapas\t*.{map,MAP}", false);
	if (f.empty ()) return;
	std::vector<uint8_t> d;
	if (!readFile (f, d) || d.empty ()) { fl_alert ("No puedo leer %s", f.c_str ()); return; }
	Project &p = app.proj;
	std::vector<FormField> ff = {
		FormField::integer ("Ancho del mapa (pantallas)", p.mapW, 1, 256),
		FormField::check ("Restar 1 a los tiles", false),
	};
	ff [1].help = "Si Mappy añadió un tile negro al principio (como fixmappy)";
	char intro [192];
	snprintf (intro, sizeof intro, "%s: %d bytes. Con pantallas de %d x %d tiles, el alto sale solo.", baseName (f).c_str (), (int) d.size (), p.scrW, p.scrH);
	if (!runForm ("Importar un mapa", ff, intro)) return;
	int w = ff [0].ival * p.scrW;
	if (d.size () % ((size_t) w * p.scrH)) {
		fl_alert ("%d bytes no son un número entero de filas de %d pantallas de %d x %d.", (int) d.size (), ff [0].ival, p.scrW, p.scrH);
		return;
	}
	int h = (int) (d.size () / w);
	edit::checkpoint ("importar un mapa");
	std::vector<int> cells (d.begin (), d.end ());
	putMap (w, h, cells, ff [1].ival ? 1 : 0);
	app.modified ();
	app.redrawAll ();
	char b [192]; snprintf (b, sizeof b, "Importado %s: %d x %d pantallas", baseName (f).c_str (), p.mapW, p.mapH);
	app.setHud (b);
}

static void cbImportBehs (Fl_Widget *, void *) {
	std::string f = chooseFile ("Importar comportamientos (behs.txt o config.h)", "Comportamientos\t*.{txt,h}", false);
	if (f.empty ()) return;
	std::string err;
	int n = 0;
	if (!app.proj.readBehs (f, err, n)) { fl_alert ("No se han podido importar:\n%s", err.c_str ()); return; }
	app.modified ();
	app.showBehs = true;
	app.redrawAll ();
	char b [512]; snprintf (b, sizeof b, "%d comportamientos importados de %s", n, f.c_str ());
	app.setHud (b);
}
static void cbCheck (Fl_Widget *, void *) { behaviours::showResults (); }
static void cbShowBehs (Fl_Widget *, void *) { app.showBehs = !app.showBehs; app.redrawAll (); }

static void cbImportEne (Fl_Widget *, void *) {
	std::string f = chooseFile ("Importar enemigos y hotspots (.ene)", "Enemigos de ponedor\t*.ene", false);
	if (f.empty ()) return;
	if (fl_choice ("Los enemigos y hotspots que hay ahora se sustituyen por los del .ene.", "Cancelar", "Importar", nullptr) != 1) return;
	std::string err, warn;
	edit::checkpoint ("importar el .ene");
	if (!app.proj.readEne (f, err, warn)) { edit::undo (); fl_alert ("No se ha podido importar %s:\n%s", f.c_str (), err.c_str ()); return; }
	if (!warn.empty ()) fl_message ("%s", warn.c_str ());
	app.modified ();
	app.redrawAll ();
	char b [256];
	snprintf (b, sizeof b, "Importado %s (%d enemigos por pantalla, hotspots de %d bytes)", f.c_str (), app.proj.enemiesPerScreen, app.proj.hotspotBytes);
	app.setHud (b);
}

static void cbMapProps (Fl_Widget *, void *) {
	Project &p = app.proj;
	std::vector<FormField> f = {
		FormField::integer ("Ancho del mapa (pantallas)", p.mapW, 1, 256),
		FormField::integer ("Alto del mapa (pantallas)", p.mapH, 1, 256),
		FormField::integer ("Enemigos por pantalla", p.enemiesPerScreen, 0, 255),
		FormField::choice ("Hotspots en el .ene", {"3 bytes (x, y, tipo)", "2 bytes (xy, tipo; antiguo)"}, p.hotspotBytes == 2),
		FormField::check ("Subtilesets (MK1v6: strips de 16 tiles por pantalla)", p.subtilesets),
	};
	char intro [160];
	snprintf (intro, sizeof intro, "Pantallas de %d x %d tiles de %d x %d pixels. Si el mapa se hace más pequeño, se pierde lo que quede fuera.",
	          p.scrW, p.scrH, p.tileW, p.tileH);
	if (!runForm ("Propiedades del mapa", f, intro)) return;
	if (f [0].ival != p.mapW || f [1].ival != p.mapH) { edit::checkpoint ("cambiar el tamaño del mapa"); p.resizeMap (f [0].ival, f [1].ival); edit::resizeSelection (); }
	if (f [2].ival != p.enemiesPerScreen) {
		// Si hay pantallas con más enemigos, se pierden los últimos
		int lost = 0;
		for (auto &e : p.enemies) for (int i = f [2].ival; i < (int) e.size (); i ++) if (e [i].type) lost ++;
		if (lost && fl_choice ("Con %d enemigos por pantalla se pierden %d enemigos (los de los últimos huecos).",
		                       "Cancelar", "Seguir", nullptr, f [2].ival, lost) != 1) return;
		edit::checkpoint ("cambiar los enemigos por pantalla");
		p.setEnemiesPerScreen (f [2].ival);
	}
	if ((f [3].ival ? 2 : 3) != p.hotspotBytes) { p.hotspotBytes = f [3].ival ? 2 : 3; p.dirty = true; }
	if ((f [4].ival != 0) != p.subtilesets) { p.subtilesets = f [4].ival != 0; p.dirty = true; }
	app.updateTitle ();
	app.map->scrollTo (app.map->canvas->sx, app.map->canvas->sy);
	app.redrawAll ();
}

// --- Edición ---------------------------------------------------------------

static void afterEdit () { app.redrawAll (); }
static void cbUndo (Fl_Widget *, void *) { if (!edit::undo ()) app.setHud ("No hay nada que deshacer"); afterEdit (); }
static void cbRedo (Fl_Widget *, void *) { if (!edit::redo ()) app.setHud ("No hay nada que rehacer"); afterEdit (); }

static bool needMapMode () {
	if (app.mode == App::MAP) return true;
	app.setHud ("Eso es del modo mapa (F2)");
	return false;
}

static void cbCopy (Fl_Widget *, void *) {
	if (!needMapMode ()) return;
	if (!edit::copy ()) { app.setHud ("No hay nada seleccionado (MAYÚSCULAS + arrastrar, CTRL + clic)"); return; }
	char b [96]; snprintf (b, sizeof b, "Copiadas %d casillas (CTRL+V pega)", edit::selectionCount ());
	app.setHud (b);
}
static void cbCut (Fl_Widget *, void *) {
	if (!needMapMode ()) return;
	if (!edit::cut ()) { app.setHud ("No hay nada seleccionado"); return; }
	app.setHud ("Cortado (las casillas se quedan con el tile 0; CTRL+V pega)");
	afterEdit ();
}
static void cbPaste (Fl_Widget *, void *) {
	if (!needMapMode ()) return;
	if (edit::clipboard ().w == 0) { app.setHud ("No hay nada copiado"); return; }
	app.pasting = true;
	app.setHud ("Pegando: clic para pegar (las veces que haga falta); botón derecho o ESC para terminar");
	afterEdit ();
}
static void cbSelectAll (Fl_Widget *, void *) { edit::selectAll (); afterEdit (); }
static void cbSelectNone (Fl_Widget *, void *) { edit::selectNone (); app.pasting = false; afterEdit (); }

// El tile actual como tile del mapa (los de los strips son 16-31)
static int curMapTile () {
	return app.curTile >= Project::STRIP_CODE ? 16 + (app.curTile - Project::STRIP_CODE) % 16 : app.curTile;
}

static const char *where () { return edit::hasSelection () ? "en la selección" : "en todo el mapa"; }

static void cbFill (Fl_Widget *, void *) {
	if (!needMapMode ()) return;
	if (!edit::hasSelection ()) { app.setHud ("No hay nada seleccionado"); return; }
	int n = edit::fill (curMapTile ());
	char b [96]; snprintf (b, sizeof b, "%d casillas con el tile %d", n, curMapTile ());
	app.setHud (b);
	afterEdit ();
}

static void cbReplace (Fl_Widget *, void *) {
	std::vector<FormField> f = {
		FormField::integer ("Cambiar el tile", curMapTile (), 0, 255),
		FormField::integer ("por el tile", 0, 0, 255),
	};
	std::string intro = std::string ("Cada casilla con el primero pasa a tener el segundo, ") + where () + ".";
	if (!runForm ("Reemplazar tile", f, intro)) return;
	int n = edit::replace (f [0].ival, f [1].ival);
	char b [96]; snprintf (b, sizeof b, "Reemplazado el tile %d por el %d: %d casillas", f [0].ival, f [1].ival, n);
	app.setHud (b);
	afterEdit ();
}

static void cbSwap (Fl_Widget *, void *) {
	std::vector<FormField> f = {
		FormField::integer ("Intercambiar el tile", curMapTile (), 0, 255),
		FormField::integer ("con el tile", 0, 0, 255),
	};
	std::string intro = std::string ("Los dos tiles se cambian uno por otro, ") + where () + ".";
	if (!runForm ("Intercambiar tiles", f, intro)) return;
	int n = edit::swap (f [0].ival, f [1].ival);
	char b [96]; snprintf (b, sizeof b, "Intercambiados los tiles %d y %d: %d casillas", f [0].ival, f [1].ival, n);
	app.setHud (b);
	afterEdit ();
}

static void cbQuit (Fl_Widget *, void *) {
	if (!confirmDiscard ()) return;
	exit (0);
}

static void cbGrid (Fl_Widget *, void *);
static Fl_Toggle_Button *gridButton;
static Fl_Choice *mapZoomChoice, *palZoomChoice;

static void syncToolbar () {
	gridButton->value (app.grid);
	mapZoomChoice->value (app.mapZoom - 1);
	palZoomChoice->value (app.palZoom - 1);
}

static void cbGrid (Fl_Widget *w, void *) {
	if (w == gridButton) app.grid = gridButton->value ();
	else app.grid = !app.grid;
	syncToolbar ();
	app.redrawAll ();
}

static void cbScreenNumbers (Fl_Widget *, void *) { app.screenNumbers = !app.screenNumbers; app.redrawAll (); }
static void cbShowObjects (Fl_Widget *, void *) { app.showObjects = !app.showObjects; app.redrawAll (); }
static void cbModeMap (Fl_Widget *, void *) { app.setMode (App::MAP); }
static void cbModePon (Fl_Widget *, void *) { app.setMode (App::PONEDOR); }
static void cbToggleMode (Fl_Widget *, void *) { app.setMode (app.mode == App::MAP ? App::PONEDOR : App::MAP); }

static void cbMapZoom (Fl_Widget *, void *d) { app.map->setZoom ((int) (intptr_t) d); syncToolbar (); app.redrawAll (); }
static void cbPalZoom (Fl_Widget *, void *d) { app.palZoom = (int) (intptr_t) d; syncToolbar (); app.redrawAll (); }

static void cbAbout (Fl_Widget *, void *) {
	fl_message ("Aportador %s\nEditor de mapas, enemigos y hotspots para MK1.\nCopyleft 2026 The Mojon Twins", VERSION);
}

// --- La ventana -----------------------------------------------------------

// Guarda la ventana en un PPM (para las pruebas) y sale
static std::string shotFile;
static void shotCb (void *) {
	app.win->make_current ();
	int w = app.win->w (), h = app.win->h ();
	unsigned char *px = fl_read_image (nullptr, 0, 0, w, h);
	FILE *f = fopen (shotFile.c_str (), "wb");
	if (f && px) {
		fprintf (f, "P6\n%d %d\n255\n", w, h);
		fwrite (px, 1, w * h * 3, f);
		fclose (f);
	}
	delete [] px;
	exit (0);
}

int main (int argc, char **argv) {
	std::string open, saveTo, exportTo, exportEneTo, importEne, importBehs, exportBehsTo, exportStsTo;
	bool runCheck = false;
	std::string newFmp, importFmpFile;
	int delay = 500, tsel = -1;
	bool ponMode = false;
	for (int i = 1; i < argc; i ++) {
		if (!strcmp (argv [i], "--shot") && i + 1 < argc) shotFile = argv [++ i];
		else if (!strcmp (argv [i], "--delay") && i + 1 < argc) delay = atoi (argv [++ i]);
		else if (!strcmp (argv [i], "--zoom") && i + 1 < argc) app.mapZoom = atoi (argv [++ i]);
		else if (!strcmp (argv [i], "--grid")) app.grid = true;
		else if (!strcmp (argv [i], "--palzoom") && i + 1 < argc) app.palZoom = atoi (argv [++ i]);
		else if (!strcmp (argv [i], "--tileset") && i + 1 < argc) tsel = atoi (argv [++ i]);
		else if (!strcmp (argv [i], "--save") && i + 1 < argc) saveTo = argv [++ i];
		else if (!strcmp (argv [i], "--export-map") && i + 1 < argc) exportTo = argv [++ i];
		else if (!strcmp (argv [i], "--export-ene") && i + 1 < argc) exportEneTo = argv [++ i];
		else if (!strcmp (argv [i], "--import-ene") && i + 1 < argc) importEne = argv [++ i];
		else if (!strcmp (argv [i], "--ponedor")) ponMode = true;
		else if (!strcmp (argv [i], "--import-behs") && i + 1 < argc) importBehs = argv [++ i];
		else if (!strcmp (argv [i], "--export-behs") && i + 1 < argc) exportBehsTo = argv [++ i];
		else if (!strcmp (argv [i], "--export-sts") && i + 1 < argc) exportStsTo = argv [++ i];
		else if (!strcmp (argv [i], "--behs")) app.showBehs = true;
		else if (!strcmp (argv [i], "--mk2")) app.mk2 = true;
		else if (!strcmp (argv [i], "--check")) runCheck = true;
		else if (!strcmp (argv [i], "--new-from-fmp") && i + 1 < argc) newFmp = argv [++ i];
		else if (!strcmp (argv [i], "--import-fmp") && i + 1 < argc) importFmpFile = argv [++ i];
		else if (argv [i][0] != '-') open = argv [i];
	}

	Fl::scheme ("gtk+");
	Fl::visual (FL_RGB);
	Fl_RGB_Image::RGB_scaling (FL_RGB_SCALING_NEAREST);
	fl_message_title_default ("Aportador");

	const int W = 1200, H = 800, MH = 25, TH = 34, HH = 30, PW = 300;
	app.win = new Fl_Double_Window (W, H, "Aportador");

	app.menu = new Fl_Menu_Bar (0, 0, W, MH);
	Fl_Menu_Bar *m = app.menu;
	m->add ("&Archivo/&Nuevo...", FL_COMMAND + 'n', cbNew);
	m->add ("&Archivo/&Abrir...", FL_COMMAND + 'o', cbOpen);
	m->add ("&Archivo/&Guardar", FL_COMMAND + 's', cbSave);
	m->add ("&Archivo/Guardar &como...", FL_COMMAND + FL_SHIFT + 's', cbSaveAs, nullptr, FL_MENU_DIVIDER);
	m->add ("&Archivo/Nuevo desde un mapa de &Mappy (.fmp)...", 0, cbNewFromFmp, nullptr, FL_MENU_DIVIDER);
	m->add ("&Archivo/&Importar/&Tileset (.png)...", 0, cbImportTileset);
	m->add ("&Archivo/&Importar/Mapa de &Mappy (.fmp)...", 0, cbImportFmp);
	m->add ("&Archivo/&Importar/&Mapa (.map)...", 0, cbImportMap);
	m->add ("&Archivo/&Importar/&Enemigos y hotspots (.ene)...", 0, cbImportEne);
	m->add ("&Archivo/&Importar/&Comportamientos (behs.txt o config.h)...", 0, cbImportBehs);
	m->add ("&Archivo/&Reimportar el tileset actual...", 0, cbReimportTileset);
	m->add ("&Archivo/&Quitar el tileset actual", 0, cbRemoveTileset, nullptr, FL_MENU_DIVIDER);
	m->add ("&Archivo/&Exportar todo (mapa y enemigos)", FL_COMMAND + 'e', cbExportAll);
	m->add ("&Archivo/Exportar el &mapa", 0, cbExportMap);
	m->add ("&Archivo/Exportar el mapa c&omo...", 0, cbExportMapAs);
	m->add ("&Archivo/Exportar los &enemigos (.ene)", 0, cbExportEne);
	m->add ("&Archivo/Exportar los enemigos co&mo...", 0, cbExportEneAs, nullptr, FL_MENU_DIVIDER);
	m->add ("&Archivo/&Salir", FL_COMMAND + 'q', cbQuit);
	m->add ("&Edición/&Deshacer", FL_COMMAND + 'z', cbUndo);
	m->add ("&Edición/&Rehacer", FL_COMMAND + 'y', cbRedo, nullptr, FL_MENU_DIVIDER);
	m->add ("&Edición/Co&rtar", FL_COMMAND + 'x', cbCut);
	m->add ("&Edición/&Copiar", FL_COMMAND + 'c', cbCopy);
	m->add ("&Edición/&Pegar", FL_COMMAND + 'v', cbPaste, nullptr, FL_MENU_DIVIDER);
	m->add ("&Edición/Seleccionar &todo", FL_COMMAND + 'a', cbSelectAll);
	m->add ("&Edición/&Quitar la selección", FL_COMMAND + 'd', cbSelectNone);
	m->add ("&Edición/Rellenar la selección con el tile actual", FL_COMMAND + 'f', cbFill, nullptr, FL_MENU_DIVIDER);
	m->add ("&Edición/R&eemplazar un tile...", FL_COMMAND + 'r', cbReplace);
	m->add ("&Edición/&Intercambiar dos tiles...", FL_COMMAND + 'w', cbSwap);
	m->add ("&Mapa/&Propiedades...", 0, cbMapProps, nullptr, FL_MENU_DIVIDER);
	m->add ("&Mapa/Usar el mapa de &otro proyecto...", 0, cbShareMap);
	m->add ("&Mapa/Copiar aquí el mapa compartido", 0, cbUnshareMap, nullptr, FL_MENU_DIVIDER);
	m->add ("&Mapa/E&xportar los comportamientos (behs.txt)", 0, cbExportBehs);
	m->add ("&Mapa/Exportar los comportamientos com&o...", 0, cbExportBehsAs);
	m->add ("&Mapa/Comprobar &bordes de pantalla...", FL_COMMAND + 'b', cbCheck, nullptr, FL_MENU_DIVIDER);
	m->add ("&Mapa/S&trips/&Añadir strip (PNG)...", 0, cbAddStrip);
	m->add ("&Mapa/S&trips/&Reimportar un strip...", 0, cbReimportStrip);
	m->add ("&Mapa/S&trips/&Quitar un strip...", 0, cbRemoveStrip);
	m->add ("&Mapa/S&trips/&Exportar comportamientos de los strips (.beh)", 0, cbExportStripBehs);
	m->add ("&Mapa/&Strip de una pantalla...", 's', cbScreenStrip);
	m->add ("&Mapa/Exportar los strips por pantalla (.s&ts)", 0, cbExportSts);
	m->add ("&Mapa/Exportar los strips por pantalla como...", 0, cbExportStsAs, nullptr, FL_MENU_DIVIDER);
	m->add ("&Mapa/Modo &mapa", FL_F + 2, cbModeMap);
	m->add ("&Mapa/Modo p&onedor", FL_F + 3, cbModePon);
	m->add ("&Mapa/Cambiar de modo", FL_Tab, cbToggleMode);
	m->add ("&Ver/&Rejilla de tiles", 'g', cbGrid);
	m->add ("&Ver/&Números de pantalla", 'n', cbScreenNumbers);
	m->add ("&Ver/&Enemigos y hotspots en modo mapa", 'e', cbShowObjects);
	m->add ("&Ver/&Comportamientos", 'b', cbShowBehs, nullptr, FL_MENU_DIVIDER);
	for (int z = 1; z <= 4; z ++) {
		char b [64];
		snprintf (b, sizeof b, "&Ver/Zoom del mapa/%dx", z);
		m->add (b, '0' + z, cbMapZoom, (void *) (intptr_t) z);
		snprintf (b, sizeof b, "&Ver/Zoom de la paleta/%dx", z);
		m->add (b, FL_SHIFT + '0' + z, cbPalZoom, (void *) (intptr_t) z);
	}
	m->add ("A&yuda/&Acerca de Aportador", 0, cbAbout);

	// Barra de herramientas
	Fl_Group *tb = new Fl_Group (0, MH, W, TH);
	tb->box (FL_FLAT_BOX);
	int x = 6;
	modeMap = new Fl_Radio_Light_Button (x, MH + 4, 70, TH - 8, "Mapa");
	modeMap->callback (cbModeMap);
	modeMap->tooltip ("Editar el mapa (F2; TAB cambia de modo)");
	x += 72;
	modePon = new Fl_Radio_Light_Button (x, MH + 4, 90, TH - 8, "Ponedor");
	modePon->callback (cbModePon);
	modePon->tooltip ("Poner enemigos y hotspots (F3; TAB cambia de modo)");
	x += 100;
	Fl_Button *bExp = new Fl_Button (x, MH + 4, 90, TH - 8, "Exportar");
	bExp->callback (cbExportAll);
	bExp->tooltip ("Exporta el mapa (.map) y los enemigos (.ene) a donde se exportaron la última vez (Ctrl+E)");
	x += 98;
	gridButton = new Fl_Toggle_Button (x, MH + 4, 80, TH - 8, "Rejilla");
	gridButton->callback (cbGrid);
	gridButton->tooltip ("Rejilla de tiles (G)");
	x += 80;
	// Los Fl_Choice llevan la etiqueta a la izquierda: se deja sitio
	fl_font (FL_HELVETICA, FL_NORMAL_SIZE);
	auto lw = [] (const char *l) { return (int) fl_width (l) + 18; };
	x += lw ("Zoom del mapa");
	mapZoomChoice = new Fl_Choice (x, MH + 4, 60, TH - 8, "Zoom del mapa");
	x += 60 + lw ("Zoom de la paleta");
	palZoomChoice = new Fl_Choice (x, MH + 4, 60, TH - 8, "Zoom de la paleta");
	x += 60 + lw ("Tileset");
	for (int z = 1; z <= 4; z ++) {
		char b [8]; snprintf (b, sizeof b, "%dx", z);
		mapZoomChoice->add (b);
		palZoomChoice->add (b);
	}
	mapZoomChoice->callback ([] (Fl_Widget *, void *) { cbMapZoom (nullptr, (void *) (intptr_t) (mapZoomChoice->value () + 1)); });
	palZoomChoice->callback ([] (Fl_Widget *, void *) { cbPalZoom (nullptr, (void *) (intptr_t) (palZoomChoice->value () + 1)); });
	app.tilesetChoice = new Fl_Choice (x, MH + 4, 160, TH - 8, "Tileset");
	app.tilesetChoice->callback ([] (Fl_Widget *, void *) {
		if (app.proj.tilesets.empty ()) return;
		app.proj.currentTileset = app.tilesetChoice->value ();
		app.redrawAll ();
	});
	app.tilesetChoice->tooltip ("El tileset con el que se ve el mapa (ZX, CPC, GB...)");
	Fl_Box *tbr = new Fl_Box (W - 1, MH, 1, TH);
	tb->resizable (tbr);
	tb->end ();

	// Mapa y paleta, con un separador que se puede arrastrar
	Fl_Tile *tile = new Fl_Tile (0, MH + TH, W, H - MH - TH - HH);
	app.map = new MapArea (0, MH + TH, W - PW, H - MH - TH - HH);
	app.pal = new PaletteArea (W - PW, MH + TH, PW, H - MH - TH - HH);
	tile->end ();

	// El HUD
	app.hud = new Fl_Box (0, H - HH, W, HH);
	app.hud->box (FL_FLAT_BOX);
	app.hud->color (fl_rgb_color (20, 20, 24));
	app.hud->labelcolor (fl_rgb_color (255, 220, 120));
	app.hud->labelfont (FL_COURIER_BOLD);
	app.hud->labelsize (15);
	app.hud->align (FL_ALIGN_INSIDE | FL_ALIGN_LEFT);

	app.win->end ();
	app.win->resizable (tile);
	app.win->size_range (640, 400);
	app.win->callback ([] (Fl_Widget *, void *) {
		// La X de la ventana (y ESC, que no cierra)
		if (Fl::event () == FL_SHORTCUT && Fl::event_key () == FL_Escape) return;
		cbQuit (nullptr, nullptr);
	});

	app.proj.reset (16, 16, 15, 10, 1, 1);
	syncToolbar ();
	modeMap->value (1);
	// Solo el nombre del programa: las opciones de FLTK no se usan
	app.win->show (1, argv);
	if (!open.empty ()) openProject (open);
	else app.projectChanged ();
	if (!newFmp.empty ()) importFmp (true, newFmp, true);
	if (!importFmpFile.empty ()) importFmp (false, importFmpFile, true);
	// Para las pruebas
	if (!importEne.empty ()) {
		std::string err, warn;
		if (!app.proj.readEne (importEne, err, warn)) fprintf (stderr, "%s\n", err.c_str ());
		if (!warn.empty ()) fprintf (stderr, "%s", warn.c_str ());
		app.redrawAll ();
	}
	if (!importBehs.empty ()) { std::string err; int n; if (!app.proj.readBehs (importBehs, err, n)) fprintf (stderr, "%s\n", err.c_str ()); }
	if (!exportBehsTo.empty ()) { std::string err; if (!app.proj.writeBehs (exportBehsTo, err)) fprintf (stderr, "%s\n", err.c_str ()); }
	if (runCheck) {
		for (auto &i : behaviours::check ()) printf ("%s %s\n", i.error ? "ERROR" : "aviso", i.text.c_str ());
		behaviours::showResults ();
	}
	if (ponMode) app.setMode (App::PONEDOR);
	if (!exportEneTo.empty ()) { std::string err; if (!app.proj.writeEne (exportEneTo, err)) fprintf (stderr, "%s\n", err.c_str ()); }
	if (tsel >= 0 && tsel < (int) app.proj.tilesets.size ()) { app.proj.currentTileset = tsel; app.refreshTilesets (); app.redrawAll (); }
	if (!saveTo.empty ()) { std::string err; if (!app.proj.save (saveTo, err)) fprintf (stderr, "%s\n", err.c_str ()); }
	if (!exportTo.empty ()) { std::string err; if (!app.proj.writeMap (exportTo, err)) fprintf (stderr, "%s\n", err.c_str ()); }
	if (!exportStsTo.empty ()) { std::string err; if (!app.proj.writeSts (exportStsTo, err)) fprintf (stderr, "%s\n", err.c_str ()); }
	syncToolbar ();
	if (!shotFile.empty ()) Fl::add_timeout (delay / 1000.0, shotCb);
	return Fl::run ();
}
