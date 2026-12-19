// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Main loop & helpers

// SMS: level start and room entry, in the code bank if there is one
// (engine/banked.h); the game loop stays in the fixed banks.
#include "engine/bank_code.h"

void game_init (void) BANKED {

	win_level = game_over = 0;

	// Assets setup. Selects tileset, map, palettes, etc.
	#include "mainloop/asset_setup.h"

	pal_bg (c_pal_bg);
	pal_spr (c_pal_fg);

	cls ();

	draw_game_frame ();
	//clean_gauge ();

	hotspots_load ();
	#ifndef DEACTIVATE_KEYS		
		// bolts_load
		memfill (lkact, 1, c_max_bolts);
	#endif		

	if (!warp_to_level)	{
		n_pant = SCR_INI;
		px = (4 + (PLAYER_INI_X << 4)) << FIXBITS;
		py = (PLAYER_INI_Y << 4) << FIXBITS;
	}
	player_to_pixels ();
	player_init ();
		
	#ifdef PERSISTENT_ENEMIES
		enems_persistent_load ();
	#endif		

	#ifdef PERSISTENT_DEATHS
		enems_persistent_deaths_load ();
	#endif

	#ifndef DEACTIVATE_OBJECTS
		pobjs = 0;
	#endif

	#ifdef HOTSPOT_TYPE_STAR
		pstars = 0;
	#endif

	#ifndef DEACTIVATE_KEYS	
		pkeys = 0;
	#endif

	#ifdef ENABLE_RESONATORS
		res_on = 0;
		res_disable = 0;
	#endif

	#ifdef ENABLE_USE_ANIM
		if (!warp_to_level) use_ct = 0;
	#endif

	#ifdef ENABLE_NO
		no_ct = 0;
	#endif	

	#ifdef ENABLE_PROPELLERS
		#ifdef PROPELLERS_ON_BY_DEFAULT
			propellers_on = 1;
		#else
			propellers_on = 0;
		#endif
	#endif

	#ifdef ENABLE_SPRINGS
		#ifdef SPRINGS_ON_BY_DEFAULT
			springs_on = 1;
		#else
			springs_on = 0;
		#endif
	#endif

	#ifdef ENABLE_TIMER
		#ifndef TIMER_RESET_ON_ENTER
			timer = TIMER_INITIAL;
			timer_frames = 50;
			timer_zero = 0;
			otimer = 0xff;
		#endif
		#ifdef TIMER_START_ON
			timer_on = 1;
		#else
			timer_on = 0;
		#endif
	#endif

	#if defined (ENABLE_TILE_GET) && defined (PERSISTENT_TILE_GET)
		// Clear tile_got persistence
		#ifdef MAP_SCROLL
			memfill (tg_all, 0, MAP_SIZE * 24);
		#else
		vram_adr (MAP_CLEAR_LIST_ADDRESS);
		vram_fill (0, MAP_SIZE*24);
		#endif
	#endif

	olife = oammo = oobjs = okeys = 0xff;
	okilled = 0xff;

	#include "my/extra_inits.h"

	#if defined (ENABLE_INTERACTIVES) && defined (INTERACTIVES_FROM_CODE)
		#include "my/interactives_setup.h"
	#endif
}

void prepare_scr (void) BANKED {
	#ifdef MAP_SCROLL
		// Scroller: a room of the same section just updates state. The level
		// start, or a room in another section (a screen flip), draws below.
		if (on_pant != 99) {
			if (ROOM_IN_SECTION (n_pant)) { scroll_enter_room (); return; }
			scroll_enems_save ();	// the window's enemies, before they go
		}
	#endif
	if (!ft) {
		fade_out (); 
		ppu_off ();
		#if defined (ENABLE_TILE_GET) && defined (PERSISTENT_TILE_GET) && !defined (MAP_SCROLL)
			// Update tile_got persistence
			#ifdef DIE_AND_REENTER
				// SMS: player_kill left on_pant at 99; the room he died in was not saved
				if (on_pant != 99)
			#endif
			{
			rda = on_pant << 3;
			vram_write (tile_got, MAP_CLEAR_LIST_ADDRESS + (rda << 1) + rda, 24);
			}
		#endif
	} else {
		ft = 0;
		ppu_off ();
	}

	clear_update_list ();

	#ifdef ENABLE_PROPELLERS
		// Clear propellers
		prp_idx = 0;
	#endif

	#ifndef MAP_SCROLL
	#ifdef PERSISTENT_ENEMIES
		// Preserve enems
		enems_persistent_update ();
	#endif

	enems_load ();
	#endif
	hotspots_create ();	

	#ifdef ENABLE_COCOS
		cocos_init ();
	#endif	

	#if defined (ACTIVATE_SCRIPTING) && defined (ENABLE_FIRE_ZONE)
		f_zone_ac = 0;
		fzx1 = fzx2 = fzy1 = fzy2 = 240;
	#endif

	#ifdef ENABLE_SHINES
		shine_active_ct = 0;
		max_shines = 0;
	#endif

	#ifdef ENABLE_TILE_CHAC_CHAC
		chac_chacs_queue_write = chac_chacs_queue_read = 0;
		max_chac_chacs = 0;
	#endif

	#if defined (ENABLE_TILE_GET) && defined (PERSISTENT_TILE_GET) && !defined (MAP_SCROLL)
		// Read tile_got persistence
		rda = n_pant << 3;
		vram_read (tile_got, MAP_CLEAR_LIST_ADDRESS + (rda << 1) + rda, 24);
	#endif

	#ifdef MAP_SCROLL
		scroll_section_start ();	// section, camera, window (rooms + enemies), name table
		scroll_room_lists ();		// propellers, shines of the player's room
	#else
		draw_scr ();
	#endif

	#if defined (ENABLE_BREAKABLE) && defined (BREAKABLE_ANIM)
		do_process_breakable = 0;
		gpit = BREAKABLE_MAX; while (gpit --) brkf [gpit] = 0;
	#endif

	// SMS scroller: the name table is a ring of map rows, there is no fixed
	// text line to clear (this cleared row 26 of the ring: a black band).
	#if defined (LINE_OF_TEXT) && !defined (MAP_SCROLL)
		_x = LINE_OF_TEXT_X; _y = LINE_OF_TEXT;
		pr_str ("                              ");
	#endif

	#if defined (DIE_AND_RESPAWN) && (defined (PLAYER_SWIMS) || defined (PLAYER_TOP_DOWN))
		player_register_safe_spot ();
	#endif

	#ifdef PLAYER_CAN_FIRE
		for (gpit = 0; gpit < MAX_BULLETS; ++ gpit) {
			b_slots [gpit] = gpit; bst [gpit] = 0;
		}
		b_slots_i = MAX_BULLETS;
	#endif

	#ifdef ENABLE_INTERACTIVES
		#ifdef INTERACTIVES_FROM_CODE
			interactives_create ();
		#else
			interactives_index = 0;
		#endif

		interactives_interact_with = 0xff;
	#endif
	
	// Reenable sprites and tiles now we are finished.
	#ifdef CNROM
		bankswitch (l_chr_rom_bank [level]);
	#endif

	ppu_on_all ();

	#ifdef ACTIVATE_SCRIPTING
		#if defined (ENABLE_PUSHED_SCRIPT)
			just_pushed = 0;
		#endif
		#if defined (ENABLE_INTERACTIVES)
			just_interacted = 0;
		#endif
		// Entering any script
		run_script (2 * MAP_SIZE + 1);
		// This room script
		run_script (n_pant << 1);
	#endif

	#include "my/on_entering_screen.h"

	#ifndef MAP_SCROLL
	gpit = 3; while (gpit --) en_spr_id [gpit] = EN_S (gpit);
	#endif

	oam_index = 4;
	prx = px >> FIXBITS; pry = py >> FIXBITS;
	#if defined (PLAYER_PUNCHES) || defined (PLAYER_KICKS)
		phitteract = 0;
	#endif	

	player_move ();
	enems_move ();

	hotspots_paint ();		// SMS: checks hrt itself; the scroller also draws the other room
	
	#ifdef ENABLE_INTERACTIVES	
		interactives_paint ();
	#endif

	#ifdef ENABLE_TIMER
		#ifdef TIMER_RESET_ON_ENTER
			timer = TIMER_INITIAL;
			timer_frames = 50;
			timer_zero = 0;
			otimer = 0xff;
		#endif
	#endif

	oam_hide_rest (oam_index);
	hud_update ();
	ppu_waitnmi ();
	clear_update_list ();
	oam_index = 4;
	fade_in ();
}

#include "engine/bank_fixed.h"

void game_loop (void) {
	#ifdef MULTI_LEVEL
		music_play (l_music [level]);
	#else
		music_play (MUSIC_INGAME);
	#endif

	clear_update_list ();
	set_vram_update (&update_index, update_list);

	on_pant = 99; ft = 1; fade_delay = 1;

	// MAIN LOOP

	pal_bright (0);
	ppu_on_all ();
	
	#ifdef ACTIVATE_SCRIPTING
		#ifdef CLEAR_FLAGS
			msc_clear_flags ();
		#endif
		
		// Entering game script
		run_script (2 * MAP_SIZE);
	#endif

	half_life = frame_counter = real_frame_counter = 0;
	ntsc_frame = level_reset = warp_to_level = 0;
	a_button = b_button = 0;
	oam_index = 4; ticker = 50;
	
	while (1) {

		// Update hud
		// SMS: not after a skipped frame (NTSC speed fix): the sprites of the
		// frame before stay on screen, and the HUD would draw over them.

		#ifdef ACTIVATE_SCRIPTING
			if (n_pant != 0xfe && on_pant != 0xfe) 
		#endif
			if (!frame_skipped) hud_update ();

		// Finish him

		if (pkill) {
			#ifdef KILL_PLAYER_CUSTOM
				#include "my/player_kill_custom.h"
			#else
				// standard way
				player_kill ();	
			#endif
		} 
		if (game_over || level_reset) break;			

		// Flick the screen

		#ifdef KILL_PLAYER_CUSTOM
		if (!pkill) 
		#endif
		{
		#ifdef MAP_SCROLL
			// The game's hook runs here too: it can stop the room change
			// (flick_override) and do its own (e.g. die below the map)
			flick_override = 0;
			#include "my/custom_flickscreen.h"
			if (flick_override == 0) scroll_player_room ();
		#else
		flick_override = 0;
		#include "my/custom_flickscreen.h"
		if (flick_override == 0) {
			flickscreen_do_horizontal ();
			flickscreen_do_vertical ();
		}
		#endif
		}
		
		// Change screen ?

		if (on_pant != n_pant) {
			prepare_scr ();
			on_pant = n_pant;
		}

		// Relocate player if spawned on a broken tile

		#include "mainloop/relocate_player.h"

		// Shake the screen ? 

		#ifdef ENABLE_SHAKER
			#include "mainloop/shaker.h"
		#endif

		// Effects

		#include "my/effects.h"

		// Finish frame and wait for NMI

		update_cycle ();

		// Poll pads

		pad_read ();
		if (ntsc && ntsc_frame == 0) {
			// SMS: the last frame was the one in six the NTSC speed fix skips
			// (below): its presses were never used. Keep them for this one, or
			// a jump pressed then is lost (the NES engine loses it too).
			a_button |= (pad_this_frame & PAD_A);
			b_button |= (pad_this_frame & PAD_B);
		} else {
			a_button = (pad_this_frame & PAD_A);
			b_button = (pad_this_frame & PAD_B);
		}

		// Update actors if not paused...

		++ real_frame_counter;
		++ ntsc_frame; if (ntsc_frame == 6) ntsc_frame = 0;

		frame_skipped = (paused == 0 && ntsc && ntsc_frame == 0);
		if (paused == 0 && (ntsc == 0 || ntsc_frame)) {
			// Count frames		
			if (ticker) -- ticker; else ticker = 50;
			half_life ^= 1;
			++ frame_counter;

			#ifdef MAP_SCROLL
				// Camera first: every sprite of this frame is drawn with the
				// scroll the next vblank sets, so nothing lags the background.
				// (Not on a frame the NTSC speed fix skips: the last frame's
				// sprites stay on screen, so the camera must not move either.)
				scroll_camera ();
			#endif

			// Detect interactions

			#ifdef ENABLE_INTERACTIVES
				#include "mainloop/interactives.h"
			#endif	

			// Update / collide hotspots

			#include "mainloop/hotspots.h"

			// Automatic scripting calls (USE_ANIM & fire zone)

			#ifdef ACTIVATE_SCRIPTING
				#include "mainloop/scripting.h"
			#endif
			
			// Update player

			if (!warp_to_level && !pkill) {
				player_move ();
			}
			#include "my/player_move_custom.h"

			#ifdef MAP_SCROLL
				// A horizontal section: player_move takes the player into the
				// next room at once (scroll_player_hwrap). Enter it now, before
				// anything of his room (hotspot, interactives, shots, the
				// resonator counter) is drawn with the new room's offset.
				if (on_pant != n_pant && ROOM_IN_SECTION (n_pant)) {
					scroll_enter_room (); on_pant = n_pant;
				}
			#endif

			// Timer

			#ifdef ENABLE_TIMER
				#include "mainloop/timer.h"
			#endif

			// Extra checks

			#include "my/extra_checks.h"

			// Win level condition

			#include "mainloop/win_level_condition.h"

			// Update propellers

			#ifdef ENABLE_PROPELLERS
				if (propellers_on) propellers_do ();
			#endif

			// Paint player. SMS: first, and kept out of the sprite rotation
			// (oam_fix), so it always has priority over the rest and never
			// flickers (sprites drawn before it, like a sprite HUD, too).

			oam_index_player = oam_index; 
			if (!warp_to_level)	player_render ();
			oam_fix (oam_index);

			// Update bullets

			#ifdef PLAYER_CAN_FIRE
				bullets_move ();
			#endif

			// Update cocos

			#ifdef ENABLE_COCOS
				cocos_do ();
			#endif

			// Update enemies
		
			enems_move ();

			// Warp to level

			if (warp_to_level) {
				update_cycle (); music_stop (); break;
			}

			// Do resonators

			#ifdef ENABLE_RESONATORS
				#include "mainloop/resonators.h"
			#endif

			// Paint hotspots

			hotspots_paint ();		// SMS: checks hrt itself; the scroller also draws the other room

			// Paint interactives

			#ifdef ENABLE_INTERACTIVES
				interactives_paint ();
			#endif

			// Do breakable tiles

			#if defined (ENABLE_BREAKABLE) && defined (BREAKABLE_ANIM)
				if (do_process_breakable) breakable_do_anim ();
			#endif

			// Update shines

			#ifdef ENABLE_SHINES
				shines_do ();
			#endif

			// Update no

			#ifdef ENABLE_NO
				#include "mainloop/no.h"
			#endif

			// Update chac-chacs

			#ifdef ENABLE_TILE_CHAC_CHAC
				chac_chacs_do ();
			#endif

			#include "my/extra_routines.h"
		}

		// Cheat to skip level

		#ifdef ENABLE_CHEAT
			#include "mainloop/cheat.h"
		#endif

		// Pause

		#include "mainloop/pause.h"
	}

	fade_delay = 4;
	music_stop ();
	fade_out ();
	set_vram_update (0, 0);	// SMS: a null length pointer stops the updates
	ppu_off ();
	oam_clear ();
}
