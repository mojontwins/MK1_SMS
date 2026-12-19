// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Cheril the Writer: levels.
//
//  #  map  tileset  sprite set  music
//  0  04   ts1      e1          ingame
//  1  01   ts1      e1          ingame
//  2  03   ts3      e3          graveyard
//  3  00   ts0      e0          tech
//  4  02   ts2      e2          pirate (the tank)

// Initial screen & position, per level

#ifdef TEST_SCR_INI
	// Test builds (build.sh -DTEST_SCR_INI=n -DTEST_INI_X=x -DTEST_INI_Y=y):
	// every level starts there
	const unsigned char l_scr_ini [] = 			{ TEST_SCR_INI, TEST_SCR_INI, TEST_SCR_INI, TEST_SCR_INI, TEST_SCR_INI };
	const unsigned char l_ini_x [] = 			{ TEST_INI_X, TEST_INI_X, TEST_INI_X, TEST_INI_X, TEST_INI_X };
	const unsigned char l_ini_y [] = 			{ TEST_INI_Y, TEST_INI_Y, TEST_INI_Y, TEST_INI_Y, TEST_INI_Y };
#else
	const unsigned char l_scr_ini [] = 			{ 0, 6, 23, 18, 12 };
	const unsigned char l_ini_x [] = 			{ 2, 7, 3, 3, 8 };
	const unsigned char l_ini_y [] = 			{ 2, 4, 3, 3, 2 };
#endif
const unsigned char l_map_w [] = 				{ 6, 8, 4, 6, 6 };
const unsigned char l_map_h [] =				{ 2, 3, 6, 4, 4 };

// Scroll sections (build.sh scroll: assets/sections.h, from ../sections.txt)
#ifdef MAP_SCROLL_SECTIONS
	const unsigned char * const l_sec_room [] = { MAP_04_sec_room, MAP_01_sec_room, MAP_03_sec_room, MAP_00_sec_room, MAP_02_sec_room };
	const unsigned char * const l_sec_info [] = { MAP_04_sec_info, MAP_01_sec_info, MAP_03_sec_info, MAP_00_sec_info, MAP_02_sec_info };
#endif

// # of objects.

const unsigned char l_player_max_objects [] =	{ 0xff, 0xff, 0xff, 0xff, 0xff };

// # of killable enemies

const unsigned char l_player_max_enems [] = 	{ KILLABLE_ENEMS_4, KILLABLE_ENEMS_1, KILLABLE_ENEMS_3, KILLABLE_ENEMS_0, KILLABLE_ENEMS_2 };

// Palettes (SMS: from smsgfx, assets/gfx_*.h). The sprite palettes are the
// NES palss0..3 as variants of the sprite art's colours.

const unsigned char * const l_pal_bg [] = 		{ ts1_pal_bg, ts1_pal_bg, ts3_pal_bg, ts0_pal_bg, ts2_pal_bg };
const unsigned char * const l_pal_fg [] = 		{ sms_pal_spr_lv1, sms_pal_spr_lv1, sms_pal_spr_lv3, sms_pal_spr, sms_pal_spr_lv2 };

// Metatiles

// SMS: resource ids; the level's metatiles are copied to RAM (LEVEL_TMAPS_RAM)
const unsigned char l_ts_tmaps [] = 			{ LIB_TS1_TMAPS, LIB_TS1_TMAPS, LIB_TS3_TMAPS, LIB_TS0_TMAPS, LIB_TS2_TMAPS };
const unsigned char * const l_behs [] = 		{ behs1, behs1, behs3, behs0, behs2 };

// SMS: graphics loaded at the start of each level (mainloop/asset_setup.h):
// the tileset's background tiles and the sprite set.

const unsigned char l_bg_tiles [] = 			{ LIB_TS1_TILES, LIB_TS1_TILES, LIB_TS3_TILES, LIB_TS0_TILES, LIB_TS2_TILES };
const unsigned char l_spr_set [] = 				{ LIB_SPRSET_E1, LIB_SPRSET_E1, LIB_SPRSET_E3, LIB_SPRSET_E0, LIB_SPRSET_E2 };

// Enemy spriteset

const unsigned char * const * const l_spr_enems [] =
												{ spr_enems1, spr_enems1, spr_enems3, spr_enems0, spr_enems2 };

// Map data (SMS: maps in data banks, screen offsets in assets/maps.h)

const unsigned char l_map_chr_rom_bank [] = 	{ MAP_04_CHRROM, MAP_01_CHRROM, MAP_03_CHRROM, MAP_00_CHRROM, MAP_02_CHRROM };
const unsigned int * const l_map [] = 			{ map_04_scr_offsets, map_01_scr_offsets, map_03_scr_offsets, map_00_scr_offsets, map_02_scr_offsets };

#ifndef DEACTIVATE_KEYS
	const unsigned char * const l_locks [] = 	{ 0, 0, map_03_locks, map_00_locks, 0 };
	const unsigned char l_n_bolts [] = 			{ 1, 1, MAP_03_N_LOCKS / 2, MAP_00_N_LOCKS / 2, 1 };	// N_LOCKS is in bytes, 2 per lock
#endif

// Enemies and hotspots (SMS: in data banks, agnes_lib, data/enemsN.bin)

const unsigned char l_enems_chr_rombank [] = 	{ LIB_ENEMS_4_BANK, LIB_ENEMS_1_BANK, LIB_ENEMS_3_BANK, LIB_ENEMS_0_BANK, LIB_ENEMS_2_BANK };
const unsigned int l_enems [] = 				{ LIB_ENEMS_4_ADDR, LIB_ENEMS_1_ADDR, LIB_ENEMS_3_ADDR, LIB_ENEMS_0_ADDR, LIB_ENEMS_2_ADDR };
const unsigned int l_hotspots [] = 				{
													LIB_ENEMS_4_ADDR + HOTSPOTS_OFFSET_4,
													LIB_ENEMS_1_ADDR + HOTSPOTS_OFFSET_1,
													LIB_ENEMS_3_ADDR + HOTSPOTS_OFFSET_3,
													LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0,
													LIB_ENEMS_2_ADDR + HOTSPOTS_OFFSET_2
												};

// Interactives

#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
	const unsigned char * const l_interactives [] =
												{ interactives0, interactives1, interactives2, interactives3, interactives4 };
#endif

// Music track

const unsigned char l_music [] = 				{ LIB_MUS_INGAME, LIB_MUS_INGAME, LIB_MUS_GRAVEYARD, LIB_MUS_TECH, LIB_MUS_PIRATE };
