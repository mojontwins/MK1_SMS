// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene: levels. Level = world * 3 + act; act 2 is the boss.
//
//  #  map  tileset  bg palette  sprite set  sprite palette  music
//  0  00   ts0      ts0         1           base            trogloditas   Benny Hill
//  1  01   ts0      ts0         1           base            trogloditas
//  2  02   ts0      ts0         5           base            bossed
//  3  10   ts1      ts1         1           1               ana           Broken Fridge
//  4  11   ts1      ts1         1           1               ana
//  5  12   ts1      ts1         5           base            bossed
//  6  20   ts2      ts2         2           base            de mentira    Bosque de Badajoz
//  7  21   ts2      ts2 2a      2           base            de mentira
//  8  22   ts2      ts2         5           base            bossed
//  9  30   ts3      ts3 (3a)    3           base (0a)       cheril        Wet Ruins (underwater)
// 10  31   ts3      ts3 (3a)    3           base (0a)       cheril
// 11  32   ts3      ts3 (3a)    5           base (0a)       bossed
// 12  40   ts4      ts4         4           base            trogloditas   Crap Brain
// 13  41   ts4b     ts4b        4           base            trogloditas
// 14  42   ts4      ts4 4a      5           2               bossed
// 15  50   ts5      ts5 (5a)    4           base            de mentira    Ola K Ase
// 16  51   ts5b     ts5b        4           base            de mentira
// 17  52   ts4      ts4 5c      6           base            bossed        (Somari)

// Initial screen & position, per level

#ifdef TEST_SCR_INI
	// Test builds (build.sh -DTEST_SCR_INI=n -DTEST_INI_X=x -DTEST_INI_Y=y):
	// every level starts there
	#define TS3(a)	a, a, a
	const unsigned char l_scr_ini [] = 			{ TS3 (TEST_SCR_INI), TS3 (TEST_SCR_INI), TS3 (TEST_SCR_INI), TS3 (TEST_SCR_INI), TS3 (TEST_SCR_INI), TS3 (TEST_SCR_INI) };
	const unsigned char l_ini_x [] = 			{ TS3 (TEST_INI_X), TS3 (TEST_INI_X), TS3 (TEST_INI_X), TS3 (TEST_INI_X), TS3 (TEST_INI_X), TS3 (TEST_INI_X) };
	const unsigned char l_ini_y [] = 			{ TS3 (TEST_INI_Y), TS3 (TEST_INI_Y), TS3 (TEST_INI_Y), TS3 (TEST_INI_Y), TS3 (TEST_INI_Y), TS3 (TEST_INI_Y) };
#else
	const unsigned char l_scr_ini [] = 			{
													20, 0, 0, 	// Benny Hill Zone
													15, 24, 0, 	// Broken Fridge Zone
													19, 15, 2, 	// Bosque de Badajoz Zone
													0, 0, 0,	// Wet Ruins Zone
													15, 20, 0,  // Crap Brain Zone
													15, 19, 0, 	// Ola K Ase Zone
												};
	const unsigned char l_ini_x [] = 			{
													3, 2, 3,	// Benny Hill Zone
													2, 12, 3, 	// Broken Fridge Zone
													3, 3, 3,	// Bosque de Badajoz Zone
													2, 3, 3, 	// Wet Ruins Zone
													3, 3, 3, 	// Crap Brain Zone
													3, 3, 3, 	// Ola K Ase Zone
												};
	const unsigned char l_ini_y [] = 			{
													3, 3, 3,	// Benny Hill Zone
													3, 3, 3,	// Broken Fridge Zone
													3, 3, 3, 	// Bosque de Badajoz Zone
													6, 6, 6, 	// Wet Ruins Zone
													3, 3, 3,	// Crap Brain Zone
													3, 3, 3, 	// Ola K Ase Zone
												};
#endif
const unsigned char l_map_w [] = 				{
													MAP_00_W, MAP_01_W, MAP_02_W,	// Benny Hill Zone
													MAP_10_W, MAP_11_W, MAP_12_W,	// Broken Fridge Zone
													MAP_20_W, MAP_21_W, MAP_22_W,	// Bosque de Badajoz Zone
													MAP_30_W, MAP_31_W, MAP_32_W,	// Wet Ruins Zone
													MAP_40_W, MAP_41_W, MAP_42_W,	// Crap Brain Zone
													MAP_50_W, MAP_51_W, MAP_52_W,	// Ola K Ase Zone
												};
const unsigned char l_map_h [] = 				{
													MAP_00_H, MAP_01_H, MAP_02_H,	// Benny Hill Zone
													MAP_10_H, MAP_11_H, MAP_12_H, 	// Broken Fridge Zone
													MAP_20_H, MAP_21_H, MAP_22_H, 	// Bosque de Badajoz Zone
													MAP_30_H, MAP_31_H, MAP_32_H, 	// Wet Ruins Zone
													MAP_40_H, MAP_41_H, MAP_42_H,	// Crap Brain Zone
													MAP_50_H, MAP_51_H, MAP_52_H,	// Ola K Ase Zone
												};

// Scroll sections (assets/sections.h, from ../sections.txt)
#ifdef MAP_SCROLL_SECTIONS
	const unsigned char * const l_sec_room [] = {
													MAP_00_sec_room, MAP_01_sec_room, MAP_02_sec_room,
													MAP_10_sec_room, MAP_11_sec_room, MAP_12_sec_room,
													MAP_20_sec_room, MAP_21_sec_room, MAP_22_sec_room,
													MAP_30_sec_room, MAP_31_sec_room, MAP_32_sec_room,
													MAP_40_sec_room, MAP_41_sec_room, MAP_42_sec_room,
													MAP_50_sec_room, MAP_51_sec_room, MAP_52_sec_room,
												};
	const unsigned char * const l_sec_info [] = {
													MAP_00_sec_info, MAP_01_sec_info, MAP_02_sec_info,
													MAP_10_sec_info, MAP_11_sec_info, MAP_12_sec_info,
													MAP_20_sec_info, MAP_21_sec_info, MAP_22_sec_info,
													MAP_30_sec_info, MAP_31_sec_info, MAP_32_sec_info,
													MAP_40_sec_info, MAP_41_sec_info, MAP_42_sec_info,
													MAP_50_sec_info, MAP_51_sec_info, MAP_52_sec_info,
												};
#endif

// # of objects.

const unsigned char l_player_max_objects [] =	{
													MAX_HOTSPOTS_TYPE_1_00, MAX_HOTSPOTS_TYPE_1_01, 0, 	// Benny Hill Zone
													MAX_HOTSPOTS_TYPE_1_10, MAX_HOTSPOTS_TYPE_1_11, 0, 	// Broken Fridge Zone
													MAX_HOTSPOTS_TYPE_1_20, MAX_HOTSPOTS_TYPE_1_21, 0, 	// Bosque de Badajoz Zone
													MAX_HOTSPOTS_TYPE_1_30, MAX_HOTSPOTS_TYPE_1_31, 0, 	// Wet Ruins Zone
													MAX_HOTSPOTS_TYPE_1_40, MAX_HOTSPOTS_TYPE_1_41, 0, 	// Crap Brain Zone
													MAX_HOTSPOTS_TYPE_1_50, MAX_HOTSPOTS_TYPE_1_51, 0, 	// Ola K Ase Zone
												};

// # of killable enemies

const unsigned char l_player_max_enems [] = 	{
													KILLABLE_ENEMS_00, KILLABLE_ENEMS_01, 1, // Benny Hill Zone
													KILLABLE_ENEMS_10, KILLABLE_ENEMS_11, 1, // Broken Fridge Zone
													KILLABLE_ENEMS_20, KILLABLE_ENEMS_21, 1, // Bosque de Badajoz Zone
													KILLABLE_ENEMS_30, KILLABLE_ENEMS_31, 1, // Wet Ruins Zone
													KILLABLE_ENEMS_40, KILLABLE_ENEMS_41, 1, // Crap Brain Zone
													KILLABLE_ENEMS_50, KILLABLE_ENEMS_51, 1, // Ola K Ase Zone
												};

// Palettes (SMS: from smsgfx, assets/gfx_*.h). The NES palette variants
// (palts2a, palts4a, palts5c, palss1, palss2) are colour remaps of the
// tileset / sprite art (gfx/remap_*.png). Wet Ruins swaps to the underwater
// ones (ts3_pal_bg_3a, sms_pal_spr_0a) and Ola K Ase flashes with
// ts5_pal_bg_5a in my/ code.

const unsigned char * const l_pal_bg [] = 		{
													ts0_pal_bg, ts0_pal_bg, ts0_pal_bg,			// Benny Hill Zone
													ts1_pal_bg, ts1_pal_bg, ts1_pal_bg,			// Broken Fridge Zone
													ts2_pal_bg, ts2_pal_bg_2a, ts2_pal_bg,		// Bosque de Badajoz Zone
													ts3_pal_bg, ts3_pal_bg, ts3_pal_bg,			// Wet Ruins Zone
													ts4_pal_bg, ts4b_pal_bg, ts4_pal_bg_4a,		// Crap Brain Zone
													ts5_pal_bg, ts5b_pal_bg, ts4_pal_bg_5c,		// Ola K Ase Zone
												};
const unsigned char * const l_pal_fg [] = 		{
													sms_pal_spr, sms_pal_spr, sms_pal_spr,		// Benny Hill Zone
													sms_pal_spr_1, sms_pal_spr_1, sms_pal_spr,	// Broken Fridge Zone
													sms_pal_spr, sms_pal_spr, sms_pal_spr,		// Bosque de Badajoz Zone
													sms_pal_spr, sms_pal_spr, sms_pal_spr,		// Wet Ruins Zone
													sms_pal_spr, sms_pal_spr, sms_pal_spr_2,	// Crap Brain Zone
													sms_pal_spr, sms_pal_spr, sms_pal_spr,		// Ola K Ase Zone
												};

// SMS: the colour of the border and of the column the scroller masks on the
// left: the NES backdrop colour of each level (its palette entry 0). It goes
// in sprite palette entry 0 (transparent, so free), which the border shows
// (my/on_entering_screen.h). Underwater (Wet Ruins): 0x14.
const unsigned char l_backdrop [] = {
	0x04, 0x04, 0x04, 0x35, 0x35, 0x35, 0x14, 0x00, 0x14,
	0x05, 0x05, 0x05, 0x15, 0x15, 0x00, 0x20, 0x15, 0x15
};

// Metatiles

// SMS: resource ids; the level's metatiles are copied to RAM (LEVEL_TMAPS_RAM)
const unsigned char l_ts_tmaps [] = 			{
													LIB_TS0_TMAPS, LIB_TS0_TMAPS, LIB_TS0_TMAPS,	// Benny Hill Zone
													LIB_TS1_TMAPS, LIB_TS1_TMAPS, LIB_TS1_TMAPS,	// Broken Fridge Zone
													LIB_TS2_TMAPS, LIB_TS2_TMAPS, LIB_TS2_TMAPS,	// Bosque de Badajoz Zone
													LIB_TS3_TMAPS, LIB_TS3_TMAPS, LIB_TS3_TMAPS,	// Wet Ruins Zone
													LIB_TS4_TMAPS, LIB_TS4B_TMAPS, LIB_TS4_TMAPS,	// Crap Brain Zone
													LIB_TS5_TMAPS, LIB_TS5B_TMAPS, LIB_TS4_TMAPS,	// Ola K Ase Zone
												};
const unsigned char * const l_behs [] = 		{
													behs0, behs0, behs0, // Benny Hill Zone
													behs1, behs1, behs1, // Broken Fridge Zone
													behs2, behs2, behs2, // Bosque de Badajoz Zone
													behs3, behs3, behs3, // Wet Ruins Zone
													behs4, behs4b, behs4, // Crap Brain Zone
													behs5, behs5b, behs4, // Ola K Ase Zone
												};

// SMS: graphics loaded at the start of each level (mainloop/asset_setup.h):
// the tileset's background tiles and the sprite set (gfx/sprites.spt).

const unsigned char l_bg_tiles [] = 			{
													LIB_TS0_TILES, LIB_TS0_TILES, LIB_TS0_TILES,	// Benny Hill Zone
													LIB_TS1_TILES, LIB_TS1_TILES, LIB_TS1_TILES,	// Broken Fridge Zone
													LIB_TS2_TILES, LIB_TS2_TILES, LIB_TS2_TILES,	// Bosque de Badajoz Zone
													LIB_TS3_TILES, LIB_TS3_TILES, LIB_TS3_TILES,	// Wet Ruins Zone
													LIB_TS4_TILES, LIB_TS4B_TILES, LIB_TS4_TILES,	// Crap Brain Zone
													LIB_TS5_TILES, LIB_TS5B_TILES, LIB_TS4_TILES,	// Ola K Ase Zone
												};
const unsigned char l_spr_set [] = 				{
													LIB_SPRSET_1, LIB_SPRSET_1, LIB_SPRSET_5,	// Benny Hill Zone
													LIB_SPRSET_1, LIB_SPRSET_1, LIB_SPRSET_5,	// Broken Fridge Zone
													LIB_SPRSET_2, LIB_SPRSET_2, LIB_SPRSET_5,	// Bosque de Badajoz Zone
													LIB_SPRSET_3, LIB_SPRSET_3, LIB_SPRSET_5,	// Wet Ruins Zone
													LIB_SPRSET_4, LIB_SPRSET_4, LIB_SPRSET_5,	// Crap Brain Zone
													LIB_SPRSET_4, LIB_SPRSET_4, LIB_SPRSET_6,	// Ola K Ase Zone
												};

// Enemy spriteset (assets/metasprites.h)

const unsigned char * const * const l_spr_enems [] =
												{
													spr_enems1, spr_enems1, spr_enems_boss, // Benny Hill Zone
													spr_enems1, spr_enems1, spr_enems_boss, // Broken Fridge Zone
													spr_enems2, spr_enems2, spr_enems_boss, // Bosque de Badajoz Zone
													spr_enems3, spr_enems3, spr_enems_boss, // Wet Ruins Zone
													spr_enems4, spr_enems4, spr_enems_boss, // Crap Brain Zone
													spr_enems4, spr_enems4, spr_enems5, 	// Ola K Ase Zone
												};

// Map data (SMS: maps in data banks, screen offsets in assets/maps.h)

const unsigned char l_map_chr_rom_bank [] = 	{
													MAP_00_CHRROM, MAP_01_CHRROM, MAP_02_CHRROM,  // Benny Hill Zone
													MAP_10_CHRROM, MAP_11_CHRROM, MAP_12_CHRROM,  // Broken Fridge Zone
													MAP_20_CHRROM, MAP_21_CHRROM, MAP_22_CHRROM,  // Bosque de Badajoz Zone
													MAP_30_CHRROM, MAP_31_CHRROM, MAP_32_CHRROM,  // Wet Ruins Zone
													MAP_40_CHRROM, MAP_41_CHRROM, MAP_42_CHRROM,  // Crap Brain Zone
													MAP_50_CHRROM, MAP_51_CHRROM, MAP_52_CHRROM,  // Ola K Ase Zone
												};
const unsigned int * const l_map [] = 			{
													map_00_scr_offsets, map_01_scr_offsets, map_02_scr_offsets, // Benny Hill Zone
													map_10_scr_offsets, map_11_scr_offsets, map_12_scr_offsets, // Broken Fridge Zone
													map_20_scr_offsets, map_21_scr_offsets, map_22_scr_offsets, // Bosque de Badajoz
													map_30_scr_offsets, map_31_scr_offsets, map_32_scr_offsets, // Wet Ruins Zone
													map_40_scr_offsets, map_41_scr_offsets, map_42_scr_offsets, // Crap Brain Zone
													map_50_scr_offsets, map_51_scr_offsets, map_52_scr_offsets, // Ola K Ase Zone
												};

// Enemies and hotspots (SMS: in data banks, agnes_lib, data/enemsNN.bin)

const unsigned char l_enems_chr_rombank [] = 	{
													LIB_ENEMS_00_BANK, LIB_ENEMS_01_BANK, LIB_ENEMS_02_BANK,
													LIB_ENEMS_10_BANK, LIB_ENEMS_11_BANK, LIB_ENEMS_12_BANK,
													LIB_ENEMS_20_BANK, LIB_ENEMS_21_BANK, LIB_ENEMS_22_BANK,
													LIB_ENEMS_30_BANK, LIB_ENEMS_31_BANK, LIB_ENEMS_32_BANK,
													LIB_ENEMS_40_BANK, LIB_ENEMS_41_BANK, LIB_ENEMS_42_BANK,
													LIB_ENEMS_50_BANK, LIB_ENEMS_51_BANK, LIB_ENEMS_52_BANK,
												};
const unsigned int l_enems [] = 				{
													LIB_ENEMS_00_ADDR, LIB_ENEMS_01_ADDR, LIB_ENEMS_02_ADDR,
													LIB_ENEMS_10_ADDR, LIB_ENEMS_11_ADDR, LIB_ENEMS_12_ADDR,
													LIB_ENEMS_20_ADDR, LIB_ENEMS_21_ADDR, LIB_ENEMS_22_ADDR,
													LIB_ENEMS_30_ADDR, LIB_ENEMS_31_ADDR, LIB_ENEMS_32_ADDR,
													LIB_ENEMS_40_ADDR, LIB_ENEMS_41_ADDR, LIB_ENEMS_42_ADDR,
													LIB_ENEMS_50_ADDR, LIB_ENEMS_51_ADDR, LIB_ENEMS_52_ADDR,
												};
const unsigned int l_hotspots [] = 				{
													LIB_ENEMS_00_ADDR + HOTSPOTS_OFFSET_00, LIB_ENEMS_01_ADDR + HOTSPOTS_OFFSET_01, LIB_ENEMS_02_ADDR + HOTSPOTS_OFFSET_02,
													LIB_ENEMS_10_ADDR + HOTSPOTS_OFFSET_10, LIB_ENEMS_11_ADDR + HOTSPOTS_OFFSET_11, LIB_ENEMS_12_ADDR + HOTSPOTS_OFFSET_12,
													LIB_ENEMS_20_ADDR + HOTSPOTS_OFFSET_20, LIB_ENEMS_21_ADDR + HOTSPOTS_OFFSET_21, LIB_ENEMS_22_ADDR + HOTSPOTS_OFFSET_22,
													LIB_ENEMS_30_ADDR + HOTSPOTS_OFFSET_30, LIB_ENEMS_31_ADDR + HOTSPOTS_OFFSET_31, LIB_ENEMS_32_ADDR + HOTSPOTS_OFFSET_32,
													LIB_ENEMS_40_ADDR + HOTSPOTS_OFFSET_40, LIB_ENEMS_41_ADDR + HOTSPOTS_OFFSET_41, LIB_ENEMS_42_ADDR + HOTSPOTS_OFFSET_42,
													LIB_ENEMS_50_ADDR + HOTSPOTS_OFFSET_50, LIB_ENEMS_51_ADDR + HOTSPOTS_OFFSET_51, LIB_ENEMS_52_ADDR + HOTSPOTS_OFFSET_52,
												};

// Interactives

#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
	const unsigned char * const l_interactives [] =
												{ interactives0, interactives1 };
#endif

// Music track

const unsigned char l_music [] = 				{
													LIB_MUS_TROGLODITAS, LIB_MUS_TROGLODITAS, LIB_MUS_BOSSED,	// Benny Hill Zone
													LIB_MUS_ANA, LIB_MUS_ANA, LIB_MUS_BOSSED,					// Broken Fridge Zone
													LIB_MUS_DE_MENTIRA, LIB_MUS_DE_MENTIRA, LIB_MUS_BOSSED,		// Bosque de Badajoz Zone
													LIB_MUS_CHERIL, LIB_MUS_CHERIL, LIB_MUS_BOSSED,				// Wet Ruins Zone
													LIB_MUS_TROGLODITAS, LIB_MUS_TROGLODITAS, LIB_MUS_BOSSED,	// Crap Brain Zone
													LIB_MUS_DE_MENTIRA, LIB_MUS_DE_MENTIRA, LIB_MUS_BOSSED,		// Ola K Ase Zone
												};
