
// Sgt. Helmet - Edicion Definitiva: 8 levels over 3 maps (A=0, B=1, C=2)
// and 5 enemy/hotspot sets, as in the CPC version (my/levelset.h there).
// Start positions are the CPC ones moved by the map expansion
// (y + 1; x + 1 when x >= the inserted column, 12 in every room).
//
//  #  name            map  enems  start      life  palette
//  0  FIRST BOOT!      C    4     23,14,8     5    day
//  1  GET'EM SAFE      C    4     17,13,8     5    dusk
//  2  EVIL COMPUTER    A    0     23,13,8    10    day
//  3  NIGHT MISSION    B    1     23,13,8    10    night
//  4  PEACE MAKER      C    4     11,13,8     5    night 2
//  5  GHOST ARMY!      A    2     23,13,8    10    dusk
//  6  GHOST NIGHT      B    3     23,13,8    10    night 2
//  7  BIKE RENEWAL!    C    4      5,13,8     5    dusk

// Initial screen & position, per level

const unsigned char l_scr_ini [] = 				{ 23, 17, 23, 23, 11, 23, 23, 5 };
const unsigned char l_ini_x [] = 				{ 14, 13, 13, 13, 13, 13, 13, 13 };
const unsigned char l_ini_y [] = 				{ LVL_INI_Y, LVL_INI_Y, LVL_INI_Y, LVL_INI_Y, LVL_INI_Y, LVL_INI_Y, LVL_INI_Y, LVL_INI_Y };
const unsigned char l_map_w [] = 				{ 1, 1, 1, 1, 1, 1, 1, 1 };
const unsigned char l_map_h [] =				{ 24, 24, 24, 24, 24, 24, 24, 24 };

// Life (max & initial), per level

const unsigned char l_max_life [] = 			{ 5, 5, 10, 10, 5, 10, 10, 5 };

// Mission type: 1 = classic (5 bombs in the computer, room 0, then back to base)

const unsigned char l_is_classic [] = 			{ 0, 0, 1, 1, 0, 1, 1, 0 };

// # of objects. (Comment if N/A)

const unsigned char l_player_max_objects [] =	{ 
	MAX_HOTSPOTS_TYPE_1_4, MAX_HOTSPOTS_TYPE_1_4, MAX_HOTSPOTS_TYPE_1_0, MAX_HOTSPOTS_TYPE_1_1,
	MAX_HOTSPOTS_TYPE_1_4, MAX_HOTSPOTS_TYPE_1_2, MAX_HOTSPOTS_TYPE_1_3, MAX_HOTSPOTS_TYPE_1_4
};

// # of killable enemies 

const unsigned char l_player_max_enems [] = 	{ 0, 0, 0, 0, 0, 0, 0, 0 };

// Palettes (background, sprites): day, dusk, night, night 2

const unsigned char * const l_pal_bg [] = 		{ 
	sms_pal_bg, sms_pal_bg_dusk, sms_pal_bg, sms_pal_bg_night,
	sms_pal_bg_night2, sms_pal_bg_dusk, sms_pal_bg_night2, sms_pal_bg_dusk
};
const unsigned char * const l_pal_fg [] = 		{ 
	sms_pal_spr, sms_pal_spr_dusk, sms_pal_spr, sms_pal_spr_night,
	sms_pal_spr_night2, sms_pal_spr_dusk, sms_pal_spr_night2, sms_pal_spr_dusk
};

// Metatiles

const unsigned char * const l_ts_tmaps [] = 	{ ts0_tmaps, ts0_tmaps, ts0_tmaps, ts0_tmaps, ts0_tmaps, ts0_tmaps, ts0_tmaps, ts0_tmaps };
const unsigned char * const l_ts_pals [] = 		{ ts0_pals, ts0_pals, ts0_pals, ts0_pals, ts0_pals, ts0_pals, ts0_pals, ts0_pals };
const unsigned char * const l_behs [] = 		{ behs0, behs0, behs0, behs0, behs0, behs0, behs0, behs0 };

// Enemy spriteset

const unsigned char * const * const l_spr_enems [] =
												{ spr_enems0, spr_enems0, spr_enems0, spr_enems0, spr_enems0, spr_enems0, spr_enems0, spr_enems0 };

// Map data

#ifdef MAP_FORMAT_PACKED
	const unsigned char * const l_map [] =		{ map_0, map_1 };
#endif
#if defined (MAP_FORMAT_RLE16) || defined (MAP_FORMAT_RLE53) || defined (MAP_FORMAT_RLE44)
	const unsigned char * const * const l_map [] =	
												{ map_2, map_2, map_0, map_1, map_2, map_0, map_1, map_2 };
#endif
#if defined (MAP_FORMAT_RLE53_CHRROM) || defined (MAP_FORMAT_RLE44_CHRROM) || defined (MAP_FORMAT_RAW_CHRROM)
	// SMS: maps in data banks (agnes_lib), screen offsets in assets/maps.h
	const unsigned char l_map_chr_rom_bank [] = { 
		MAP_02_CHRROM, MAP_02_CHRROM, MAP_00_CHRROM, MAP_01_CHRROM, MAP_02_CHRROM, MAP_00_CHRROM, MAP_01_CHRROM, MAP_02_CHRROM
	};
	const unsigned int * const l_map [] = { 
		map_02_scr_offsets, map_02_scr_offsets, map_00_scr_offsets, map_01_scr_offsets,
		map_02_scr_offsets, map_00_scr_offsets, map_01_scr_offsets, map_02_scr_offsets
	};
#endif

#ifdef MAP_WITH_DECORATIONS
	#if defined (MAP_FORMAT_PACKED) || defined (MAP_FORMAT_RLE16) 
		const unsigned char * const * const l_decos [] =
												{ map_0_decos, map_1_decos };
	#else
		// 0 = no decos in this level's map, 1 = decos.
		const unsigned char l_decos [] = 		{ 1, 1 };												
	#endif
#endif

#ifndef DEACTIVATE_KEYS
	const unsigned char * const l_locks [] = 	{ map_02_locks, map_02_locks, map_00_locks, map_01_locks, map_02_locks, map_00_locks, map_01_locks, map_02_locks };
	#define N_BOLTS_0 (MAP_00_N_LOCKS / 2)
#define N_BOLTS_1 (MAP_01_N_LOCKS / 2)
#define N_BOLTS_2 (MAP_02_N_LOCKS / 2)
const unsigned char l_n_bolts [] = 			{ N_BOLTS_2, N_BOLTS_2, N_BOLTS_0, N_BOLTS_1, N_BOLTS_2, N_BOLTS_0, N_BOLTS_1, N_BOLTS_2 };
#endif

// Objects

#ifdef ENEMS_IN_CHRROM
	// SMS: enemies + hotspots in data banks (agnes_lib, data/enemsN.bin)
	const unsigned char l_enems_chr_rombank [] = { 
		LIB_ENEMS_4_BANK, LIB_ENEMS_4_BANK, LIB_ENEMS_0_BANK, LIB_ENEMS_1_BANK,
		LIB_ENEMS_4_BANK, LIB_ENEMS_2_BANK, LIB_ENEMS_3_BANK, LIB_ENEMS_4_BANK
	};
	const unsigned int l_enems [] = { 
		LIB_ENEMS_4_ADDR, LIB_ENEMS_4_ADDR, LIB_ENEMS_0_ADDR, LIB_ENEMS_1_ADDR,
		LIB_ENEMS_4_ADDR, LIB_ENEMS_2_ADDR, LIB_ENEMS_3_ADDR, LIB_ENEMS_4_ADDR
	};
	const unsigned int l_hotspots [] = { 
		LIB_ENEMS_4_ADDR + HOTSPOTS_OFFSET_4, LIB_ENEMS_4_ADDR + HOTSPOTS_OFFSET_4,
		LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0, LIB_ENEMS_1_ADDR + HOTSPOTS_OFFSET_1,
		LIB_ENEMS_4_ADDR + HOTSPOTS_OFFSET_4, LIB_ENEMS_2_ADDR + HOTSPOTS_OFFSET_2,
		LIB_ENEMS_3_ADDR + HOTSPOTS_OFFSET_3, LIB_ENEMS_4_ADDR + HOTSPOTS_OFFSET_4
	};
#else
const unsigned char * const l_enems [] = 		{ enems_4, enems_4, enems_0, enems_1, enems_4, enems_2, enems_3, enems_4 };
const unsigned char * const l_hotspots [] = 	{ hotspots_4, hotspots_4, hotspots_0, hotspots_1, hotspots_4, hotspots_2, hotspots_3, hotspots_4 };
#endif

// CHR-ROM bank, for CNROM

#ifdef CNROM
	const unsigned char l_chr_rom_bank [] = 	{ 0, 1 };
#endif

// Interactives

#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
	const unsigned char * const l_interactives [] = 
												{ interactives0, interactives1 };
#endif

// Music track

// In-game A / B alternate. B arrives with the WYZ conversion (plan step 8).
const unsigned char l_music [] = 				{ MUSIC_INGAME, MUSIC_INGAME_B, MUSIC_INGAME, MUSIC_INGAME_B, MUSIC_INGAME, MUSIC_INGAME_B, MUSIC_INGAME, MUSIC_INGAME_B };
