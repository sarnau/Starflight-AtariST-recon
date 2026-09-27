/*
 * o2_terr_scroll.c - scrolling the terrain view: window scroll, visible strips, redraw of the exposed edges.
 *
 * Original: O02.OVL code, O2:0xE2B4..0xEA22 (1902 bytes, no strings).  bsr.b: planet_redraw_after_scroll -> gfx_clear_view_rect.
 * win_x / win_y (D:9126 / 9128) is the origin of the loaded terrain window in map cells (the map wraps at 0x480 rows); the view shows
 * the part around the TV (tv_x, tv_y).  ov2_03a94 draws the objects of a range of cells (x, y, columns, rows, pixel x, pixel y, cell size,
 * zoom level).
 *
 *   O2:0E2B4  planet_scroll_window          move the window by (dx * 0x30, dy * 0x18) and load the new terrain    (Ghidra: planet_scroll_window)
 *   O2:0E35C  planet_scroll_to              scroll so that the map cell (x, y) is inside (planet_cmp3 clamps)  (planet_scroll_to)
 *   O2:0E3FA  planet_calc_visible_blocks    sizes and counts of the visible strips of the window blocks   (planet_calc_visible_blocks)
 *   O2:0E4E4  planet_draw_column_cells      one column of view cells from the terrain bytes            (planet_draw_column_cells)
 *   O2:0E540  planet_redraw_vertical_edge   redraw the strip left / right of the scroll                 (planet_redraw_vertical_edge)
 *   O2:0E66A  planet_draw_row_cells         one row of view cells                                      (planet_draw_row_cells)
 *   O2:0E6C2  planet_redraw_horizontal_edge redraw the strip above / below the scroll                  (planet_redraw_horizontal_edge)
 *   O2:0E7E4  gfx_clear_view_rect           scrscroll the view rectangle to background               (gfx_clear_view_rect)
 *   O2:0E848  planet_redraw_after_scroll    redraw the exposed strips after a scroll by (dx, dy) (not at zoom level 2)  (planet_redraw_after_scroll)
 *   O2:0E996  planet_draw_cells_span        draw a span of view cells from the terrain bytes            (planet_draw_cells_span)
 */
#include "sf.h"

extern WORD tv_x, tv_y;			/* D:BEA2 BEA4 */
extern WORD acrewin[][2];		/* D:9126 9128 */
extern BYTE scan_msg;			/* D:9147 */
extern BYTE viewmode;			/* D:C37E */
extern BYTE viewdim[3][2];		/* D:911A */
extern BYTE cellsize[3][2];		/* D:9120 */
extern BYTE *acrecache;			/* D:C37A */

extern WORD cmp3(), min();
extern UBYTE *terrainptr();
extern VOID planet_scanning_msg(), planet_load_diagonal(), planet_load_horizontal(), planet_load_vertical();
extern VOID gfx_fill_cell(), planet_draw_objects(), setshow(), scrlrec();
extern VOID planet_contour_vertical(), planet_contour_horizontal();
extern WORD elev_color();

VOID planet_scroll_window(dx, dy)
WORD dx, dy;
{
	WORD ox;
	WORD oy;

	if (dx || dy) {
		ox = acrewin[0][0];
		oy = acrewin[0][1];
		acrewin[0][0] += dx * 0x30;
		acrewin[0][1] += dy * 0x18;
		if (acrewin[0][1] < 0)
			acrewin[0][1] += 0x480;
		if (acrewin[0][1] >= 0x480)
			acrewin[0][1] -= 0x480;
		if (scan_msg)
			planet_scanning_msg();
		if (dx) {
			if (dy)
				planet_load_diagonal(ox, oy, dx, dy);
			else
				planet_load_horizontal(ox, oy, dx);
		} else
			planet_load_vertical(ox, oy, dy);
	}
}

VOID planet_scroll_to(x, y)
WORD x, y;
{
	WORD sx;
	WORD sy;

	sx = cmp3(0, 0x60 - viewdim[viewmode][0], x - acrewin[0][0]);
	if (y < 0)
		y += 0x480;
	y -= acrewin[0][1];
	if ((sy = -cmp3(-0x44c, 0x44c, y)) == 0)
		sy = cmp3(0, 0x30 - viewdim[viewmode][1], y);
	planet_scroll_window(sx, sy);
}

VOID planet_calc_visible_blocks(x, y, ph, pw, nx, ny)
WORD x, y;
WORD *ph, *pw, *nx, *ny;
{
	WORD t;

	if ((t = x % 0x30) < 0)
		t += 0x30;
	*pw = 0x30 - t;
	if ((t = y % 0x18) < 0)
		t += 0x18;
	*ph = 0x18 - t;
	*ny = 1;
	*nx = 1;
	if (*pw < viewdim[viewmode][0])
		*nx = 2;
	if (*ph < viewdim[viewmode][1])
		*ny = 2;
	if (viewmode == 2) {
		if (*pw <= 13)
			*nx = 3;
		if (*ph <= 13)
			*ny = 3;
	}
	planet_scroll_to(x, y);
}

VOID planet_draw_column_cells(k, p)
WORD k;
UBYTE *p;
{
	WORD i;
	WORD n;

	n = viewdim[viewmode][0];
	for (i = 0; i < n; i++) {
		gfx_fill_cell(i, k, elev_color(*p));
		p += 0x30;
	}
}

VOID planet_redraw_vertical_edge(x, y, k, e, cnt, p)
WORD x, y;
WORD k;
WORD e;
WORD cnt;
UBYTE *p;
{
	WORD w;
	WORD h;
	WORD n;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	n = viewdim[viewmode][0];
	if (k) {
		y += k;
		p += k;
	}
	planet_draw_column_cells(k, p);
	planet_contour_vertical(k, p);
	k = cellsize[viewmode][1] * k + 0x1f44;
	planet_draw_objects(x, y, min(n, e), 1, 0x1f46, k, w, h, viewmode);
	if (cnt > 1)
		planet_draw_objects(x + e, y, n - e, 1, e * w + 0x1f46, k, w, h, viewmode);
}

VOID planet_draw_row_cells(k, p)
WORD k;
UBYTE *p;
{
	WORD i;
	WORD n;

	n = viewdim[viewmode][1];
	for (i = 0; i < n; i++)
		gfx_fill_cell(k, i, elev_color(*p++));
}

VOID planet_redraw_horizontal_edge(x, y, k, e, cnt, p)
WORD x, y;
WORD k;
WORD e;
WORD cnt;
UBYTE *p;
{
	WORD w;
	WORD h;
	WORD n;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	n = viewdim[viewmode][1];
	if (k) {
		x += k;
		p += k * 0x30;
	}
	planet_draw_row_cells(k, p);
	planet_contour_horizontal(k, p);
	planet_draw_objects(x, y, 1, min(e, n), k * w + 0x1f46, 0x1f44, w, h, viewmode);
	if (cnt > 1)
		planet_draw_objects(x, y + e, 1, n - e, k * w + 0x1f46, e * h + 0x1f44, w, h, viewmode);
}

VOID gfx_clear_view_rect(x, y)
WORD x, y;
{
	setshow(0);
	scrlrec(0x1f46, 0x1f44, 0x1f82, 0x1f8c, cellsize[viewmode][0] * x + 0xfa0,
	    cellsize[viewmode][1] * y + 0xfa0, 0);
}

VOID planet_redraw_after_scroll(dx, dy)
WORD dx, dy;
{
	WORD ph;
	WORD pw;
	WORD cx;
	WORD cy;
	WORD ny;
	WORD nx;
	WORD a;
	WORD b;
	UBYTE *p;

	if (viewmode == 2)
		return;
	gfx_clear_view_rect(dx, dy);
	nx = viewdim[viewmode][0];
	ny = viewdim[viewmode][1];
	a = (dx + 1 >> 1) ? nx - 1 : 0;
	b = (dy + 1 >> 1) ? ny - 1 : 0;
	cx = tv_x - nx / 2;
	cy = tv_y - ny / 2;
	if (cy < 0)
		cy += 0x480;
	if (cy >= 0x480)
		cy -= 0x480;
	planet_calc_visible_blocks(cx, cy, &ph, &pw, &nx, &ny);
	setshow(0);
	p = terrainptr(cx, cy);
	if (dx)
		planet_redraw_horizontal_edge(cx, cy, a, ph, ny, p);
	if (dy)
		planet_redraw_vertical_edge(cx, cy, b, pw, nx, p);
	setshow(-1);
}

VOID planet_draw_cells_span(p, nj, ni, x0, y0)
UBYTE *p;
WORD nj, ni;
WORD x0, y0;
{
	WORD i;
	WORD j;
	WORD step;
	UBYTE *q;

	step = p < (UBYTE *) acrecache + 0x1200 ? 0x30 : 0x18;
	for (j = 0; j < nj; j++) {
		q = p;
		for (i = 0; i < ni; i++)
			gfx_fill_cell(x0 + j, y0 + i, elev_color(*q++));
		p += step;
	}
}
