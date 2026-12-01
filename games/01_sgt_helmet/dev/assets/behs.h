// Sgt. Helmet, Edicion Definitiva: tile behaviours (CPC numbering, ts_def.png)
// 0 walk, 1 kills, 8 obstacle, 10 lock, 11 pushable, 16 breakable, 34 tile_get.
//  0-15: map tiles (8 = fence: breakable + kills, 14 pushable, 15 lock)
// 16-31: 17 planted bomb, 21 hostage (tile_get), 30 alt grass, 31 breaking
// 32-41: decorations (computer 32-34/36-38, bike 40-41): obstacles

const unsigned char behs0 [] = {
	0, 0, 8, 8, 8, 8, 8, 8,17, 8, 8, 8, 8, 8,11,10,
	0, 0, 0, 0, 0,34, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0
};
