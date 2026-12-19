// MK1_SMS - template
// Tile behaviours, one per metatile of gfx/ts.png

// Add these:
// + 1 kills      (useless if + 8 obstacle)
// + 4 platform   (side view)
// + 8 obstacle   (nullifies + 1)
// +16 breakable
// +32 conveyor   (pushes left, + 1 pushes right)
// +64 slippery

// Special values (= nonsensical combinations):
//  2 quicksands  (needs ENABLE_QUICKSANDS)
//  9 not safe block (safe spot not saved when jumping off this)
// 10 lock
// 11 pushable
// 32 ladder   (== 32, no obstacle!)
// 34 tile_get (== 34, no obstacle!)
// 64 float    (== 64, no obstacle!)
// 74 trampol. (== 74,    obstacle!)

const unsigned char behs0 [] = {
	0, 8, 8, 0, 0, 8, 4, 1, 8, 8, 8, 4, 4, 8, 8,10,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
