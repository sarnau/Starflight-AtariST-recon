/*
 * gfx_tri.c - the filled triangle in virtual coordinates.
 * Starflight specific; uses gfx_edge_trace / gfx_fill_scanlines (gfx_edge.c, gfx_fill.c) and lib_order_pair (C:E6E2).
 *
 * Original: STARFLT.AGO hunk 0, C:0xE716..0xED88 (1650 bytes, one function).
 *
 *   C:0E716  filltri   filltri(y0, x0, y1, x1, y2, x2, colour): scale the three vertices to screen
 *            coordinates, sort them by y (a = top, b / c the other two, ordered so the edge a-c runs on the left side:
 *            cross product
 *            test and swap), then trace the edge a-c into left[], a-b into right[] and fill scanline runs with
 *            gfx_fill_scanlines;
 *            for the middle vertex on the other side the second half retraces the lower edge.  A triangle with all
 *            vertices on one
 *            scanline is a single horizontal line (drwline from the minimum to the maximum x).  Nothing is drawn when the top
 *            vertex lies below the clip rectangle (clipbot, D:C374).
 * lib_order_pair(a, b, c, d, &p, &q): if (a < b) { *p = c; *q = d; } else { *p = d; *q = c; }
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"



VOID filltri(y0, x0, y1, x1, y2, x2, colour)
WORD y0, x0, y1, x1, y2, x2, colour;
{
	struct pt p[3];
	WORD a, b, c, tmp, n1, n2, y;
	struct pt *pa, *pb, *pc;
	WORD dy_ab, dx_ba, dy_bc, dx_cb, dx_ca, dy_ac;
	WORD left[155], right[155];
	register WORD ya, yb, yc;

	scalexy(y0, x0, &y0, &x0);
	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	p[0].x = x0;
	p[0].y = y0;
	p[1].x = x1;
	p[1].y = y1;
	p[2].x = x2;
	p[2].y = y2;
	if (y0 < y1) {
		if (y0 < y2) {
			a = 0;
			lib_order_pair(x1, x2, 1, 2, &c, &b);
		} else if (y2 < y0) {
			a = 2;
			lib_order_pair(x0, x1, 0, 1, &c, &b);
		} else {
			lib_order_pair(y0, y2, 0, 2, &a, &b);
			c = 1;
		}
	} else if (y1 < y0) {
		if (y1 < y2) {
			a = 1;
			lib_order_pair(x0, x2, 0, 2, &c, &b);
		} else if (y2 < y1) {
			a = 2;
			lib_order_pair(x0, x1, 0, 1, &c, &b);
		} else {
			lib_order_pair(y2, y1, 2, 1, &a, &b);
			c = 0;
		}
	} else if (y2 < y0) {
		a = 2;
		lib_order_pair(y1, y0, 1, 0, &b, &c);
	} else {
		lib_order_pair(y1, y0, 1, 0, &a, &b);
		c = 2;
	}
	if (p[a].y != p[b].y) {
		if (p[b].x < p[a].x && p[c].x < p[a].x) {
			dy_bc = p[c].y;
			dy_bc -= p[b].y;
			dx_cb = p[b].x;
			dx_cb -= p[c].x;
			dy_ab = p[b].y;
			dy_ab -= p[a].y;
			dx_ba = p[a].x;
			dx_ba -= p[b].x;
			if (dy_ab * dx_cb < dy_bc * dx_ba) {
				tmp = b;
				b = c;
				c = tmp;
			}
		} else if (p[b].x > p[a].x && p[c].x > p[a].x) {
			dy_bc = p[c].y;
			dy_bc -= p[b].y;
			dx_cb = p[b].x;
			dx_cb -= p[c].x;
			dy_ac = p[c].y;
			dy_ac -= p[a].y;
			dx_ca = p[a].x;
			dx_ca -= p[c].x;
			if (dy_ac * dx_cb < dy_bc * dx_ca) {
				tmp = b;
				b = c;
				c = tmp;
			}
		}
	}
	ya = p[a].y;
	if (ya < clipbot) {
		yb = p[b].y;
		yc = p[c].y;
		pa = p + a;
		pb = p + b;
		pc = p + c;
		if (ya == yb) {
			if (yb == yc) {
				drwline(ya, min(min(x0, x1), x2), ya, max(max(x0, x1), x2), colour);
			} else {
				gfx_edge_trace(-1, left, pa, pc, -1);
				gfx_edge_trace(0, right, pb, pc, -1);
				y = ya;
				n1 = yc - ya + 1;
				gfx_fill_scanlines(FS_ALIGNED, 1, 0, n1, left, right, y, colour);
			}
		} else {
			gfx_edge_trace(-1, left, pa, pc, -1);
			gfx_edge_trace(0, right, pa, pb, -1);
			y = ya;
			if (yc > yb) {
				n1 = yb - ya + 1;
				y = gfx_fill_scanlines(FS_ALIGNED, 1, 0, n1, left, right, y, colour);
				gfx_edge_trace(0, right, pb, pc, 0);
				n2 = yc - yb;
				gfx_fill_scanlines(FS_LEFT_OFF, 1, n1, n2, left, right, y, colour);
			} else {
				n1 = yc - ya + 1;
				y = gfx_fill_scanlines(FS_ALIGNED, 1, 0, n1, left, right, y, colour);
				if (yb > yc) {
					gfx_edge_trace(-1, left, pb, pc, 0);
					n2 = yb - yc;
					gfx_fill_scanlines(FS_RIGHT_OFF, 1, n1, n2, left, right, y, colour);
				}
			}
		}
	}
}
