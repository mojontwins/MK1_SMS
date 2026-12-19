// base64.cpp - Ver base64.h.
// Copyleft 2026 The Mojon Twins

#include "base64.h"

static const char *B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64Encode (const std::vector<uint8_t> &d) {
	std::string o;
	o.reserve ((d.size () + 2) / 3 * 4);
	size_t i = 0;
	for (; i + 2 < d.size (); i += 3) {
		unsigned v = (d [i] << 16) | (d [i + 1] << 8) | d [i + 2];
		o += B64 [v >> 18]; o += B64 [(v >> 12) & 63]; o += B64 [(v >> 6) & 63]; o += B64 [v & 63];
	}
	if (i < d.size ()) {
		unsigned v = d [i] << 16;
		if (i + 1 < d.size ()) v |= d [i + 1] << 8;
		o += B64 [v >> 18]; o += B64 [(v >> 12) & 63];
		o += (i + 1 < d.size ()) ? B64 [(v >> 6) & 63] : '=';
		o += '=';
	}
	return o;
}

bool base64Decode (const std::string &t, std::vector<uint8_t> &out) {
	int val [256];
	for (int i = 0; i < 256; i ++) val [i] = -1;
	for (int i = 0; i < 64; i ++) val [(unsigned char) B64 [i]] = i;
	out.clear ();
	unsigned acc = 0; int bits = 0;
	for (unsigned char c : t) {
		if (c == '=' ) break;
		if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
		if (val [c] < 0) return false;
		acc = (acc << 6) | val [c]; bits += 6;
		if (bits >= 8) { bits -= 8; out.push_back ((acc >> bits) & 0xff); }
	}
	return true;
}
