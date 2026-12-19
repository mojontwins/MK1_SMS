// json.cpp - Ver json.h.
// Copyleft 2026 The Mojon Twins

#include "json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

Json &Json::set (const std::string &k, const Json &v) {
	type = Object;
	for (auto &p : o) if (p.first == k) { p.second = v; return p.second; }
	o.push_back ({k, v});
	return o.back ().second;
}

const Json *Json::get (const std::string &k) const {
	if (type != Object) return nullptr;
	for (auto &p : o) if (p.first == k) return &p.second;
	return nullptr;
}

int Json::getInt (const std::string &k, int def) const {
	const Json *j = get (k);
	return (j && j->type == Number) ? (int) j->n : def;
}

bool Json::getBool (const std::string &k, bool def) const {
	const Json *j = get (k);
	return (j && j->type == Bool) ? j->b : def;
}

std::string Json::getString (const std::string &k, const std::string &def) const {
	const Json *j = get (k);
	return (j && j->type == String) ? j->s : def;
}

// --- Lectura --------------------------------------------------------------

namespace {

struct Parser {
	const std::string &t;
	size_t p = 0;
	std::string err;
	int line = 1;

	Parser (const std::string &text) : t (text) {}

	void ws () {
		while (p < t.size ()) {
			char c = t [p];
			if (c == '\n') line ++;
			if (c == ' ' || c == '\t' || c == '\r' || c == '\n') p ++;
			else break;
		}
	}

	bool fail (const std::string &m) {
		if (err.empty ()) err = "línea " + std::to_string (line) + ": " + m;
		return false;
	}

	bool lit (const char *w) {
		size_t l = 0; while (w [l]) l ++;
		if (t.compare (p, l, w) == 0) { p += l; return true; }
		return false;
	}

	bool str (std::string &out) {
		if (t [p] != '"') return fail ("se esperaba una cadena");
		p ++;
		while (p < t.size () && t [p] != '"') {
			char c = t [p ++];
			if (c == '\\') {
				if (p >= t.size ()) break;
				char e = t [p ++];
				switch (e) {
					case 'n': out += '\n'; break;
					case 't': out += '\t'; break;
					case 'r': out += '\r'; break;
					case 'b': out += '\b'; break;
					case 'f': out += '\f'; break;
					case 'u': {
						if (p + 4 > t.size ()) return fail ("\\u incompleto");
						unsigned cp = strtoul (t.substr (p, 4).c_str (), nullptr, 16);
						p += 4;
						// A UTF-8 (sin pares sustitutos: no los escribimos)
						if (cp < 0x80) out += (char) cp;
						else if (cp < 0x800) { out += (char) (0xC0 | (cp >> 6)); out += (char) (0x80 | (cp & 63)); }
						else { out += (char) (0xE0 | (cp >> 12)); out += (char) (0x80 | ((cp >> 6) & 63)); out += (char) (0x80 | (cp & 63)); }
						break;
					}
					default: out += e;
				}
			} else {
				if (c == '\n') line ++;
				out += c;
			}
		}
		if (p >= t.size ()) return fail ("cadena sin cerrar");
		p ++;
		return true;
	}

	bool value (Json &j) {
		ws ();
		if (p >= t.size ()) return fail ("fin inesperado");
		char c = t [p];
		if (c == '{') {
			j = Json::object ();
			p ++; ws ();
			if (t [p] == '}') { p ++; return true; }
			for (;;) {
				ws ();
				std::string k;
				if (!str (k)) return false;
				ws ();
				if (p >= t.size () || t [p] != ':') return fail ("se esperaba ':'");
				p ++;
				Json v;
				if (!value (v)) return false;
				j.o.push_back ({k, v});
				ws ();
				if (p < t.size () && t [p] == ',') { p ++; continue; }
				if (p < t.size () && t [p] == '}') { p ++; return true; }
				return fail ("se esperaba ',' o '}'");
			}
		}
		if (c == '[') {
			j = Json::array ();
			p ++; ws ();
			if (t [p] == ']') { p ++; return true; }
			for (;;) {
				Json v;
				if (!value (v)) return false;
				j.a.push_back (v);
				ws ();
				if (p < t.size () && t [p] == ',') { p ++; continue; }
				if (p < t.size () && t [p] == ']') { p ++; return true; }
				return fail ("se esperaba ',' o ']'");
			}
		}
		if (c == '"') { j.type = Json::String; return str (j.s); }
		if (lit ("true")) { j = Json (true); return true; }
		if (lit ("false")) { j = Json (false); return true; }
		if (lit ("null")) { j = Json (); return true; }
		if (c == '-' || (c >= '0' && c <= '9')) {
			char *e = nullptr;
			double v = strtod (t.c_str () + p, &e);
			p = e - t.c_str ();
			j = Json (v);
			return true;
		}
		return fail (std::string ("carácter inesperado '") + c + "'");
	}
};

}

bool jsonParse (const std::string &text, Json &out, std::string &err) {
	Parser ps (text);
	if (!ps.value (out)) { err = ps.err; return false; }
	ps.ws ();
	if (ps.p != text.size ()) { err = "línea " + std::to_string (ps.line) + ": sobra texto al final"; return false; }
	return true;
}

// --- Escritura ------------------------------------------------------------

namespace {

void writeStr (std::string &o, const std::string &s) {
	o += '"';
	for (unsigned char c : s) {
		switch (c) {
			case '"': o += "\\\""; break;
			case '\\': o += "\\\\"; break;
			case '\n': o += "\\n"; break;
			case '\t': o += "\\t"; break;
			case '\r': o += "\\r"; break;
			default:
				if (c < 32) { char b [8]; snprintf (b, sizeof b, "\\u%04x", c); o += b; }
				else o += (char) c;
		}
	}
	o += '"';
}

void writeNum (std::string &o, double n) {
	char b [32];
	if (n == floor (n) && fabs (n) < 1e15) snprintf (b, sizeof b, "%lld", (long long) n);
	else snprintf (b, sizeof b, "%.10g", n);
	o += b;
}

bool allNumbers (const Json &j) {
	for (auto &v : j.a) if (v.type != Json::Number) return false;
	return true;
}

void write (std::string &o, const Json &j, int ind, int wrap) {
	std::string pad (ind, '\t');
	switch (j.type) {
		case Json::Null: o += "null"; break;
		case Json::Bool: o += j.b ? "true" : "false"; break;
		case Json::Number: writeNum (o, j.n); break;
		case Json::String: writeStr (o, j.s); break;
		case Json::Array:
			if (j.a.empty ()) { o += "[]"; break; }
			if (allNumbers (j)) {
				// Números: en una línea (o en trozos de "wrap")
				o += '[';
				for (size_t i = 0; i < j.a.size (); i ++) {
					if (i) o += (wrap && i % wrap == 0) ? ",\n" + pad + "\t" : ", ";
					writeNum (o, j.a [i].n);
				}
				o += ']';
				break;
			}
			o += "[\n";
			for (size_t i = 0; i < j.a.size (); i ++) {
				o += pad + "\t";
				write (o, j.a [i], ind + 1, wrap);
				if (i + 1 < j.a.size ()) o += ',';
				o += '\n';
			}
			o += pad + ']';
			break;
		case Json::Object:
			if (j.o.empty ()) { o += "{}"; break; }
			// Los objetos pequeños de valores sueltos, en una línea
			if (j.o.size () <= 6) {
				bool flat = true;
				for (auto &p : j.o) if (p.second.type == Json::Array || p.second.type == Json::Object || p.second.s.size () > 40) flat = false;
				if (flat) {
					o += '{';
					for (size_t i = 0; i < j.o.size (); i ++) {
						if (i) o += ", ";
						writeStr (o, j.o [i].first);
						o += ": ";
						write (o, j.o [i].second, ind + 1, wrap);
					}
					o += '}';
					break;
				}
			}
			o += "{\n";
			for (size_t i = 0; i < j.o.size (); i ++) {
				o += pad + "\t";
				writeStr (o, j.o [i].first);
				o += ": ";
				write (o, j.o [i].second, ind + 1, wrap);
				if (i + 1 < j.o.size ()) o += ',';
				o += '\n';
			}
			o += pad + '}';
			break;
	}
}

}

std::string jsonWrite (const Json &j, int wrap) {
	std::string o;
	write (o, j, 0, wrap);
	o += '\n';
	return o;
}
