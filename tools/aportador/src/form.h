// form.h - Diálogos sencillos: una lista de campos (números, textos,
// casillas) con Aceptar y Cancelar.
// Copyleft 2026 The Mojon Twins

#pragma once

#include <string>
#include <vector>

struct FormField {
	enum Kind { Int, Text, Check, Choice };
	Kind kind;
	std::string label;
	int ival = 0;						// Int, Check (0/1), Choice (índice)
	std::string sval;					// Text
	int minv = 0, maxv = 255;			// Int
	std::vector<std::string> options;	// Choice
	std::string help;					// Texto pequeño debajo (opcional)
	bool hex = false;					// Int en hexadecimal (como en ponedor)

	static FormField integer (const std::string &l, int v, int mn, int mx) { FormField f; f.kind = Int; f.label = l; f.ival = v; f.minv = mn; f.maxv = mx; return f; }
	static FormField hexa (const std::string &l, int v, int mx = 255) { FormField f = integer (l, v, 0, mx); f.hex = true; return f; }
	static FormField text (const std::string &l, const std::string &v) { FormField f; f.kind = Text; f.label = l; f.sval = v; return f; }
	static FormField check (const std::string &l, bool v) { FormField f; f.kind = Check; f.label = l; f.ival = v; return f; }
	static FormField choice (const std::string &l, const std::vector<std::string> &o, int v) { FormField f; f.kind = Choice; f.label = l; f.options = o; f.ival = v; return f; }
};

// Muestra el diálogo. Devuelve true si se acepta (y los campos, cambiados).
// Los números fuera de rango no se aceptan: se avisa y se sigue en el diálogo.
bool runForm (const std::string &title, std::vector<FormField> &fields, const std::string &intro = "");
// Con un tercer botón (extra, p. ej. "Borrar"): devuelve 0 si se cancela, 1
// si se acepta y 2 si se pulsa el tercero.
int runFormEx (const std::string &title, std::vector<FormField> &fields, const std::string &intro, const std::string &extra);
