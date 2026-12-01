// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// extra_inits.h: per-level mission state (CPC my/ci/entering_game.h)

f_0 = f_1 = 0;
f_2 = 5;
f_3 = 1;
c_is_classic = l_is_classic [level];
tb_phase = TB_IDLE;
boulder_on = 0;

// Level 4 (PEACE MAKER): no ammo
if (level == 4) pammo = 0;
