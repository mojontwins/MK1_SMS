// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// Simple screen shaker for a while

if (shaker_ct) {
	-- shaker_ct;
	// SMS: vertical scroll goes 0..223 (the name table is 28 rows), so -2, -1
	// are 222, 223
	rda = rand8 () & 3; if (rda < 2) rda += 222; else rda -= 2;
	scroll (254 + (rand8 () & 3), rda);
	if (shaker_ct == 0) scroll (0, SCROLL_Y);
}
