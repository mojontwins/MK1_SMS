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
		_x = EN_X (gpit); _y = EN_Y (gpit)    ; _t = a1; map_set ();
		_x = EN_X (gpit); _y = EN_Y (gpit) + 1; _t = a2; map_set ();
		_x = EN_X (gpit); _y = EN_Y (gpit) + 2; _t = a3; map_set ();
	}
#endif

// SMS: level and room set-up, in the code bank if there is one (engine/banked.h)
#include "engine/bank_code.h"

#ifdef PERSISTENT_ENEMIES
	void enems_persistent_load (void) BANKED {
		#ifdef ENEMS_IN_CHRROM
			CHR_BANK (l_enems_chr_rombank [level]);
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

	void enems_persistent_update (void) BANKED {
		if (on_pant != 99) {
			gpjt = on_pant + on_pant + on_pant;
			for (gpit = 0; gpit < 3; ++ gpit) {
				ep_x [gpjt] = EN_X (gpit);
				ep_y [gpjt] = EN_Y (gpit);
				ep_mx [gpjt] = EN_MX (gpit);
				ep_my [gpjt] = EN_MY (gpit);

				++ gpjt;	
			}	
		}
	}
#endif

#ifdef PERSISTENT_DEATHS
	void enems_persistent_deaths_load (void) BANKED {
		memfill (ep_dead, 0, MAP_SIZE * 3);
	}
#endif

#include "engine/bank_fixed.h"

// SMS: the per-enemy copies between en_rec [slot] and the _en_* working
// variables: both are laid out in the same order (ram/bss.h, ram/zp.h), so
// each copy is one LDIR of EN_REC bytes (~500 cycles with FP fields, 21 bytes).

#asm
		; en_rec_hl: A = slot -> HL = &en_rec [slot * EN_REC]. Uses DE.
		; Used by the copies here, by enems_move_asm.h and by scroller.h.
	.en_rec_hl
		ld	e, a
		ld	d, 0
		ld	hl, en_rec_offs
		add	hl, de
		ld	e, (hl)
		ld	hl, _en_rec
		add	hl, de
		ret
	.en_rec_offs
		defb	0, EN_REC, 2 * EN_REC, 3 * EN_REC, 4 * EN_REC, 5 * EN_REC
#endasm

#ifdef MAP_SCROLL
	// EN_T (gpit) without the 16 bit multiplication (the scroller loop
	// checks 6 slots every frame)
	unsigned char en_t_gpit (void) {
		#asm
				ld	a, (_gpit)
				call	en_rec_hl
				ld	l, (hl)
				ld	h, 0
		#endasm
	}
#endif

// SMS: the fixed-point fields (_enf_*, 8 bytes) are copied only for the
// types that use them; the other 13 bytes always. LDI, unrolled. Types with
// fixed point: fanties (6), pezons (9), catacrocks (12), boioiongs (13); every
// type if enemies recoil (enems_recoiling.h writes _enf_x).
#if defined (ENEMS_NEED_FP) && !defined (ENEMS_RECOIL_ON_HIT)
	#asm
			defc EN_FP_BY_TYPE = 1
	#endasm
#else
	#asm
			defc EN_FP_BY_TYPE = 0
	#endasm
#endif
#if ((defined (ENABLE_FANTY) || defined (ENABLE_TIMED_FANTY)) && !defined (FANTY_PRECALC)) || defined (ENABLE_HOMING_FANTY)
	#asm
			defc EN_FP_6 = 1
	#endasm
#else
	#asm
			defc EN_FP_6 = 0
	#endasm
#endif
#ifdef ENABLE_PEZONS
	#asm
			defc EN_FP_9 = 1
	#endasm
#else
	#asm
			defc EN_FP_9 = 0
	#endasm
#endif
#ifdef ENABLE_CATACROCKS
	#asm
			defc EN_FP_12 = 1
	#endasm
#else
	#asm
			defc EN_FP_12 = 0
	#endasm
#endif
#ifdef ENABLE_BOIOIONG
	#asm
			defc EN_FP_13 = 1
	#endasm
#else
	#asm
			defc EN_FP_13 = 0
	#endasm
#endif

#asm
		; HL -> DE: the 13 bytes, then the 8 fixed-point bytes if the type
		; (A, the first byte of the record) has them.
	.en_copy
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
	IF ENEMS_NEED_FP_ASM
		IF EN_FP_BY_TYPE
				and	63
			IF EN_FP_6
					cp	6
					jr	z, en_copy_fp
			ENDIF
			IF EN_FP_9
					cp	9
					jr	z, en_copy_fp
			ENDIF
			IF EN_FP_12
					cp	12
					jr	z, en_copy_fp
			ENDIF
			IF EN_FP_13
					cp	13
					jr	z, en_copy_fp
			ENDIF
				ret
		ENDIF
	.en_copy_fp
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
		ldi
	ENDIF
		ret
#endasm

// en_rec [gpit] -> _en_*
void enems_load_vars (void) {
	#asm
			ld	a, (_gpit)
			call	en_rec_hl
			ld	de, __en_t
			ld	a, (hl)
			jp	en_copy
	#endasm
}

// _en_* -> en_rec [gpit]
void enems_update_unsigned_char_arrays (void) {
	#asm
			ld	a, (_gpit)
			call	en_rec_hl
			ex	de, hl
			ld	hl, __en_t
			ld	a, (hl)
			jp	en_copy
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

#include "engine/bank_code.h"

void enems_load (void) BANKED {

	#ifdef ENEMS_IN_CHRROM
		CHR_BANK (l_enems_chr_rombank [level]);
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
						#ifdef FANTY_PRECALC
							_en_mx = _en_my = 0;		// Speeds
							_en_x2 = _en_y2 = 0;		// Sub-pixel rests
						#else
							enems_init_fp ();
							_enf_vx = _enf_vy = 0;
						#endif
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

#include "engine/bank_fixed.h"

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

#ifdef MAP_SCROLL
	// Load room n_pant's enemies into slots base .. base + 2

	// Run as the player (between enemies, and after them)
	void scroll_en_player_ctx (void) {
		#asm
				; if (en_far) {
				;	prx = sv_prx; px = sv_px; pry = sv_pry; py = sv_py;
				;	en_far = 0;
				; }
				ld	a, (_en_far)
				or	a
				jr	z, sepc_1
				ld	a, (_sv_prx)
				ld	(_prx), a
				ld	hl, (_sv_px)
				ld	(_px), hl
				ld	a, (_sv_pry)
				ld	(_pry), a
				ld	hl, (_sv_py)
				ld	(_py), hl
				xor	a
				ld	(_en_far), a
			.sepc_1
				; map_attr = p_attr;
				ld	hl, (_p_attr)
				ld	(_map_attr), hl
		#endasm
	}

	// Current enemy's room context (C enems_move; enems_move_asm.h does the
	// same in asm): its half of the window, its offset on screen (en_dx /
	// en_dy, scr_*, cs_d* for its shots), and the player as seen from its
	// room along the axis (en_far)
	// The offsets only depend on the room, so they are worked out once per
	// room in each enems_move (sxc_room: the room they are for, 0xfe: none)
	unsigned char sxc_room;
	unsigned char *sxc_attr;
	#if FIXBITS != 6
		#error "scroll_en_ctx: sxc_fix is unrolled for FIXBITS 6"
	#endif

	void scroll_en_ctx (void) {
		#asm
				; Offsets of this room worked out already this frame?
				ld	a, (_rdb)
				ld	hl, _sxc_room
				cp	(hl)
				jr	nz, sxc_new
				ld	hl, (_sxc_attr)
				ld	(_map_attr), hl
				jp	sxc_room
			.sxc_new
				ld	(hl), a

				; if (rdb == cam_room) { map_attr = win_attr + 16; rds16 = win_d0; }
				; else { map_attr = win_attr + 16 + 192; rds16 = win_d0 + SCROLL_EXT; }
				ld	hl, (_win_d0)
				ld	de, _win_attr + 16
				ld	a, (_cam_room)
				ld	b, a
				ld	a, (_rdb)
				cp	b
				jr	z, sxc_near
				ld	de, _win_attr + 16 + 192
				ld	bc, 192
				ld	a, (_sec_axis)
				or	a
				jr	z, sxc_ext
				ld	bc, 256
			.sxc_ext
				add	hl, bc
			.sxc_near
				ld	(_map_attr), de
				ld	(_sxc_attr), de
				ld	(_rds16), hl

				; if (sec_axis) { en_dx = rds16; en_dy = 0; } else { en_dy = rds16; en_dx = 0; }
				; scr_dx = en_dx; scr_dy = en_dy;
				; cs_dx = en_dx - pdx; cs_dy = en_dy - pdy;
				ld	a, (_sec_axis)
				or	a
				jr	z, sxc_v
				ld	(_en_dx), hl
				ld	(_scr_dx), hl
				ld	de, (_pdx)
				or	a
				sbc	hl, de
				ld	(_cs_dx), hl
				ld	hl, 0
				ld	(_en_dy), hl
				ld	(_scr_dy), hl
				ld	de, (_pdy)
				or	a
				sbc	hl, de
				ld	(_cs_dy), hl
				jr	sxc_room
			.sxc_v
				ld	(_en_dy), hl
				ld	(_scr_dy), hl
				ld	de, (_pdy)
				or	a
				sbc	hl, de
				ld	(_cs_dy), hl
				ld	hl, 0
				ld	(_en_dx), hl
				ld	(_scr_dx), hl
				ld	de, (_pdx)
				or	a
				sbc	hl, de
				ld	(_cs_dx), hl

			.sxc_room
				; en_room = rdb;
				ld	a, (_rdb)
				ld	(_en_room), a

				; if (rdb != n_pant) {
				ld	b, a
				ld	a, (_n_pant)
				cp	b
				jr	z, sxc_done

				; sv_prx = prx; sv_px = px; sv_pry = pry; sv_py = py;
				ld	a, (_prx)
				ld	(_sv_prx), a
				ld	a, (_pry)
				ld	(_sv_pry), a
				ld	hl, (_px)
				ld	(_sv_px), hl
				ld	hl, (_py)
				ld	(_sv_py), hl

				ld	a, (_sec_axis)
				or	a
				jr	z, sxc_pv

				; rds16 = prx - cs_dx; prx = rds16 clamped to 0..255 (en_far);
				; px = prx << FIXBITS;
				ld	a, (_prx)
				ld	de, (_cs_dx)
				call	sxc_clamp
				ld	(_prx), a
				call	sxc_fix
				ld	(_px), hl
				jr	sxc_done

			.sxc_pv
				; rds16 = pry - cs_dy; pry = rds16 clamped to 0..255 (en_far);
				; py = pry << FIXBITS;
				ld	a, (_pry)
				ld	de, (_cs_dy)
				call	sxc_clamp
				ld	(_pry), a
				call	sxc_fix
				ld	(_py), hl
				jr	sxc_done

			.sxc_clamp
				; rds16 = A - DE. < 0: A = 0, en_far = 1; > 255: A = 255,
				; en_far = 1; else A = rds16, en_far = 2.
				ld	l, a
				ld	h, 0
				or	a
				sbc	hl, de
				ld	(_rds16), hl
				ld	a, 1
				bit	7, h
				jr	nz, sxc_neg
				inc	h
				dec	h
				jr	nz, sxc_big
				inc	a
				ld	(_en_far), a
				ld	a, l
				ret
			.sxc_neg
				ld	(_en_far), a
				xor	a
				ret
			.sxc_big
				ld	(_en_far), a
				ld	a, 255
				ret

			.sxc_fix
				; HL = A << FIXBITS (6), unrolled
				ld	l, a
				ld	h, 0
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				add	hl, hl
				ret

			.sxc_done
		#endasm

		/*
		if (rdb == cam_room) { map_attr = win_attr + 16; rds16 = win_d0; }
		else { map_attr = win_attr + 16 + 192; rds16 = win_d0 + SCROLL_EXT; }
		if (sec_axis) { en_dx = rds16; en_dy = 0; } else { en_dy = rds16; en_dx = 0; }
		scr_dx = en_dx; scr_dy = en_dy;
		cs_dx = en_dx - pdx; cs_dy = en_dy - pdy;
		en_room = rdb;
		if (rdb != n_pant) {
			sv_prx = prx; sv_px = px; sv_pry = pry; sv_py = py;
			if (sec_axis) {
				rds16 = prx - cs_dx;
				if (rds16 < 0) { prx = 0; en_far = 1; }
				else if (rds16 > 255) { prx = 255; en_far = 1; }
				else { prx = rds16; en_far = 2; }
				px = prx << FIXBITS;
			} else {
				rds16 = pry - cs_dy;
				if (rds16 < 0) { pry = 0; en_far = 1; }
				else if (rds16 > 255) { pry = 255; en_far = 1; }
				else { pry = rds16; en_far = 2; }
				py = pry << FIXBITS;
			}
		}
		*/
	}

	#ifdef COCOS_ENABLE_AIMED
		// An enemy shot from the current enemy, aimed at the player: with
		// the player where he really is (not as seen from a far room) and
		// the shooter's room offset, so the coco starts in the right place.
		signed int es_py, es_px; unsigned char es_pry, es_prx;
		void enems_shoot_aimed (void) {
			es_pry = pry; es_py = py; es_prx = prx; es_px = px;
			if (en_far) { pry = sv_pry; py = sv_py; prx = sv_prx; px = sv_px; }
			cocos_shoot_aimed ();
			pry = es_pry; py = es_py; prx = es_prx; px = es_px;
		}
	#endif
#endif

#ifdef ENEMS_MOVE_ASM
	#ifdef ENABLE_SIMPLE_WARPERS
		// The asm enems_move found the player warping (simple warpers)
		void enems_warp (void) {
			n_pant = _en_mx; on_pant = 0xff;
			prx = _en_x2; px = prx << FIXBITS;
			pry = _en_y2; py = pry << FIXBITS;
			player_stop ();
			b_button = 0;
		}
	#endif
	#ifdef ENABLE_COMPILED_ENEMS
		// The asm enems_move runs compiled enemies; choosing the next command
		// stays in C.
		void enems_compiled_choose (void) {
			#include "engine/enemmods/enem_compiled_choose.h"
		}
	#endif
	#include "engine/enems_move_asm.h"
#else
void enems_move (void) {
#ifndef PLAYER_TOP_DOWN	
	pgotten = pgtmx = pgtmy = 0;
#endif

	// Updates sprites
	touched = 0;
	#ifdef MAP_SCROLL
		sxc_room = 0xfe;		// scroll_en_ctx: no room offsets yet this frame
	#endif
#ifdef MAP_SCROLL
	// Scroller: 6 slots, two rooms. The HAL rotates the sprite order already.
	en_far = 0;
	for (gpit = 0; gpit < EN_SLOTS; ++ gpit) {
		// Enemy's room context: its half of the window, its offset on screen,
		// its persistence index. For an enemy in the other room, pry / py are
		// the player as seen from that room (pry + pdy - en_dy). Near the
		// boundary that fits in 8 bits: the real place (en_far = 2), so chasers
		// aim right and touching works across the boundary. Further away the
		// player is "far above" (pry 0) or "far below" (pry 255) (en_far = 1).
		scroll_en_player_ctx ();
		// if (EN_T (gpit) == 0) continue;
		if (en_t_gpit () == 0) continue;
		// SMS: not en_bank_room [gpit >= 3]: sccz80 miscompiles a comparison
		// used as an array index (it indexes with gpit). docs/FINDINGS.md
		rdb = en_bank_room [gpit < 3 ? 0 : 1];
		if (rdb == 0xff) continue;
		// en_offs = rdb * 3 - (gpit >= 3 ? 3 : 0);
		en_offs = rdb + rdb + rdb - (gpit >= 3 ? 3 : 0);
		scroll_en_ctx ();
#else
	++ en_initial; if (en_initial >= 3) en_initial = 0;
	gpit = en_initial;
	gpjt = 3; while (gpjt --) {
		gpit += 2; if (gpit > 2) gpit -=3;
#endif

		// Copy arrays -> temporal vars (asm)
	#ifndef MAP_SCROLL
		if (EN_T (gpit) == 0) continue;
	#endif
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
			#ifdef MAP_SCROLL
				// An enemy in the other room with the player out of its reach
				// (en_far 1: his coordinate there is clamped to 0 / 255): no
				// platforms, no stepping on it
				if (en_far == 1) pregotten = 0;
			#endif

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
							#ifdef FANTY_PRECALC
								#include "engine/enemmods/enem_fanty_precalc.h"
							#else
								#include "engine/enemmods/enem_fanty.h"
							#endif
							break;
					#endif

					#ifdef ENABLE_HOMING_FANTY
						case 6:
							#include "engine/enemmods/enem_homing_fanty.h"
							break;
					#endif

					#ifdef ENABLE_TIMED_FANTY
						case 6:
							#ifdef FANTY_PRECALC
								// SMS: the 8-bit fanty, with the timer (enem_fanty_precalc.h)
								#include "engine/enemmods/enem_fanty_precalc.h"
							#else
								#include "engine/enemmods/enem_timed_fanty.h"
							#endif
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
					|| (_en_t == 11 && _en_state != 2)	// (the NES engine tested _en_mx: monococos almost never touched)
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
				#ifdef MAP_SCROLL
					en_far != 1 &&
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
					#ifdef MAP_SCROLL
						&& broom [bi] == en_room		// bullets are local to their room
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
						#ifdef ENEMS_RECOIL_ON_HIT
							en_rmx [gpit] = 0;
						#endif
						en_flags [gpit] = EN_STATE_SPAWNING;
					}
				}
			}
		#endif

skipdo: 
		// Render enemy metasprite en_spr

		if (en_spr != 0xff) {
			rdy = scr_y (_en_y);
			#ifdef SPR_STREAM_ENEMS
				if (scr_vis) spr_stream (spr_enems [en_spr]);
			#endif
			if (scr_vis) oam_index = oam_meta_spr (
				_en_x + en_spr_x_mod, rdy, 
				oam_index, 
				spr_enems [en_spr]
			);
		}

		// Update arrays

		enems_update_unsigned_char_arrays ();
	}	

	#ifdef MAP_SCROLL
		scroll_en_player_ctx ();
		scr_dx = pdx; scr_dy = pdy;
		cs_dx = cs_dy = 0;
	#endif
}
#endif
