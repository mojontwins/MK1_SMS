// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// general.h
// General functions, vars & buffers

// SMS: cm_two_points, cm_three_points, collide_in, collide, add_sign and
// saturate are in Z80 in sms_runtime/general_sms.asm (same contracts).


#ifdef ACTIVATE_SCRIPTING
void run_fire_script (void) {
	fire_script_success = 0;
	run_script (2 * MAP_SIZE + 2);
	run_script ((n_pant << 1) + 1);
	#ifdef ENABLE_PUSHED_SCRIPT
		just_pushed = 0;
	#endif
	#ifdef ENABLE_INTERACTIVES
		just_interacted = 0;
	#endif
}
#endif


void pad_read (void) {
	// Thanks for this, Nicole & nesdev!
	// https://forums.nesdev.com/viewtopic.php?p=179315#p179315
	pad_this_frame = pad0;
	pad0 = pad_poll (0);			// Read pads here.
	pad_this_frame = (pad_this_frame ^ pad0) & pad0;
}

#if defined (ENABLE_HOMING_FANTY) || defined (ENABLE_COCOS)
	// Lame but fast and tiny
	// Before the call: copy fanty's coordinates into rdx, rdy
	unsigned char distance (void) {
		rda = DELTA (prx, rdx); // dx
		rdb = DELTA (pry, rdy); // dy
		rdc = MIN (rda, rdb);
		return (rda + rdb - (rdc >> 1) - (rdc >> 2) + (rdc >> 4));
	}
#endif

#ifndef PLAYER_TOP_DOWN
	void jump_start (void) {
		pj = 1; pctj = 0; 
		#ifdef ENABLE_TRAMPOLINES
		if (ptrampoline) {
			sfx_play (SFX_TRAMPOLINE, 0);
			#ifdef PLAYER_JUMP_TYPE_MK2
				pvy = -PLAYER_VY_MK2_JUMP_INITIAL_TRAMPOLINE;
			#else
				pvy = -PLAYER_VY_JUMP_INITIAL_TRAMPOLINE;
			#endif
		} else
		#endif
		{
			sfx_play (SFX_JUMP, 0);
			#ifdef PLAYER_JUMP_TYPE_MK2
				pvy = -PLAYER_VY_MK2_JUMP_INITIAL;
			#else
				pvy = -PLAYER_VY_JUMP_INITIAL;
			#endif
		}
	}
#endif

void update_cycle (void) {
	// SMS: after a frame the NTSC speed fix skipped (mainloop.h), only the
	// HUD was drawn: keep showing the last frame's sprites instead of hiding
	// them (the SMS shows the sprites in use, oam_hide_rest says how many).
	if (frame_skipped) frame_skipped = 0; else
	oam_hide_rest (oam_index);
	ppu_waitnmi ();
	clear_update_list ();
	oam_index = 4;
	#ifdef MAP_SCROLL
		hal_spr_dx = 0;		// world objects set it (scr_y); the HUD is drawn first
	#endif
}
