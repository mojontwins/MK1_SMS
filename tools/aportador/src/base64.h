// base64.h - Para guardar los PNG de los tilesets dentro del proyecto.
// Copyleft 2026 The Mojon Twins

#pragma once

#include <cstdint>
#include <string>
#include <vector>

std::string base64Encode (const std::vector<uint8_t> &data);
bool base64Decode (const std::string &text, std::vector<uint8_t> &out);
