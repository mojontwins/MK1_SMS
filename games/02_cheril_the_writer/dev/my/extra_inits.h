// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// extra_inits.h
// Extra stuff you have to initialize before the level starts

// Palette cycling, levels 0 and 1: the quicksand (NES palette 3, colours
// 0x18, 0x17, 0x27 in entries 13..15). SMS: one 16-colour palette for the
// whole background, so find where smsgfx put the quicksand colours: its own
// marker colour 0x16 (gfx/ts1.png), and e75f13, ffa347 (0x07, 0x1B).

pal_cycle [0] = 0x16;
pal_cycle [1] = 0x07;
pal_cycle [2] = 0x1B;

for (gpit = 0; gpit < 3; ++ gpit) {
	pal_cycle_i [gpit] = 0;
	for (rda = 0; rda < 16; ++ rda) if (c_pal_bg [rda] == pal_cycle [gpit]) pal_cycle_i [gpit] = rda;
}

pal_cycle [0] = 0x06;	// af7f00: the marker only marks the entry

// SMS: this level's background layer, from its data bank
if (bgs [level] != 0xff) lib_copy (bgs [level], bg_ram);

level0_gate = 0;	// There's a gate in level 0 which will be opened upon talking to Amador
level1_gate = 0;	// There's a gate in level 1 which will be opened solving a puzzle
