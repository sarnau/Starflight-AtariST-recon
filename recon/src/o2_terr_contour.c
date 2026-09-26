/*
 * o2_terr_contour.c - drawing the terrain view (zoom level 0): cell colours, elevation contour lines and block borders.
 *
 * Original: O02.OVL code, O2:0xD5A8..0xDE84 (2268 bytes, no strings).  The terrain window is a byte array with 0x30 (48) bytes per
 * column; a cell's elevation byte is turned into a level 0..7 (planet_elev_to_level) and each level has a palette colour
 * (planet_level_color).  Contours are one-cell-wide line segments along the cell edges where neighbouring levels differ.
 * D:D424 / D:D426 hold the size of a view cell in device pixels (for the segments).
 *
 *   O2:0D5A8  gfx_draw_contour_segment  fill a thin rectangle on one edge of a cell (dir bit 1 / 0 = far side)     (Ghidra: gfx_draw_contour_segment)
 *   O2:0D658  planet_edge_mask          which edges of a 2x2 block carry a contour (1 2 4 8, diagonals 6 and 9)     (planet_edge_mask)
 *   O2:0D6F8  gfx_draw_contour_edges    the segments for the mask bits of a 2x2 block                           (gfx_draw_contour_edges)
 *   O2:0D78A  planet_contour_horizontal contours along one row of the window (zoom level 0 only)               (planet_contour_horizontal)
 *   O2:0D8F4  planet_contour_vertical   contours along one column                                            (planet_contour_vertical)
 *   O2:0DA42  planet_contour_block      contours of the whole window                                          (planet_contour_block)
 *   O2:0DB52  planet_draw_block_borders borders of one cell against its four neighbours                       (planet_draw_block_borders)
 *   O2:0DD04  gfx_fill_cell             fill one view cell with a colour                                      (gfx_fill_cell)
 */
#include "sf.h"

extern BYTE viewmode;			/* D:C37E */
extern BYTE viewdim[3][2];		/* D:911A */
extern BYTE cellsize[3][2];		/* D:9120 */
extern WORD cell_px;			/* D:D424 */
extern WORD cell_py;			/* D:D426 */

extern WORD planet_elev_to_level(), planet_level_color();
extern VOID scalexy(), fillrec();
extern WORD planet_edge_mask();
extern VOID gfx_draw_contour_edges(), gfx_draw_contour_segment();

VOID gfx_draw_contour_segment(x, y, colour, dir)
WORD x, y;
WORD colour;
WORD dir;
{
	WORD sy;
	WORD sx;

	colour = planet_level_color(colour);
	scalexy(cellsize[viewmode][0] * x + 0x1f46, cellsize[viewmode][1] * y + 0x1f44, &sy, &sx);
	if (dir & 2)
		sy += 3 * cell_py;
	if (dir & 1)
		sx += 3 * cell_px;
	fillrec(sy, sx, sy + cell_py, sx + cell_px, colour);
}

WORD planet_edge_mask(a, b, c, d)
WORD a, b, c, d;
{
	BYTE ab;
	BYTE cd;

	ab = a == b;
	cd = c == d;
	if (!ab && !cd) {
		if (a == d)
			return 6;
		if (b == c)
			return 9;
	}
	if (a == c) {
		if (cd) {
			if (!ab)
				return 2;
		} else if (ab)
			return 8;
	} else if (b == d) {
		if (cd)
			return 1;
		else if (ab)
			return 4;
	}
	return 0;
}

VOID gfx_draw_contour_edges(x, y, mask, c1, c2)
WORD x, y;
WORD mask;
WORD c1, c2;
{
	if (mask & 1)
		gfx_draw_contour_segment(x - 1, y - 1, c2, 3);
	else if (mask & 2)
		gfx_draw_contour_segment(x - 1, y, c1, 2);
	if (mask & 4)
		gfx_draw_contour_segment(x, y - 1, c1, 1);
	else if (mask & 8)
		gfx_draw_contour_segment(x, y, c2, 0);
}

VOID planet_contour_horizontal(x, p)
WORD x;
UBYTE *p;
{
	WORD i;
	WORD m1;
	WORD m2;
	WORD n;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	WORD e;
	WORD f;
	UBYTE *p2;
	UBYTE *p3;

	if (viewmode)
		return;
	n = viewdim[0][1];
	p -= 0x30;
	p2 = p + 0x30;
	p3 = p2 + 0x30;
	a = planet_elev_to_level(*p);
	c = planet_elev_to_level(*p2);
	e = planet_elev_to_level(*p3);
	for (i = 1; i < n; i++) {
		p++;
		p2++;
		p3++;
		b = planet_elev_to_level(*p);
		d = planet_elev_to_level(*p2);
		f = planet_elev_to_level(*p3);
		m1 = planet_edge_mask(a, b, c, d) & 0xc;
		m2 = planet_edge_mask(c, d, e, f) & 3;
		if (m1)
			gfx_draw_contour_edges(x, i, m1, a, b);
		if (m2)
			gfx_draw_contour_edges(x + 1, i, m2, c, d);
		a = b;
		c = d;
		e = f;
	}
}

VOID planet_contour_vertical(x, p)
WORD x;
UBYTE *p;
{
	WORD i;
	WORD m1;
	WORD m2;
	WORD n;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	WORD e;
	WORD f;

	if (viewmode)
		return;
	n = viewdim[0][0];
	p--;
	a = planet_elev_to_level(p[0]);
	b = planet_elev_to_level(p[1]);
	e = planet_elev_to_level(p[2]);
	for (i = 1; i < n; i++) {
		p += 0x30;
		c = planet_elev_to_level(p[0]);
		d = planet_elev_to_level(p[1]);
		f = planet_elev_to_level(p[2]);
		m1 = planet_edge_mask(a, b, c, d) & 0xa;
		m2 = planet_edge_mask(b, e, d, f) & 5;
		if (m1)
			gfx_draw_contour_edges(i, x, m1, a, b);
		if (m2)
			gfx_draw_contour_edges(i, x + 1, m2, b, e);
		a = c;
		b = d;
		e = f;
	}
}

VOID planet_contour_block(p)
UBYTE *p;
{
	WORD i;
	WORD j;
	WORD m;
	WORD nx;
	WORD ny;
	WORD a;
	WORD b;
	WORD c;
	WORD d;
	UBYTE *q1;
	UBYTE *q2;

	if (viewmode)
		return;
	nx = viewdim[0][0];
	ny = viewdim[0][1];
	for (i = 1; i < nx; i++) {
		q1 = p;
		q2 = q1 + 0x30;
		a = planet_elev_to_level(*q1);
		c = planet_elev_to_level(*q2);
		for (j = 1; j < ny; j++) {
			q1++;
			q2++;
			b = planet_elev_to_level(*q1);
			d = planet_elev_to_level(*q2);
			m = planet_edge_mask(a, b, c, d);
			if (m)
				gfx_draw_contour_edges(i, j, m, a, b);
			a = b;
			c = d;
		}
		p += 0x30;
	}
}

VOID planet_draw_block_borders(x, y, p)
WORD x, y;
UBYTE *p;
{
	WORD nw;
	WORD l;
	WORD u;
	WORD cur;
	WORD d;
	WORD r;
	WORD se;
	BYTE hasl;
	BYTE hasr;

	if (viewmode)
		return;
	nw = -1;
	l = -2;
	u = -4;
	d = -6;
	r = -8;
	se = -9;
	cur = planet_elev_to_level(*p);
	hasl = x != 0;
	hasr = viewdim[0][0] != x;
	if (y) {
		u = planet_elev_to_level(p[-1]);
		if (hasl)
			nw = planet_elev_to_level(p[-0x31]);
	}
	if (viewdim[0][1] - 1 != y) {
		d = planet_elev_to_level(p[1]);
		if (hasr)
			se = planet_elev_to_level(p[0x31]);
	}
	if (hasl)
		l = planet_elev_to_level(p[-0x30]);
	if (hasr)
		r = planet_elev_to_level(p[0x30]);
	if (l == u && cur != nw)
		gfx_draw_contour_segment(x, y, l, 0);
	if (d == r && cur != se)
		gfx_draw_contour_segment(x, y, r, 3);
	if (l == d)
		gfx_draw_contour_segment(x, y, l, 1);
	if (u == r)
		gfx_draw_contour_segment(x, y, r, 2);
}

VOID gfx_fill_cell(x, y, colour)
WORD x, y;
WORD colour;
{
	WORD w;
	WORD h;
	WORD px;
	WORD py;

	w = cellsize[viewmode][0];
	h = cellsize[viewmode][1];
	px = x * w + 0x1f46;
	py = y * h + 0x1f44;
	fillrec(px, py, px + w, py + h, colour);
}
