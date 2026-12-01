// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// map_renderer_customization.h (MAP_RENDERER_COMPLEX). map_buff holds the
// decompressed screen; the tile_got bits (hostages, broken walls) are
// applied after this.

// Alt grass (tile 30) on 1/16 of tile 0; hostages (13 -> 21) on level 1.
// (CPC my/ci/map_renderer_t_modification.h)

gp_ram = map_buff;
for (rdm = 0; rdm < 192; ++ rdm) {
	rdt = *gp_ram;
	if (rdt == 0) {
		if ((rand8 () & 15) == 1) *gp_ram = 30;
	} else if (rdt == 13 && level == 1) *gp_ram = 21;
	++ gp_ram;
}

// Decorations

if (c_is_classic && n_pant == 0) {
	decos_to_buff (decos_computer);
	if (f_1) decos_to_buff (decos_bombs);
}

if ((n_pant == 21 && (level == 2 || level == 5)) || (n_pant == 5 && level == 7)) {
	decos_to_buff (decos_moto);
}
