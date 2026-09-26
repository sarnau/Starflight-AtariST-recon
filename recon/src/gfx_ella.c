/*
 * gfx_ella.c - integer ellipse rasterizer, variant A (spans), and its logical-coordinate front end.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xDD84..0xE1CE + 0xE1CE..0xE22E (1194 bytes).
 *
 *   C:0DD84  gfx_ellipse_raster_a(ry, rx, cy, cx, color)  midpoint ellipse (decision variables in 32 bits, 4*a^2, 4*b^2 ...):
 *            first the centre row, then region 1 (x steps slowly) drawing whole horizontal spans with gfx_ellipse_plot4_b, then
 *            region 2 in x-decreasing order; everything is clipped to the clip rectangle D:C372..C378 (the flags top / bot /
 *            stop remember that the rows above/below the window or the whole ellipse were left); degenerate radii 0 give a
 *            line                                                                         (Ghidra: gfx_ellipse_raster_a)
 *   C:0E1CE  gfx_ellipse_v(y0, x0, y1, x1, color)  corner points in logical coordinates: scalexy, scalewh, then the rasterizer
 *            with the centre (y0, x0) and radii (y1 - y0, x1 - x0)                        (gfx_ellipse_v)
 */
#include "sf.h"

extern WORD clip_top;			/* D:C372 */
extern WORD clip_bottom;		/* D:C374 */
extern WORD clip_left;			/* D:C376 */
extern WORD clip_right;			/* D:C378 */

extern VOID clprec(), scalexy(), scalewh();
extern VOID gfx_ellipse_plot4_b();
extern VOID gfx_ellipse_raster_a();

VOID gfx_ellipse_raster_a(ry, rx, cy, cx, color)
WORD ry;
WORD rx;
WORD cy;
WORD cx;
WORD color;
{
	WORD a;
	WORD b;
	LONG rx2;
	LONG rx2x2;
	LONG rx2x4;
	LONG ry2;
	LONG ry2x2;
	LONG ry2x4;
	LONG t1;
	LONG t2;
	LONG t3;
	LONG d1;
	LONG d2;
	LONG t4;
	BYTE top;
	BYTE bot;
	BYTE stop;
	WORD yl;
	WORD yr;
	WORD xl;
	register WORD x;
	register WORD y;
	register WORD left;
	register WORD right;

	right = cx + rx;
	left = cx - rx;
	if (right >= clip_left && left < clip_right && cy - ry < clip_bottom && cy + ry >= clip_top) {
		if (rx > 0 && ry > 0) {
			x = rx;
			y = 0;
			stop = 0;
			bot = 0;
			top = 0;
			rx2 = (LONG) rx * rx;
			rx2x2 = rx2 + rx2;
			rx2x4 = rx2x2 + rx2x2;
			ry2 = (LONG) ry * ry;
			ry2x2 = ry2 + ry2;
			ry2x4 = ry2x2 + ry2x2;
			t1 = (LONG) rx * ry2x2;
			t2 = t1 + t1;
			t3 = 0;
			d1 = rx2x2 - t1 + (ry2 >> 1);
			d2 = (rx2 >> 1) - t1 - t1 + ry2x2;
			clprec(cy, left, cy + 1, right + 1, color);
			y--;
			t3 -= rx2x4;
			if (d1 < 0) {
				d1 += rx2x2 - t3;
				d2 -= t3;
			} else {
				x--;
				t2 -= ry2x4;
				t4 = t2 + t3;
				d1 += rx2x2 - t4;
				d2 += ry2x2 - t4;
			}
			while (d2 < 0) {
				yr = cy - y;
				yl = cy + y;
				right = cx + x;
				left = cx - x;
				if (right < clip_left || left >= clip_right) {
					stop = -1;
					break;
				}
				if (!bot) {
					if (yr >= clip_bottom)
						bot = -1;
				} else if (top) {
					stop = -1;
					break;
				}
				if (!top && yl < clip_top)
					top = -1;
				gfx_ellipse_plot4_b(yl, yr, left, right, top, bot, color);
				y--;
				t3 -= rx2x4;
				if (d1 < 0) {
					d1 += rx2x2 - t3;
					d2 -= t3;
				} else {
					x--;
					t2 -= ry2x4;
					t4 = t2 + t3;
					d1 += rx2x2 - t4;
					d2 += ry2x2 - t4;
				}
			}
			if (!stop) {
				xl = x;
				do {
					x--;
					t2 -= ry2x4;
					if (d2 < 0) {
						yr = cy - y;
						yl = cy + y;
						right = cx + xl;
						left = cx - xl;
						if (right < clip_left || left >= clip_right) {
							stop = -1;
							break;
						}
						if (!bot) {
							if (yr >= clip_bottom)
								bot = -1;
						} else if (top) {
							stop = -1;
							break;
						}
						if (!top && yl < clip_top)
							top = -1;
						gfx_ellipse_plot4_b(yl, yr, left, right, top, bot, color);
						xl = x;
						y--;
						t3 -= rx2x4;
						d2 += ry2x2 - t2 - t3;
					} else
						d2 += ry2x2 - t2;
				} while (x >= 0);
				if (!stop) {
					yr = cy - y;
					yl = cy + y;
					a = cx - xl;
					b = cx + xl + 1;
					if (!top)
						clprec(yl, a, yl + 1, b, color);
					if (!bot)
						clprec(yr, a, yr + 1, b, color);
				}
			}
		} else if (ry == 0)
			clprec(cy, cx - rx, cy + 1, cx + rx + 1, color);
		else
			clprec(cy - ry, cx, cy + ry + 1, cx + 1, color);
	}
}

VOID gfx_ellipse_v(y0, x0, y1, x1, color)
WORD y0;
WORD x0;
WORD y1;
WORD x1;
WORD color;
{
	scalexy(y0, x0, &y0, &x0);
	scalewh(y0, x0, y1, x1, &y1, &x1);
	gfx_ellipse_raster_a(y1 - y0, x1 - x0, y0, x0, color);
}
