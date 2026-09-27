/*
 * o2_terr_redraw.c - complete redraw of the terrain view, block by block.
 *
 * Original: O02.OVL code, O2:0xEA22..0xF08C (1642 bytes, no strings).  The view is drawn in pieces that follow the window's 0x30 x 0x18
 * acre blocks (planet_calc_visible_blocks gives the sizes of the first strip, ph / pw, and the number of pieces per direction, ny / nx);
 * zoom level 2 (whole map overview) uses redraw_blocks_a, levels 0 and 1 draw every cell, then the objects with redraw_blocks_b.
 *
 *   O2:0EA22  planet_redraw_block_at     draw the cells and objects of the piece at map cell (x, y) placed at view cell (ox, oy)  (Ghidra: planet_redraw_block_at)
 *   O2:0EB5C  planet_redraw_blocks_a     up to 3 x 3 pieces (zoom level 2)                                       (planet_redraw_blocks_a)
 *   O2:0ED1E  planet_redraw_blocks_b     the objects of up to 2 x 2 pieces                                       (planet_redraw_blocks_b)
 *   O2:0EEFC  planet_redraw_all_cells    every cell of the view, then the contours                               (planet_redraw_all_cells)
 *   O2:0EFB6  planet_redraw_view         ENTRY: full redraw of the terrain view                                  (planet_redraw_view)
 */
#include "sf.h"

extern WORD tv_x, tv_y;			/* D:BEA2 BEA4 */
extern BYTE viewmode;			/* D:C37E */
extern BYTE viewdim[3][2];		/* D:911A */
extern BYTE cellsize[3][2];		/* D:9120 */

extern WORD min();
extern UBYTE *terrainptr();
extern WORD elev_color();
extern VOID planet_draw_cells_span(), planet_draw_objects(), planet_map_to_view(), gfx_fill_cell(), planet_contour_block(), setshow();
extern VOID planet_calc_visible_blocks(), planet_redraw_block_at(), planet_redraw_blocks_a(), planet_redraw_blocks_b();
extern VOID planet_redraw_all_cells();

VOID planet_redraw_block_at(x, y, ox, oy)
WORD x, y;
WORD ox, oy;
{
	WORD a;
	WORD b;
	WORD w;
	WORD h;
	WORD tx;
	WORD ty;
	UBYTE *p;

	p = terrainptr(x, y);
	if ((tx = x % 0x30) < 0)
		tx += 0x30;
	if ((ty = y % 0x18) < 0)
		ty += 0x18;
	a = viewdim[viewmode][0] - ox;
	b = viewdim[viewmode][1] - oy;
	a = min(a, 0x30 - tx);
	b = min(b, 0x18 - ty);
	planet_draw_cells_span(p, a, b, ox, oy);
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	planet_draw_objects(x, y, a, b, ox * w + 0x1f46, oy * h + 0x1f44, w, h, viewmode);
}

VOID planet_redraw_blocks_a(x, y, pw, ph, nx, ny)
WORD x, y;
WORD pw, ph;
WORD nx, ny;
{
	if (nx > 1 && ny > 1) {
		planet_redraw_block_at(x, y, 0, 0);
		planet_redraw_block_at(x, y + ph, 0, ph);
		planet_redraw_block_at(x + pw, y, pw, 0);
		planet_redraw_block_at(x + pw, y + ph, pw, ph);
		if (nx == 3) {
			planet_redraw_block_at(x + pw + 0x30, y, pw + 0x30, 0);
			planet_redraw_block_at(x + pw + 0x30, y + ph, pw + 0x30, ph);
			if (ny == 3) {
				planet_redraw_block_at(x, y + ph + 0x18, 0, ph + 0x18);
				planet_redraw_block_at(x + pw, y + ph + 0x18, pw, ph + 0x18);
				planet_redraw_block_at(x + pw + 0x30, y + ph + 0x18, pw + 0x30, ph + 0x18);
			}
		} else if (ny == 3) {
			planet_redraw_block_at(x, y + ph + 0x18, 0, ph + 0x18);
			planet_redraw_block_at(x + pw, y + ph + 0x18, pw, ph + 0x18);
		}
	}
}

VOID planet_redraw_blocks_b(x, y, ph, pw, nx, ny)
WORD x, y;
WORD ph, pw;
WORD nx, ny;
{
	WORD w;
	WORD h;
	WORD vx;
	WORD vy;
	WORD vw;
	WORD vh;

	vw = viewdim[viewmode][0];
	vh = viewdim[viewmode][1];
	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	planet_map_to_view(x, y, &vx, &vy);
	planet_draw_objects(x, y, min(vw, pw), min(vh, ph), 0x1f46, 0x1f44, w, h, viewmode);
	if (ny > 1)
		planet_draw_objects(x, y + ph, min(vw, pw), vh - ph, 0x1f46, ph * h + 0x1f44, w, h, viewmode);
	if (nx > 1) {
		planet_draw_objects(x + pw, y, vw - pw, min(ph, vh), pw * w + 0x1f46, 0x1f44, w, h, viewmode);
		if (ny > 1)
			planet_draw_objects(x + pw, y + ph, vw - pw, vh - ph, pw * w + 0x1f46, ph * h + 0x1f44, w, h, viewmode);
	}
}

VOID planet_redraw_all_cells(x, y)
WORD x, y;
{
	WORD j;
	WORD i;
	WORD nx;
	WORD ny;
	UBYTE *p0;
	UBYTE *p1;
	UBYTE *q;

	nx = viewdim[viewmode][0];
	ny = viewdim[viewmode][1];
	p1 = p0 = terrainptr(x, y);
	for (i = 0; i < nx; i++) {
		q = p1;
		for (j = 0; j < ny; j++)
			gfx_fill_cell(i, j, elev_color(*q++));
		p1 += 0x30;
	}
	planet_contour_block(p0, x, y);
}

VOID planet_redraw_view()
{
	WORD cx;
	WORD cy;
	WORD ph;
	WORD pw;
	WORD nx;
	WORD ny;

	cx = tv_x - viewdim[viewmode][0] / 2;
	cy = tv_y - viewdim[viewmode][1] / 2;
	planet_calc_visible_blocks(cx, cy, &ph, &pw, &nx, &ny);
	setshow(0);
	if (viewmode != 2) {
		planet_redraw_all_cells(cx, cy);
		planet_redraw_blocks_b(cx, cy, ph, pw, nx, ny);
	} else
		planet_redraw_blocks_a(cx, cy, pw, ph, nx, ny);
	setshow(-1);
}
