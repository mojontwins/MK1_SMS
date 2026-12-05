// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018
// MK1_SMS - Espitene

// extern.h
// this function is ran from the script:

// SMS: the enemy fields are in records (EN_X (n) is the NES en_x [n]...),
// and in a scroll build the player's room has slots P_SLOT0 .. + 2 (the
// boss is the first enemy of its room).

// SMS: in the fixed ROM, not in the code bank: engine/prototypes.h declares
// it as an ordinary function, so the engine calls it without mapping the
// code bank (the bosses never dropped their bombs).

void do_extern_action (unsigned char n) {
	if (n < 2) {
		rdb = P_SLOT0 + n + 1;
		if (0 == EN_CT (rdb) || en_flags [rdb]) {
			EN_X (rdb) = EN_X1 (rdb); EN_Y (rdb) = EN_Y1 (rdb);
			EN_CT (rdb) = 250;
			en_flags [rdb] = 0;
			en_life [rdb] = 1;
			EN_T (rdb) = 13;
			ENF_X (rdb) = EN_X (rdb) << 6;
			ENF_Y (rdb) = EN_Y (rdb) << 6;
			ENF_VY (rdb) = 0; 
			ENF_VX (rdb) = ADD_SIGN2 (EN_X2 (rdb), EN_X1 (rdb), EN_MX (rdb)) << FIXBITS;
		}
	}
}

