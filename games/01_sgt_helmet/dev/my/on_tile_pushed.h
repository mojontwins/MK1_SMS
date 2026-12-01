// MK1_SMS - Sgt. Helmet, Edicion Definitiva
// on_tile_pushed.h: a box/boulder went from (x0, y0) to (x1, y1) (map coords).
// The enemies are checked against it in my/enems_custom.h this same frame
// (CPC my/ci/on_tile_pushed.h). In enemy space (y has the 16 px offset).

boulder_x = x1 << 4;
boulder_y = (y1 << 4) + 16;
boulder_dx = x1 - x0;
boulder_dy = y1 - y0;
boulder_on = 1;
