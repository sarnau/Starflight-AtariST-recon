/*
 * gfx_quad.c - filled quadrilateral given by four vertices in virtual (logical) coordinates.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xD60E..0xDC7C (1646 bytes, one function).
 *
 *   C:0D60E  gfx_fill_quad_v(y0, x0, y1, x1, y2, x2, y3, x3, color)  scale the four vertices to pixels (scalexy), find the topmost
 *            vertex s and walk the outline t0..t3 = s, s+1, s+2, s+3 (mod 4); the left edge goes t0 -> t3 (-> t2), the right edge
 *            t0 -> t1 (-> t2); the edge arrays left[] / right[] are filled by gfx_edge_trace and the bands between vertex
 *            heights by gfx_fill_scanlines.  Degenerate cases: three vertices on one scanline is a horizontal line (drwline).
 *                                                                                (Ghidra: gfx_fill_quad_v)
 * The left/right arrays hold 155 words each.  Nothing is drawn when the top vertex is at or below the clip bottom.
 */
#include "sf.h"

struct pt {
	WORD x;
	WORD y;
};

extern WORD clip_bottom;		/* D:C374 */

extern VOID scalexy(), drwline();
extern WORD max16(), min16();
extern VOID gfx_edge_trace();
extern WORD gfx_fill_scanlines();

VOID gfx_fill_quad_v(y0, x0, y1, x1, y2, x2, y3, x3, color)
WORD y0;
WORD x0;
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD y3;
WORD x3;
WORD color;
{
	struct pt pt[4];
	WORD i0;
	WORD i1;
	WORD i2;
	WORD i3;
	WORD n1;
	WORD n2;
	WORD y;
	WORD s;
	struct pt *p0;
	struct pt *p1;
	struct pt *p2;
	struct pt *p3;
	WORD left[155];
	WORD right[155];
	register WORD t0;
	register WORD t1;
	register WORD t2;
	register WORD t3;

	scalexy(y0, x0, &y0, &x0);
	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	scalexy(y3, x3, &y3, &x3);
	pt[0].x = x0;
	pt[0].y = y0;
	pt[1].x = x1;
	pt[1].y = y1;
	pt[2].x = x2;
	pt[2].y = y2;
	pt[3].x = x3;
	pt[3].y = y3;
	if (y1 < y0) {
		if (y2 < y1) {
			if (y3 < y2)
				s = 3;
			else
				s = 2;
		} else {
			if (y3 < y1)
				s = 3;
			else
				s = 1;
		}
	} else {
		if (y2 < y0) {
			if (y3 < y2)
				s = 3;
			else
				s = 2;
		} else {
			if (y3 <= y0)
				s = 3;
			else
				s = 0;
		}
	}
	i0 = s % 4;
	i1 = (s + 1) % 4;
	i2 = (s + 2) % 4;
	i3 = (s + 3) % 4;
	t0 = pt[i0].y;
	if (t0 < clip_bottom) {
		t1 = pt[i1].y;
		t2 = pt[i2].y;
		t3 = pt[i3].y;
		p0 = &pt[i0];
		p1 = &pt[i1];
		p2 = &pt[i2];
		p3 = &pt[i3];
		if (t0 == t1) {
			if (t2 == t1) {
				drwline(t0, min16(min16(x0, x1), min16(x2, x3)), t0, max16(max16(x0, x1), max16(x2, x3)), color);
			} else {
				gfx_edge_trace(-1, left, p0, p3, -1);
				gfx_edge_trace(0, right, p1, p2, -1);
				y = t0;
				if (t3 > t2) {
					n1 = t2 - t1 + 1;
					y = gfx_fill_scanlines(0, 1, 0, n1, left, right, y, color);
					gfx_edge_trace(0, right, p2, p3, 0);
					n2 = t3 - t2;
					gfx_fill_scanlines(-1, 1, n1, n2, left, right, y, color);
				} else {
					n1 = t3 - t0 + 1;
					y = gfx_fill_scanlines(0, 1, 0, n1, left, right, y, color);
					if (t2 > t3) {
						gfx_edge_trace(-1, left, p2, p3, 0);
						n2 = t2 - t3;
						gfx_fill_scanlines(1, 1, n1, n2, left, right, y, color);
					}
				}
			}
		} else {
			gfx_edge_trace(-1, left, p0, p3, -1);
			gfx_edge_trace(0, right, p0, p1, -1);
			y = t0;
			if (t3 > t1) {
				n1 = t1 - t0 + 1;
				y = gfx_fill_scanlines(0, 1, 0, n1, left, right, y, color);
				gfx_edge_trace(0, right, p1, p2, 0);
				if (t2 > t3) {
					n2 = t3 - t1;
					y = gfx_fill_scanlines(-1, 1, n1, n2, left, right, y, color);
					gfx_edge_trace(-1, left, p2, p3, 0);
					n1 = t2 - t3;
					gfx_fill_scanlines(1, 1, n2, n1, left, right, y, color);
				} else {
					gfx_edge_trace(0, right, p1, p2, 0);
					n2 = t2 - t1;
					y = gfx_fill_scanlines(-1, 1, n1, n2, left, right, y, color);
					if (t3 > t2) {
						gfx_edge_trace(0, right, p2, p3, 0);
						n2 += n1;
						n1 = t3 - t2;
						gfx_fill_scanlines(-1, 1, n2, n1, left, right, y, color);
					}
				}
			} else {
				n1 = t3 - t0 + 1;
				y = gfx_fill_scanlines(0, 1, 0, n1, left, right, y, color);
				gfx_edge_trace(-1, left, p3, p2, 0);
				if (t2 > t1) {
					n2 = t1 - t3;
					y = gfx_fill_scanlines(1, 1, n1, n2, left, right, y, color);
					gfx_edge_trace(0, right, p1, p2, 0);
					n1 = t2 - t1;
					gfx_fill_scanlines(-1, 1, n2, n1, left, right, y, color);
				} else {
					n2 = t2 - t3;
					y = gfx_fill_scanlines(1, 1, n1, n2, left, right, y, color);
					if (t1 > t2) {
						gfx_edge_trace(-1, left, p2, p1, 0);
						n2 += n1;
						n1 = t1 - t2;
						gfx_fill_scanlines(1, 1, n2, n1, left, right, y, color);
					}
				}
			}
		}
	}
}
