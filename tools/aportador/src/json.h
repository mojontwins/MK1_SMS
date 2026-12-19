// json.h - Un JSON mínimo para el formato de proyecto de Aportador.
// Copyleft 2026 The Mojon Twins
//
// Solo lo que hace falta: objetos, listas, cadenas, números (enteros y con
// decimales), true, false y null. El escritor deja las listas de números en
// una línea ("a, b, c, ...") para que el fichero se pueda leer a ojo.

#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

struct Json {
	enum Type { Null, Bool, Number, String, Array, Object };
	Type type = Null;
	bool b = false;
	double n = 0;
	std::string s;
	std::vector<Json> a;
	// Los objetos guardan el orden en que se escribieron las claves
	std::vector<std::pair<std::string, Json>> o;

	Json () {}
	Json (bool v) : type (Bool), b (v) {}
	Json (int v) : type (Number), n (v) {}
	Json (double v) : type (Number), n (v) {}
	Json (const char *v) : type (String), s (v) {}
	Json (const std::string &v) : type (String), s (v) {}

	static Json array () { Json j; j.type = Array; return j; }
	static Json object () { Json j; j.type = Object; return j; }

	// Objetos
	Json &set (const std::string &k, const Json &v);
	const Json *get (const std::string &k) const;
	bool has (const std::string &k) const { return get (k) != nullptr; }
	int getInt (const std::string &k, int def = 0) const;
	bool getBool (const std::string &k, bool def = false) const;
	std::string getString (const std::string &k, const std::string &def = "") const;

	// Listas
	Json &push (const Json &v) { a.push_back (v); return a.back (); }
	size_t size () const { return type == Array ? a.size () : o.size (); }

	int asInt () const { return (int) n; }
};

// Lee texto JSON. Si hay un error, devuelve false y lo explica en err.
bool jsonParse (const std::string &text, Json &out, std::string &err);

// Escribe JSON con sangría de tabuladores. Las listas que solo llevan
// números van en una línea; si son muy largas, se parten cada "wrap"
// números (0 = sin partir).
std::string jsonWrite (const Json &j, int wrap = 0);
