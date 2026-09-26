/*
 * gfx_ellb.c - integer ellipse rasterizer, variant B (four pixels per step), its front end, and the small min/max store helper.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xE22E..0xE716 (1256 bytes).
 *
 *   C:0E22E  gfx_ellipse_raster_b(ry, rx, cy, cx, color)  the same midpoint algorithm as gfx_ellipse_raster_a, but the outline is
 *            plotted pixel by pixel with gfx_ellipse_plot4_a (the two extreme points of the centre row are plotted first, in
 *            region 2 the plot comes before the step)                                     (Ghidra: gfx_ellipse_raster_b)
 *   C:0E682  gfx_ellipse_v2(y0, x0, y1, x1, color)  front end as gfx_ellipse_v                                  (gfx_ellipse_v2)
 *   C:0E6E2  lib_order_pair(a, b, va, vb, pmin, pmax)  if a < b: *pmin = va, *pmax = vb; else the other way round  (lib_order_pair)
 */
#include "sf.h"

extern WORD clip_top;			/* D:C372 */
extern WORD clip_bottom;		/* D:C374 */
extern WORD clip_left;			/* D:C376 */
extern WORD clip_right;			/* D:C378 */

extern VOID clprec(), scalexy(), scalewh();
extern VOID gfx_ellipse_plot4_a();
extern VOID gfx_ellipse_raster_b();

VOID gfx_ellipse_raster_b(ry, rx, cy, cx, color)
WORD ry;
WORD rx;
WORD cy;
WORD cx;
WORD color;
{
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
	WORD cy1;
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
			cy1 = cy + 1;
			clprec(cy, right, cy1, right + 1, color);
			clprec(cy, left, cy1, left + 1, color);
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
				gfx_ellipse_plot4_a(x, y, cx, cy, yl, yr, left, right, top, bot, color);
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
				do {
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
					gfx_ellipse_plot4_a(x, y, cx, cy, yl, yr, left, right, top, bot, color);
					x--;
					t2 -= ry2x4;
					if (d2 < 0) {
						y--;
						t3 -= rx2x4;
						d2 += ry2x2 - t2 - t3;
					} else
						d2 += ry2x2 - t2;
				} while (x >= 0);
				if (!stop) {
					yr = cy - y;
					yl = cy + y;
					cy1 = cx + 1;
					clprec(yl, cx, yl + 1, cy1, color);
					clprec(yr, cx, yr + 1, cy1, color);
				}
			}
		} else if (ry == 0)
			clprec(cy, cx - rx, cy + 1, cx + rx + 1, color);
		else
			clprec(cy - ry, cx, cy + ry + 1, cx + 1, color);
	}
}

VOID gfx_ellipse_v2(y0, x0, y1, x1, color)
WORD y0;
WORD x0;
WORD y1;
WORD x1;
WORD color;
{
	scalexy(y0, x0, &y0, &x0);
	scalewh(y0, x0, y1, x1, &y1, &x1);
	gfx_ellipse_raster_b(y1 - y0, x1 - x0, y0, x0, color);
}

VOID lib_order_pair(a, b, va, vb, pmin, pmax)
WORD a;
WORD b;
WORD va;
WORD vb;
WORD *pmin;
WORD *pmax;
{
	if (a < b) {
		*pmin = va;
		*pmax = vb;
	} else {
		*pmin = vb;
		*pmax = va;
	}
}
