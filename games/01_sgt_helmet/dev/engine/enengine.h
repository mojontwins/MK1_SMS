#ifdef ENEMS_NEED_FP
	#asm
		defc ENEMS_NEED_FP_ASM = 1
	#endasm
#else
	#asm
		defc ENEMS_NEED_FP_ASM = 0
	#endasm
#endif

// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// enengine.h
// Enemies Engine & stuff

#ifdef ENABLE_CHAC_CHAC
	void enems_draw_chac_chac (unsigned char a1, unsigned char a2, unsigned char a3) {
		_x = en_x [gpit]; _y = en_y [gpit]    ; _t = a1; map_set ();
		_x = en_x [gpit]; _y = en_y [gpit] + 1; _t = a2; map_set ();
		_x = en_x [gpit]; _y = en_y [gpit] + 2; _t = a3; map_set ();
	}
#endif

#ifdef PERSISTENT_ENEMIES
	void enems_persistent_load (void) {
		#ifdef ENEMS_IN_CHRROM
			bankswitch (l_enems_chr_rombank [level]);
			CHR_SEEK (c_enems);
			CHR_SKIP_DUMMY ();	// Dummy read (NES only).			

			for (gpjt = 0; gpjt < 3 * MAP_SIZE; ++ gpjt) {
				// Skip t
				rdt = CHR_READ;

				// YX1
				rda = CHR_READ;
				ep_y [gpjt] = rda & 0xf0;
				ep_x [gpjt] = rda << 4;

				// YX2
				rda = CHR_READ;
				rdc = rda & 0xf0;
				rdb = rda << 4;

				// P, here used for speed
				rda = CHR_READ;
				rda &= 0x0f;
				if (rda > 1) rda >>= 1;	// Store converted!
				ep_mx [gpjt] = ADD_SIGN2 (rdb, ep_x [gpjt], rda);
				ep_my [gpjt] = ADD_SIGN2 (rdc, ep_y [gpjt], rda);
			}
		#else		
			gp_gen = (unsigned char *) (c_enems);
			for (gpjt = 0; gpjt < 3 * MAP_SIZE; ++ gpjt) {
				// Skip t
				// rdt = *gp_gen ++; 
				SET_FROM_PTR (rdt, gp_gen); ++ gp_gen;

				// YX1
				//rda = *gp_gen ++;
				SET_FROM_PTR (rda, gp_gen); ++ gp_gen;
				ep_y [gpjt] = rda & 0xf0;
				ep_x [gpjt] = rda << 4;

				// YX2
				//rda = *gp_gen ++;
				SET_FROM_PTR (rda, gp_gen); ++ gp_gen;
				rdc = rda & 0xf0;
				rdb = rda << 4;

				// P, here used for speed
				//rda = (*gp_gen ++) & 0x0f;
				SET_FROM_PTR (rda, gp_gen); ++ gp_gen; rda &= 0x0f;
				if (rda > 1) rda >>= 1;	// Store converted!
				ep_mx [gpjt] = ADD_SIGN2 (rdb, ep_x [gpjt], rda);
				ep_my [gpjt] = ADD_SIGN2 (rdc, ep_y [gpjt], rda);		
			}
		#endif
	}

	void enems_persistent_update (void) {
		if (on_pant != 99) {
			gpjt = on_pant + on_pant + on_pant;
			for (gpit = 0; gpit < 3; ++ gpit) {
				ep_x [gpjt] = en_x [gpit];
				ep_y [gpjt] = en_y [gpit];
				ep_mx [gpjt] = en_mx [gpit];
				ep_my [gpjt] = en_my [gpit];

				++ gpjt;	
			}	
		}
	}
#endif

#ifdef PERSISTENT_DEATHS
	void enems_persistent_deaths_load (void) {
		memfill (ep_dead, 0, MAP_SIZE * 3);
	}
#endif

// SMS: the per-enemy copies between the slot arrays and the _en_* working
// variables, in asm (from C they cost ~1300 cycles each way per enemy; this
// is ~500). gpit = slot. IX points at en_t [gpit]; the other slot arrays
// are found at a fixed distance from it, because ram/bss.h declares en_t ...
// en_state one after the other and enf_x ... enf_vy one after the other.
// Keep those declarations together. en_ct is elsewhere (ram/zp.h).
void enems_update_unsigned_char_arrays (void) {
#asm
		push	ix
		ld	a, (_gpit)
		ld	e, a
		ld	d, 0
		ld	ix, _en_t
		add	ix, de
		ld	a, (__en_t)
		ld	(ix + 0), a
		ld	a, (__en_s)
		ld	(ix + _en_s - _en_t), a
		ld	a, (__en_x)
		ld	(ix + _en_x - _en_t), a
		ld	a, (__en_y)
		ld	(ix + _en_y - _en_t), a
		ld	a, (__en_x1)
		ld	(ix + _en_x1 - _en_t), a
		ld	a, (__en_y1)
		ld	(ix + _en_y1 - _en_t), a
		ld	a, (__en_x2)
		ld	(ix + _en_x2 - _en_t), a
		ld	a, (__en_y2)
		ld	(ix + _en_y2 - _en_t), a
		ld	a, (__en_mx)
		ld	(ix + _en_mx - _en_t), a
		ld	a, (__en_my)
		ld	(ix + _en_my - _en_t), a
		ld	hl, _en_ct			; en_ct is not next to the others
		add	hl, de
		ld	a, (__en_ct)
		ld	(hl), a
		ld	a, (__en_facing)
		ld	(ix + _en_facing - _en_t), a
		ld	a, (__en_state)
		ld	(ix + _en_state - _en_t), a
	IF ENEMS_NEED_FP_ASM
		add	ix, de			; the enf_ arrays are ints: ix = &enf_x [gpit]
		ld	bc, _enf_x - _en_t
		add	ix, bc
		ld	hl, (__enf_x)
		ld	(ix + 0), l
		ld	(ix + 0 + 1), h
		ld	hl, (__enf_y)
		ld	(ix + _enf_y - _enf_x), l
		ld	(ix + _enf_y - _enf_x + 1), h
		ld	hl, (__enf_vx)
		ld	(ix + _enf_vx - _enf_x), l
		ld	(ix + _enf_vx - _enf_x + 1), h
		ld	hl, (__enf_vy)
		ld	(ix + _enf_vy - _enf_x), l
		ld	(ix + _enf_vy - _enf_x + 1), h
	ENDIF
		pop	ix
#endasm
}

void enems_load_vars (void) {
#asm
		push	ix
		ld	a, (_gpit)
		ld	e, a
		ld	d, 0
		ld	ix, _en_t
		add	ix, de
		ld	a, (ix + 0)
		ld	(__en_t), a
		ld	a, (ix + _en_s - _en_t)
		ld	(__en_s), a
		ld	a, (ix + _en_x - _en_t)
		ld	(__en_x), a
		ld	a, (ix + _en_y - _en_t)
		ld	(__en_y), a
		ld	a, (ix + _en_x1 - _en_t)
		ld	(__en_x1), a
		ld	a, (ix + _en_y1 - _en_t)
		ld	(__en_y1), a
		ld	a, (ix + _en_x2 - _en_t)
		ld	(__en_x2), a
		ld	a, (ix + _en_y2 - _en_t)
		ld	(__en_y2), a
		ld	a, (ix + _en_mx - _en_t)
		ld	(__en_mx), a
		ld	a, (ix + _en_my - _en_t)
		ld	(__en_my), a
		ld	hl, _en_ct			; en_ct is not next to the others
		add	hl, de
		ld	a, (hl)
		ld	(__en_ct), a
		ld	a, (ix + _en_facing - _en_t)
		ld	(__en_facing), a
		ld	a, (ix + _en_state - _en_t)
		ld	(__en_state), a
	IF ENEMS_NEED_FP_ASM
		add	ix, de			; the enf_ arrays are ints: ix = &enf_x [gpit]
		ld	bc, _enf_x - _en_t
		add	ix, bc
		ld	l, (ix + 0)
		ld	h, (ix + 0 + 1)
		ld	(__enf_x), hl
		ld	l, (ix + _enf_y - _enf_x)
		ld	h, (ix + _enf_y - _enf_x + 1)
		ld	(__enf_y), hl
		ld	l, (ix + _enf_vx - _enf_x)
		ld	h, (ix + _enf_vx - _enf_x + 1)
		ld	(__enf_vx), hl
		ld	l, (ix + _enf_vy - _enf_x)
		ld	h, (ix + _enf_vy - _enf_x + 1)
		ld	(__enf_vy), hl
	ENDIF
		pop	ix
#endasm
}

void enems_facing (void) {
	_en_facing = rda << 2;
}

void enems_init_fp (void) {
	_enf_x = _en_x << 6;
	_enf_y = _en_y << 6;
}

void enems_boioiong_init (void) {
	enems_init_fp ();
	_enf_vy = 0; 
	_enf_vx = ADD_SIGN2 (_en_x2, _en_x1, rdm << FIXBITS);
	#ifdef BOIOIONG_ACTIVE_BY_DEFAULT
		_en_ct = BOIOIONG_INITIAL_TIMER;
	#else
		_en_ct = 0;
	#endif
}

void enems_load (void) {

	#ifdef ENEMS_IN_CHRROM
		bankswitch (l_enems_chr_rombank [level]);
		CHR_SEEK (c_enems + (n_pant << 2) + (n_pant << 3));	
		CHR_SKIP_DUMMY ();	// Dummy read (NES only).
	#else
		gp_gen = (unsigned char *) (c_enems + (n_pant << 2) + (n_pant << 3));
	#endif

	#if defined (PERSISTENT_DEATHS) || defined (PERSISTENT_ENEMIES)
		en_offs = rdc = (n_pant << 1) + n_pant;
	#endif

	// SMS scroller: the room's 3 enemies go to slots en_base .. en_base + 2
	for (gpit = en_base; gpit < en_base + 3; ++ gpit) {
		
		#ifdef PERSISTENT_DEATHS	
			// Fast hack. If enemy is dead, change for type 0 and skip data.
			if (ep_dead [rdc]) {
				_en_t = 0;
				#ifdef ENEMS_IN_CHRROM
					rda = CHR_READ;
					rda = CHR_READ;
					rda = CHR_READ;
					rda = CHR_READ;
				#else
					gp_gen += 4;
				#endif
			} else 
		#endif
		{
			#ifdef ENEMS_IN_CHRROM
				// First get T, then do whatever I need
				_en_t = CHR_READ;

				// General...
				_en_state = 0;

				// YX1
				rda = CHR_READ;
				_en_y1 = rda & 0xf0;
				_en_x1 = rda << 4;

				// YX2
				rda = CHR_READ;
				_en_y2 = rda & 0xf0;
				_en_x2 = rda << 4;
			
				// P, here used for speed
				rda = CHR_READ;
			#else
				// First get T, then do whatever I need
				// _en_t = *gp_gen ++;
				SET_FROM_PTR (_en_t, gp_gen); gp_gen ++;

				// General...
				_en_state = 0;

				// YX1
				// rda = *gp_gen ++;
				SET_FROM_PTR (rda, gp_gen); gp_gen ++;
				_en_y1 = rda & 0xf0;
				_en_x1 = rda << 4;

				// YX2
				// rda = *gp_gen ++;
				SET_FROM_PTR (rda, gp_gen); gp_gen ++;
				_en_y2 = rda & 0xf0;
				_en_x2 = rda << 4;
			
				// P, here used for speed
				// rda = *gp_gen ++;
				SET_FROM_PTR (rda, gp_gen); gp_gen ++;
			#endif

			// clean nibbles
			rdd = rda & 0xf0; 	// Used for respawn speed!
			rdm = rda & 0x0f; 	// Actual speed.

			#ifdef PERSISTENT_ENEMIES
				// Copy position & direction from ep_*
				_en_x = ep_x [rdc];
				_en_y = ep_y [rdc];
			#else
				// Initialize position & direction from ROM
				_en_x = _en_x1;
				_en_y = _en_y1;
			#endif

			switch (_en_t & 0x3f) {
				case 1:
				case 2:
				case 3:
				case 4:
					// Linear enems.
					
					_en_ct = 0;			
					_en_s = (_en_t - 1) << 3;

					#ifdef ENABLE_PUNCHIES
						if (_en_t & 0x40) _en_s += PUNCHIES_BASE_SPRID;
					#endif					
					#ifdef ENABLE_SHOOTIES
						if (_en_t & 0x80) _en_s += SHOOTIES_BASE_SPRID;
					#endif

					#ifdef PERSISTENT_ENEMIES
						_en_mx = ep_mx [rdc];
						_en_my = ep_my [rdc];
					#else
						_en_mx = ADD_SIGN2 (_en_x2, _en_x1, rdm);
						_en_my = ADD_SIGN2 (_en_y2, _en_y1, rdm);
					#endif

					// HL conversion		

					if (rdm == 1) {
						en_status [gpit] = 1; 
					} else {
						en_status [gpit] = 0;
						#ifndef PERSISTENT_ENEMIES
							_en_mx >>= 1;
							_en_my >>= 1;
						#endif
					}

					// Fix limits so 1 < 2 always.
					if (_en_x1 > _en_x2) { rda = _en_x1; _en_x1 = _en_x2; _en_x2 = rda; }
					if (_en_y1 > _en_y2) { rda = _en_y1; _en_y1 = _en_y2; _en_y2 = rda; }

					#ifdef ENEMS_CAN_RESPAWN
						en_respawn [gpit] = rdd;
						en_resx [gpit] = _en_x;
						en_resy [gpit] = _en_y;
						en_resmx [gpit] = _en_mx;
						en_resmy [gpit] = _en_my;
					#endif

					break;

				#ifdef ENABLE_STEADY_SHOOTERS
					case 5:
						// _en_my = direction (LEFT UP RIGHT DOWN)
						if (_en_x2 > _en_x1) _en_my = 2;
						else if (_en_x2 < _en_x1) _en_my = 0;
						else if (_en_y2 > _en_y1) _en_my = 3;
						else _en_my = 1;
						_en_s = STEADY_SHOOTERS_BASE_SPRID + _en_my;

						// _en_mx = frequency from the attr
						_en_ct = _en_mx = rda;
						break;
				#endif

				#if defined (ENABLE_FANTY) || defined (ENABLE_HOMING_FANTY) || defined (ENABLE_TIMED_FANTY)
					case 6:
						// Fantys
						enems_init_fp ();
						_enf_vx = _enf_vy = 0;
						#ifdef ENABLE_TIMED_FANTY
							_en_ct = FANTY_BASE_TIMER;
						#endif

						_en_s = FANTY_BASE_SPRID;
						break;
				#endif

				#ifdef ENABLE_PURSUERS
					case 7:
						// Pursuers
						_en_ct = DEATH_COUNT_EXPRESSION;	
						#ifdef ENABLE_GENERATORS
							en_generator_life [gpit] = GENERATOR_LIFE_GAUGE;
							gen_was_hit [gpit] = 0;
						#endif	
						_en_x2 = rdm;     // != 0 means "spawned enemy fires"
						_en_y2 = rdd|0xf; // Frequency
						_en_s = ((TYPE_7_FIXED_SPRITE - 1) << 3);
						break;
				#endif	

				#ifdef ENABLE_SAW
					case 8:
						// Saws
						#ifdef PERSISTENT_ENEMIES
							// Initialize position from ROM
							_en_x = _en_x1;
							_en_y = _en_y1;							
						#endif
						_en_mx = ADD_SIGN2 (_en_x2, _en_x1, rdm);
						_en_my = ADD_SIGN2 (_en_y2, _en_y1, rdm);

						// emerging sense
						rda = ABS (_en_mx); if (!rda) rda = ABS (_en_my);
						-- rda;

						// Sense
						rdb = (_en_x1 != _en_x2) ? 
							SGNC (_en_x2, _en_x1, SAW_V_DISPL) :
							SGNC (_en_y2, _en_y1, SAW_V_DISPL);

						// Store:
						_en_my = rda; // EMERGING SENSE
						_en_mx = rdb; // MOVING SENSE

						_en_state = 1;
						_en_ct = SAW_EMERGING_STEPS;

						break;
				#endif		

				#ifdef ENABLE_PEZONS
					case 9:
						// Pezones

						// Initialize
						_en_my = PEZON_WAIT + (rda << 3);	// Speed in colocador defines idle time! (x8)
						_en_mx = _en_my;

						_en_s = PEZONS_BASE_SPRID;
						break;
				#endif

				#ifdef ENABLE_CHAC_CHAC
					case 10:
						// Cuchillas Chac Chac

						_en_my = (rda << 4);	// IDLE_1
						_en_x = _en_x1 >> 4;
						_en_y = (_en_y1 >> 4) - 1;
						_en_mx = _en_my;

						break;
				#endif

				#ifdef ENABLE_MONOCOCOS
					case 11:
						// Monococos
						_en_state = 0; _en_ct = MONOCOCO_BASE_TIME_HIDDEN - (rand8 () & 0x15);
						_en_s = MONOCOCO_BASE_SPRID;
						break;
				#endif

				#ifdef ENABLE_CATACROCKS
					case 12:
						// Catacrocks
						enems_init_fp ();
						_en_state = 0;
						CATACROCK_WAIT = _en_ct = rdm << 5;
						break;
				#endif

				#ifdef ENABLE_BOIOIONG
					case 13:
						// Boioiongs
						#ifdef PERSISTENT_ENEMIES
							// Initialize position from ROM
							_en_x = _en_x1;
							_en_y = _en_y1;							
						#endif
						enems_boioiong_init ();
						_en_mx = rdm; // Store
						_en_s = BOIOIONG_BASE_SPRID;
						break;
				#endif

				#ifdef ENABLE_COMPILED_ENEMS
					case 20:
						#ifdef PERSISTENT_ENEMIES
							// Initialize position from ROM
							_en_x = _en_x1;
							_en_y = _en_y1;							
						#endif
						_en_ct = 0;
						en_rawv [gpit] = _en_s = COMPILED_ENEMS_BASE_SPRID;
						en_behptr [gpit] = en_behptrs [rda];
						_en_x1 = 1; 	// Repurpose for speed
						break;
				#endif

				#ifdef ENABLE_SIMPLE_WARPERS
					case 0x3f:
						_en_mx = rda;
						break;
				#endif				
			}

			#ifdef NEEDS_LIFE_GAUGE_LOGIC
				#if (defined (ENABLE_FANTY) || defined (ENABLE_HOMING_FANTY)) && defined (FANTY_LIFE_GAUGE)
					en_life [gpit] = _en_t == 6 ? FANTY_LIFE_GAUGE : ENEMS_LIFE_GAUGE;
				#else
					en_life [gpit] = ENEMS_LIFE_GAUGE;
				#endif
			#endif
			
			en_cttouched [gpit] = 0;
			en_flags [gpit] = 0;

			#ifdef ENEMS_INVINCIBILITY
				en_invincible [gpit] = 0;
			#endif
		}
		#if defined (PERSISTENT_DEATHS) || defined (PERSISTENT_ENEMIES)
			++ rdc;
		#endif

		enems_update_unsigned_char_arrays ();
	}
}

#ifdef ENEMS_MAY_DIE
	void enems_kill () {
		en_flags [gpit] |= EN_STATE_DEAD;
		#ifdef ENEMS_CAN_RESPAWN
			if (en_respawn [gpit]) _en_ct = en_respawn [gpit];
		#endif

		#if defined (PERSISTENT_DEATHS) && !defined (PERSISTENT_DEATHS_CUSTOM)
			ep_dead [en_offs + gpit] = 1;
		#endif

		// SMS: custom hook (my/on_enems_killed.h). _en_t is the type.
		#include "my/on_enems_killed.h"

		#ifdef ACTIVATE_SCRIPTING
			run_script (2 * MAP_SIZE + 5);
		#endif

		#if defined (ENABLE_STEADY_SHOOTERS) && !(defined (STEADY_SHOOTER_KILLABLE) && defined (STEADY_SHOOTER_COUNT))
			if (_en_t != 5)
		#endif
		{
			++ pkilled;
			#ifdef COUNT_KILLED_IN_FLAG
				++ flags [COUNT_KILLED_IN_FLAG];
			#endif
		}
	}

	void enems_hit (void) {
		_en_facing = ((_en_x < prx) ? 0 : 4);
		en_cttouched [gpit] = ENEMS_TOUCHED_FRAMES;
		#ifdef NEEDS_LIFE_GAUGE_LOGIC
			-- en_life [gpit]; 
			if (en_life [gpit] == 0) 
		#endif
		{
			#ifdef ENABLE_PURSUERS
				if (_en_t == 7) {
					_en_state = 0;
					_en_ct = DEATH_COUNT_EXPRESSION;
					#ifdef NEEDS_LIFE_GAUGE_LOGIC
						en_life [gpit] = ENEMS_LIFE_GAUGE;	
					#endif
				} else 
			#endif
			{
				enems_kill ();
			}
		}
	}
#endif

// SMS: the rare paths of enems_move, as functions. Both versions of
// enems_move (the C one below and the Z80 one in enems_move_asm.h) call
// them, so their code is written once. They work on gpit and the _en_*
// working copies, as the inline code did.

// Every live enemy, before it moves: the game's hook.
void enems_custom (void) {
	#include "my/enems_custom.h"
}

#ifdef ENEMS_MAY_DIE
	// The enemy was hit en_cttouched frames ago: explosion / flicker, recoil.
	void enems_touched (void) {
		-- en_cttouched [gpit];
		#ifdef ENEMS_FLICKER
			if (
				half_life
				#ifdef ENEMS_FLICKER_ONLY_ON_DYING
				|| !en_flags [gpit]
				#endif
			) {
				#ifdef ENEMS_ENABLE_DYING_FRAME
					rda = _en_s + _en_facing + 3;
					if (spr_enems [rda]) en_spr = rda; 
					else
				#endif
				en_spr = en_spr_id [gpit];	
			} 
		#else
			rda = frame_counter & 0xf;
			rdy = scr_y (_en_y + jitter [15 - rda]);
			if (scr_vis) oam_index = oam_meta_spr (
				_en_x + jitter [rda],
				rdy, 
				oam_index, 
				spr_enems [ENEMS_EXPLODING_CELL]
			);
			#ifndef ENEMS_EXPLODING_CELLS_HIDES
				if (en_life [gpit]) en_spr = en_spr_id [gpit];
			#endif
		#endif

		#ifdef ENEMS_TREMBLE
			en_spr_x_mod = half_life;
		#endif

		#ifdef ENEMS_RECOIL_ON_HIT
			#include "engine/enemmods/enems_recoiling.h"
		#endif

		#ifdef ENEMS_INVINCIBILITY
			if (en_cttouched [gpit] == 0 && en_life [gpit])
				en_invincible [gpit] = ENEMS_INVINCIBILITY;
		#endif
	}
#endif

// The player touches the current enemy (collide () was true).
void enems_player_collision (void) {
	// en_sg_1 => kill enemy
	#ifdef ENEMIES_SUFFER_ON_PLAYER_COLLISION
		en_sg_1 = 1;
	#else
		en_sg_1 = 0;
	#endif

	// en_sg_2 => kill player.
	en_sg_2 = (pflickering == 0);

	#ifdef ENABLE_RESONATORS
		// If resonators are on and not a saw, don't kill player
		if (
			res_on == 1
			#ifdef ENABLE_SAW
			&& _en_t != 8
			#endif
		) en_sg_2 = 0;
	#endif

	#ifdef PLAYER_SPINS
		// If spinning and not a saw or a steady shooter 
		// kill enemy, don't kill player
		if (pspin
			#ifndef STEADY_SHOOTER_KILLABLE
				&& _en_t != 5
			#endif	
			#ifdef ENABLE_SAW
				&& _en_t != 8
			#endif
		) {
			en_sg_1 = 1;
			en_sg_2 = 0;
			pvy = -pvy;
			sfx_play (SFX_STEPON, 1);
		}
	#endif				

	#ifdef ENEMS_INVINCIBILITY
		if (en_invincible [gpit]) en_sg_1 = 0;
	#endif

	#include "my/on_player_hit.h"

	#ifdef ENEMS_MAY_DIE
		if (en_sg_1) enems_hit ();
	#endif
	if (en_sg_2) { 
		pkill = 1; 
		#if defined (PLAYER_BOUNCES) && !defined (DIE_AND_RESPAWN)
			pvx = ADD_SIGN (_en_mx, PLAYER_V_REBOUND); 
			pvy = ADD_SIGN (_en_my, PLAYER_V_REBOUND); 
		
			#ifdef ENABLE_COMPILED_ENEMS
			if (_en_t != 20)
			#endif
			{
				if (!_en_mx) _en_my = ADD_SIGN (_en_y - pry, ABS (_en_my));
				_en_mx = ADD_SIGN (_en_x - prx, ABS (_en_mx));
			}

		#endif	
	}
	touched = 1; 
}

#ifdef PLAYER_CAN_FIRE
	// Bullet bi hit the current enemy.
	void enems_bullet_hit (void) {
		sfx_play (SFX_ENHIT, 1);

		#ifdef BULLETS_DONT_KILL
			en_cttouched [gpit] = ENEMS_TOUCHED_FRAMES;
		#else
			#ifdef PLAYER_BULLETS_MIN_KILLABLE
				if (_en_t >= PLAYER_BULLETS_MIN_KILLABLE)
			#endif
			enems_hit ();
		#endif

		#ifdef ENEMS_RECOIL_ON_HIT
			if (_en_t != 5 && _en_t != 9 && _en_t != 11) {
				#ifdef PLAYER_TOP_DOWN
					if (bmx [bi]) {
						en_rmy [gpit] = 0;
				#endif
					en_rmx [gpit] = ENEMS_RECOIL_X;
				#ifdef PLAYER_TOP_DOWN
					} else {
						en_rmx [gpit] = 0;
						en_rmy [gpit] = ENEMS_RECOIL_Y;
					}
				#endif
			}
		#endif

		bullets_destroy ();
	}
#endif

#ifdef MAP_SCROLL_VERTICAL
	// Load room n_pant's enemies into slots base .. base + 2

	// Run as the player (between enemies, and after them)
	void scroll_en_player_ctx (void) {
		if (en_far) { pry = sv_pry; py = sv_py; en_far = 0; }
		map_attr = p_attr;
	}
#endif

#ifdef ENEMS_MOVE_ASM
	#include "engine/enems_move_asm.h"
#else
void enems_move (void) {
#ifndef PLAYER_TOP_DOWN	
	pgotten = pgtmx = pgtmy = 0;
#endif
	
	// Updates sprites
	touched = 0;
#ifdef MAP_SCROLL_VERTICAL
	// Scroller: 6 slots, two rooms. The HAL rotates the sprite order already.
	en_far = 0;
	for (gpit = 0; gpit < EN_SLOTS; ++ gpit) {
		// Enemy's room context: its half of the window, its offset on screen,
		// its persistence index; for an enemy in the other room, the player
		// is "far above" (pry 0) or "far below" (pry 255), so chasers go the
		// right way and nothing touches.
		scroll_en_player_ctx ();
		if (en_t [gpit] == 0) continue;
		// SMS: not en_bank_room [gpit >= 3]: sccz80 miscompiles a comparison
		// used as an array index (it indexes with gpit). docs/FINDINGS.md
		rdb = en_bank_room [gpit < 3 ? 0 : 1];
		if (rdb >= MAP_H) continue;
		if (rdb == cam_room) { map_attr = win_attr + 16; en_dy = win_dy0; }
		else { map_attr = win_attr + 16 + 192; en_dy = win_dy0 + 192; }
		scr_dy = en_dy;
		en_offs = rdb * 3 - (gpit >= 3 ? 3 : 0);
		if (rdb != n_pant) {
			en_far = 1; sv_pry = pry; sv_py = py;
			pry = rdb < n_pant ? 255 : 0; py = pry << FIXBITS;
		}
#else
	++ en_initial; if (en_initial >= 3) en_initial = 0;
	gpit = en_initial;
	gpjt = 3; while (gpjt --) {
		gpit += 2; if (gpit > 2) gpit -=3;
#endif
		
		// Copy arrays -> temporal vars (asm)
		if (en_t [gpit] == 0) continue;
		enems_load_vars ();

		if (_en_t == 0) continue;
		en_is_alive = !(en_flags [gpit] & EN_STATE_DEAD);
	
		// Clear selected sprite
		// Means don't render (can/will be overwritten):
		en_spr = 0xff;

		// "touched" state control
		en_spr_x_mod = 0;

		#ifdef ENEMS_MAY_DIE
			if (en_cttouched [gpit]) {
					enems_touched ();
			} else
		#endif
		
		// Enemy is considered active if...

		if (en_is_alive) {

			// SMS: custom hook for live enemies, before they move (my/enems_custom.h).
			// The _en_* copies are written back after the loop body.
			enems_custom ();

			// Gotten preliminary:
			pregotten = (prx + 7 >= _en_x && prx <= _en_x + 15);

			// Select frame upon screen position:
			en_fr = ((((_en_mx) ? _en_x : _en_y)+4) >> 3) & 1;
			
			#ifdef ENABLE_RESONATORS
				if (res_on 
					#ifndef PLAYER_TOP_DOWN
						&& _en_t != 4
					#endif
					#ifdef ENABLE_STEADY_SHOOTERS
						&& _en_t != 5
					#endif
					#ifdef ENABLE_SAW
						&& _en_t != 8 
					#endif
					#ifdef ENABLE_CHAC_CHAC
						&& _en_t != 10
					#endif
				) {
					en_spr = en_spr_id [gpit];
				} else
			#endif
			{
				switch (_en_t & 63) {
					case 1:
					case 2:
					case 3:
					case 4:
					
						#include "engine/enemmods/enem_linear.h"
						#ifdef ENABLE_SHOOTIES
							#include "engine/enemmods/enem_shooty.h"
						#endif				
						#ifdef ENABLE_PUNCHIES
							#include "engine/enemmods/enem_punchy.h"
						#endif
						break;

					#ifdef ENABLE_STEADY_SHOOTERS
						case 5:
							#include "engine/enemmods/enem_steady_shooter.h"
							break;
					#endif

					#ifdef ENABLE_FANTY					
						case 6:
							#include "engine/enemmods/enem_fanty.h"
							break;
					#endif

					#ifdef ENABLE_HOMING_FANTY
						case 6:
							#include "engine/enemmods/enem_homing_fanty.h"
							break;
					#endif

					#ifdef ENABLE_TIMED_FANTY
						case 6:
							#include "engine/enemmods/enem_timed_fanty.h"
							break;
					#endif

					#ifdef ENABLE_PURSUERS					
						case 7:					
							#include "engine/enemmods/enem_pursuers.h"
							break;
					#endif

					#ifdef ENABLE_SAW					
						case 8:
							#include "engine/enemmods/enem_saw.h"
							break;
					#endif		

					#ifdef ENABLE_PEZONS
						case 9:
							#include "engine/enemmods/enem_pezon.h"
							break;
					#endif

					#ifdef ENABLE_CHAC_CHAC
						case 10:
							#include "engine/enemmods/enem_chac_chac.h"
							break;
					#endif

					#ifdef ENABLE_MONOCOCOS
						case 11:
							#include "engine/enemmods/enem_monococo.h"
							break;
					#endif	

					#ifdef ENABLE_CATACROCKS
						case 12:
							#include "engine/enemmods/enem_catacrock.h"
							break;
					#endif

					#ifdef ENABLE_BOIOIONG
						case 13:
							#include "engine/enemmods/enem_boioiong.h"
							break;
					#endif

					#ifdef ENABLE_SIMPLE_WARPERS
						case 0x3f:
							en_spr = SIMPLE_WARPERS_BASE_SPRID;
							break;
					#endif

					#ifdef ENABLE_COMPILED_ENEMS
						case 20:
							#include "engine/enemmods/enem_compiled.h"
							break;
					#endif
				}

				// Store corrent sprite frame as calculated
				
				en_spr_id [gpit] = en_spr;
			}

			// If player is dead no interaction is possible
			if (!pkill) {

			// Warp player?

			#ifdef ENABLE_SIMPLE_WARPERS
				if (_en_t == 0xff) {
					if (collide ()
					#ifdef SIMPLE_WARPERS_FIRE_BUTTON
						&& (pad_this_frame & PAD_B)
					#endif
					) {
						n_pant = _en_mx; on_pant = 0xff;
						prx = _en_x2; px = prx << FIXBITS;
						pry = _en_y2; py = pry << FIXBITS;
						player_stop ();

						#if defined (SIMPLE_WARPERS_FIRE_BUTTON) && (defined (PLAYER_PUNCHES) || defined (PLAYER_KICKS))
							phitteract = 0;
							#ifdef PLAYER_PUNCHES
								ppunching = 0;
							#endif
							#ifdef PLAYER_KICKS
								pkicking = 0;
							#endif
						#endif

						b_button = 0;
						break;
					}
					goto skipdo;
				}
			#endif

			// Moving platforms

			#ifndef PLAYER_TOP_DOWN
				if (_en_t == 4 && pregotten && !pgotten && !pj) {
					
					// Horizontal moving platforms
					
					if (_en_mx) {
						if (pry + 16 >= _en_y && pry + 12 <= _en_y) {
							pgotten = 1;
							pgtmx = _en_mx << (6 - en_status [gpit]);
							py = (_en_y - 16) << 6; pry = py >> 6;
						}
					}
					
					// Vertical moving platforms
					
					if (
						(_en_my < 0 && pry + 17 >= _en_y && pry + 12 <= _en_y) ||
						(_en_my > 0 && pry + 16 + _en_my >= _en_y && pry + 12 <= _en_y)
					) {
						pgotten = 1;
						pgtmy = _en_my << (6 - en_status [gpit]);
						py = (_en_y - 16) << 6; pry = py >> 6;
						pvy = 0;
					}
				}

				#ifdef PLAYER_SPINS
					if (pgotten) pspin = 0;
				#endif
			#endif

			// Invincible
			#ifdef ENEMS_INVINCIBILITY
				if (en_invincible [gpit]) {
					-- en_invincible [gpit];
					if (half_life) en_spr = 0xff;
				}
			#endif

			// Is enemy collidable? If not, exit

			if (
					en_is_alive == 0	// General condition.
				#ifdef ENEMS_MAY_DIE
					|| en_cttouched [gpit]
				#endif
				#ifndef PLAYER_TOP_DOWN				
					|| _en_t == 4
				#endif
				#ifdef ENABLE_PURSUERS
					|| (_en_t == 7 && _en_state != 2)
				#endif
				#ifdef ENABLE_SAW
					|| (_en_t == 8 && _en_state != 2)
				#endif
				#ifdef ENABLE_PEZONS
					|| (_en_t == 9 && _en_state == 0)
				#endif
				#ifdef ENABLE_CHAC_CHAC
					|| _en_t == 10
				#endif
				#ifdef ENABLE_MONOCOCOS
					|| (_en_t == 11 && _en_mx != 2)
				#endif
				#ifdef ENABLE_CATACROCKS
					|| (_en_t == 12 && _en_state != 1)
				#endif
				#ifdef ENABLE_BOIOIONG
					|| (_en_t == 13 && _en_ct == 0)
				#endif
			) goto skipdo;

			// Collide with player (includes step over enemy)

			// Step over enemy?
			#if (defined (PLAYER_HAS_JUMP) || defined (PLAYER_AUTO_JUMP)) && defined (PLAYER_STEPS_ON_ENEMS)

				if (
					pregotten && 
					pry < _en_y && 
					pry + 15 + ENEMS_COLLISION_VSTRETCH_FG >= _en_y &&
					pgotten == 0 &&	ppossee == 0
					#if defined (ENABLE_RESONATORS) && !defined (PLAYER_STEPS_STRICT)
						&& pvy > 0
					#endif
					#ifdef PLAYER_STEPS_STRICT
						&& pvy > PLAYER_VY_FALLING_MIN
					#endif
					#ifndef STEADY_SHOOTER_KILLABLE
						&& _en_t != 5
					#endif	
					#ifdef ENABLE_SAW
						&& _en_t != 8
					#endif
					#ifdef ENEMS_INVINCIBILITY
						&& en_invincible [gpit] == 0
					#endif
				) {
				
					#ifdef ENABLE_RESONATORS
						if (res_on || res_disable)
					#endif
					#ifdef PLAYER_STEPS_MIN_KILLABLE
						if (_en_t >= PLAYER_STEPS_MIN_KILLABLE)
					#endif
					enems_hit ();
				
					#ifdef PLAYER_SAFE_LANDING
						if (_en_my < 0) _en_my = -_en_my;
					#endif

					#ifdef PLAYER_HAS_JUMP
						if (pad0 & PAD_A) {
							jump_start ();
						} else 
					#endif						
					{
						pvy = -PLAYER_VY_JUMP_INITIAL << 1;
					}
					sfx_play (SFX_STEPON, 1);

					#ifdef PLAYER_AUTO_JUMP
						jump_start ();
					#endif

					if (pry > _en_y - ENEMS_UPPER_COLLISION_BOUND) { pry = _en_y - ENEMS_UPPER_COLLISION_BOUND; py = pry << FIXBITS; }

					touched = 1;
				} else
			#endif

			if (
				#if defined (ENABLE_STEADY_SHOOTERS) && defined (STEADY_SHOOTERS_HARMLESS)
					_en_t != 5 &&
				#endif
				touched == 0 &&
				#ifdef MAP_SCROLL_VERTICAL
					!en_far &&
				#endif
				collide ()
			) {
					enems_player_collision ();
			}

			// Is enemy killable? If not, exit

			if (
				touched
				#ifndef STEADY_SHOOTER_KILLABLE
					|| _en_t == 5
				#endif					
				#ifdef ENABLE_SAW
					|| _en_t == 8
				#endif
				#ifdef ENEMS_INVINCIBILITY
					|| en_invincible [gpit]
				#endif
			) goto skipdo;

			// Hit enemy

			#if defined (PLAYER_PUNCHES) || defined (PLAYER_KICKS)
				if (phitteract) {
					if (
						phitterx + 6 >= _en_x &&
						phitterx <= _en_x + 14 &&
						phittery + 7 + ENEMS_COLLISION_VSTRETCH_FG >= _en_y &&
						phittery <= _en_y + 12
					) {
						enems_hit ();
						sfx_play (SFX_STEPON, 1);
						phitteract = 0;
						pfrozen = PLAYER_FROZEN_FRAMES;
						#ifdef ENEMS_RECOIL_ON_HIT
							if (_en_t != 5 && _en_t != 9 && _en_t != 11) {
								#ifdef PLAYER_TOP_DOWN
									if (bmx [bi]) {
										en_rmy [gpit] = 0;
								#endif
									en_rmx [gpit] = ENEMS_RECOIL_X;
								#ifdef PLAYER_TOP_DOWN
									} else {
										en_rmx [gpit] = 0;
										en_rmy [gpit] = ENEMS_RECOIL_Y;
									}
								#endif
							}
						#endif
					}
				} 
			#endif
			}

			#ifdef PLAYER_CAN_FIRE
				// Bullets
				bi = MAX_BULLETS; while (bi --) if (bst [bi]
					#ifdef MAP_SCROLL_VERTICAL
						&& !en_far
					#endif
				) {
					#ifdef ENABLE_PURSUERS
						if (_en_t != 7 || _en_state == 2)
					#endif
					
					if (collide_in (bx [bi] + 3, by [bi] + 3, _en_x, _en_y)) {
						enems_bullet_hit ();
						break;
					}
				}
			#endif
		} 

		#ifdef ENEMS_CAN_RESPAWN
			else {
				if (en_respawn [gpit]) {
					if (_en_ct ) -- _en_ct; else {
						// Respawn
						
						_en_x = en_resx [gpit]; _en_mx = en_resmx [gpit];
						_en_y = en_resy [gpit]; _en_my = en_resmy [gpit];
						
						#if (defined (ENABLE_FANTY) || defined (ENABLE_HOMING_FANTY))
							enems_init_fp ();
							#ifdef NEEDS_LIFE_GAUGE_LOGIC
								en_life [gpit] = _en_t == 6 ? FANTY_LIFE_GAUGE : ENEMS_LIFE_GAUGE;
							#endif
						#else
							#ifdef NEEDS_LIFE_GAUGE_LOGIC
								en_life [gpit] = ENEMS_LIFE_GAUGE;
							#endif
						#endif

						en_cttouched [gpit] = 50;
						en_rmx [gpit] = 0;
						en_flags [gpit] = EN_STATE_SPAWNING;
					}
				}
			}
		#endif

skipdo: 
		// Render enemy metasprite en_spr

		if (en_spr != 0xff) {
			rdy = scr_y (_en_y);
			if (scr_vis) oam_index = oam_meta_spr (
				_en_x + en_spr_x_mod, rdy, 
				oam_index, 
				spr_enems [en_spr]
			);
		}

		// Update arrays

		enems_update_unsigned_char_arrays ();
	}	

	#ifdef MAP_SCROLL_VERTICAL
		scroll_en_player_ctx ();
		scr_dy = pdy;
	#endif
}
#endif
