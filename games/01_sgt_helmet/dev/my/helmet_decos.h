// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// helmet_decos.h: decorations, used by the map renderer
// (my/map_renderer_customization.h). Included from my/extra_vars.h because
// the renderer is compiled early (engine/printer.h).

// Decorations: YX pairs (high nibble x, low nibble y) + tile, 0xff ends.

const unsigned char decos_computer [] = { 0x64, 32, 0x74, 33, 0x84, 34, 0x65, 36, 0x75, 37, 0x85, 38, 0xff };
const unsigned char decos_bombs [] = { 0x45, 17, 0x43, 17, 0x72, 17, 0xA3, 17, 0xA5, 17, 0xff };
const unsigned char decos_moto [] = { 0x14, 40, 0x24, 41, 0xff };

// Decorations into map_buff (renderer, screen off)
void decos_to_buff (const unsigned char *p) {
	while ((rda = *p) != 0xff) {
		map_buff [((rda & 15) << 4) | (rda >> 4)] = p [1];
		p += 2;
	}
}

