/*
 * o2_terr_draw.c - drawing one terrain cell of the view: colour, borders, objects.
 *
 * Original: O02.OVL code, O2:0xDD84..0xDE84 (256 bytes, no strings).
 *
 *   O2:0DD84  planet_draw_view_rect  view cell (x, y) showing map cell (mx, my): fill, borders, then the objects of the cell   (Ghidra: planet_draw_view_rect)
 *   O2:0DE50  planet_draw_map_cell   map cell -> view cell (planet_view_to_map), then planet_draw_view_rect                     (planet_draw_map_cell)
 */
#include "sf.h"

extern BYTE viewmode;			/* D:C37E */
extern BYTE cellsize[3][2];		/* D:9120 */

extern VOID setshow(), gfx_fill_cell(), planet_draw_block_borders(), ov2_03a94(), planet_view_to_map();
extern UBYTE *planet_terrain_ptr();
extern WORD planet_elev_to_color();

VOID planet_draw_view_rect(x, y, mx, my)
WORD x, y;
WORD mx, my;
{
	WORD e;
	WORD w;
	WORD h;
	UBYTE *p;

	setshow(0);
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	e = *(p = planet_terrain_ptr(mx, my));
	gfx_fill_cell(x, y, planet_elev_to_color(e));
	planet_draw_block_borders(x, y, p);
	ov2_03a94(mx, my, 1, 1, x * w + 0x1f46, y * h + 0x1f44, w, h, viewmode);
	setshow(-1);
}

VOID planet_draw_map_cell(vx, vy)
WORD vx, vy;
{
	WORD mx;
	WORD my;

	planet_view_to_map(vx, vy, &mx, &my);
	planet_draw_view_rect(vx, vy, mx, my);
}
