// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Some prototypes

#include "engine/banked.h"		// SMS: BANKED, for code in a code bank

void propellers_add (void);
void shines_add (void);
void chac_chacs_add (void);
void player_render (void);
void do_extern_action (unsigned char);

// SMS: defined after my/extra_modules.h, so the game's own functions can call them

void hud_show (unsigned char icon, unsigned char val);
void player_stop (void);
void player_to_pixels (void);
void fire_bullet (void);
void cocos_shoot_aimed (void);
void cocos_shoot_linear (void);
void breakable_break (void);
