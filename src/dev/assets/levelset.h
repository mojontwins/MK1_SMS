// MK1_SMS - template
// Levels. One value per level in each array (there is only one level now).

// What the screen before each level says (my/pres.h, PRES_LEVEL)
const unsigned char * const l_names [] = 		{ "NIVEL 1" };

// Initial screen & position, in tiles
#ifdef TEST_SCR_INI
	// Test builds: build.sh -DTEST_SCR_INI=n -DTEST_INI_X=x -DTEST_INI_Y=y
	const unsigned char l_scr_ini [] = 			{ TEST_SCR_INI };
	const unsigned char l_ini_x [] = 			{ TEST_INI_X };
	const unsigned char l_ini_y [] = 			{ TEST_INI_Y };
#else
	const unsigned char l_scr_ini [] = 			{ 24 };
	const unsigned char l_ini_x [] = 			{ 2 };
	const unsigned char l_ini_y [] = 			{ 4 };
#endif

// Map size, in screens (assets/level0.h: it comes from the Aportador project)
const unsigned char l_map_w [] = 				{ LEVEL0_MAP_W };
const unsigned char l_map_h [] =				{ LEVEL0_MAP_H };

// Scroll sections (build.sh scroll: assets/sections.h, from ../sections.txt)
#ifdef MAP_SCROLL_SECTIONS
	const unsigned char * const l_sec_room [] = { MAP_00_sec_room };
	const unsigned char * const l_sec_info [] = { MAP_00_sec_info };
#endif

// Exit: screen and cell, in tiles (y from 1, like the initial position).
// Only with SCR_END (and without PLAYER_MAX_OBJECTS) in config.h
#ifdef SCR_END
	const unsigned char l_scr_end [] = 			{ 5 };
	const unsigned char l_end_x [] = 			{ 3 };
	const unsigned char l_end_y [] = 			{ 11 };
#endif

// # of objects to finish the level
const unsigned char l_player_max_objects [] =	{ 24 };

// # of killable enemies
const unsigned char l_player_max_enems [] = 	{ KILLABLE_ENEMS_0 };

// Palettes (from smsgfx, assets/gfx_sms.h)
const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg };
const unsigned char * const l_pal_fg [] = 		{ sms_pal_spr };

// Tileset: metatiles and behaviours
const unsigned char * const l_ts_tmaps [] = 	{ ts0_tmaps };
const unsigned char * const l_ts_pals [] = 		{ 0 };
const unsigned char * const l_behs [] = 		{ behs0 };

// Enemy sprites
const unsigned char * const * const l_spr_enems [] = { spr_enems0 };

// Map (in a data bank; screen offsets in assets/maps.h)
const unsigned char l_map_chr_rom_bank [] = 	{ MAP_00_CHRROM };
const unsigned int * const l_map [] = 			{ map_00_scr_offsets };

#ifndef DEACTIVATE_KEYS
	// rawmapchrrom writes no table for a map without locks
	#if MAP_00_N_LOCKS == 0
		#define map_00_locks 0
	#endif
	const unsigned char * const l_locks [] = 	{ map_00_locks };
	const unsigned char l_n_bolts [] = 			{ MAP_00_N_LOCKS / 2 };
#endif

// Enemies and hotspots (in a data bank)
const unsigned char l_enems_chr_rombank [] = 	{ LIB_ENEMS_0_BANK };
const unsigned int l_enems [] = 				{ LIB_ENEMS_0_ADDR };
const unsigned int l_hotspots [] = 				{ LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0 };

// Music
const unsigned char l_music [] = 				{ MUSIC_INGAME };
