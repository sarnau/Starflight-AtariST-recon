/*
 * gfx_ellb.c - the ellipse outline: integer rasterizer (four pixels per step), its front end, and the small min/max store helper.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xE22E..0xE716 (1256 bytes).
 *
 *   C:0E22E  gfx_draw_ellipse(ry, rx, cy, cx, color)  the same midpoint algorithm as gfx_fill_ellipse, but only the outline is
 *            plotted, pixel by pixel with gfx_ellipse_plot4 (the two extreme points of the centre row are plotted first, in
 *            region 2 the plot comes before the step)                                     (Ghidra: gfx_ellipse_raster_b)
 *   C:0E682  gfx_draw_ellipse_v(cy, cx, ry, rx, color)  front end as gfx_fill_ellipse_v                                  (gfx_ellipse_v2)
 *   C:0E6E2  lib_order_pair(a, b, va, vb, pmin, pmax)  if a < b: *pmin = va, *pmax = vb; else the other way round  (lib_order_pair)
 */
#include "sf.h"
#include "gfx.h"
#include "txt.h"

extern VOID gfx_ellipse_plot4();
extern VOID gfx_draw_ellipse();

VOID gfx_draw_ellipse(ry, rx, cy, cx, color)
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
	LONG rxry2x2;
	LONG xterm;
	LONG yterm;
	LONG d1;
	LONG d2;
	LONG xyterm;
	BYTE topout;
	BYTE botout;
	BYTE allout;
	WORD ytop;
	WORD ybot;
	WORD c1;
	register WORD x;
	register WORD y;
	register WORD left;
	register WORD right;

	right = cx + rx;
	left = cx - rx;
	if (right >= cliplft && left < cliprgt && cy - ry < clipbot && cy + ry >= cliptop) {
		if (rx > 0 && ry > 0) {
			x = rx;
			y = 0;
			allout = 0;
			botout = 0;
			topout = 0;
			rx2 = (LONG) rx * rx;
			rx2x2 = rx2 + rx2;
			rx2x4 = rx2x2 + rx2x2;
			ry2 = (LONG) ry * ry;
			ry2x2 = ry2 + ry2;
			ry2x4 = ry2x2 + ry2x2;
			rxry2x2 = (LONG) rx * ry2x2;
			xterm = rxry2x2 + rxry2x2;
			yterm = 0;
			d1 = rx2x2 - rxry2x2 + (ry2 >> 1);
			d2 = (rx2 >> 1) - rxry2x2 - rxry2x2 + ry2x2;
			c1 = cy + 1;
			clprec(cy, right, c1, right + 1, color);
			clprec(cy, left, c1, left + 1, color);
			y--;
			yterm -= rx2x4;
			if (d1 < 0) {
				d1 += rx2x2 - yterm;
				d2 -= yterm;
			} else {
				x--;
				xterm -= ry2x4;
				xyterm = xterm + yterm;
				d1 += rx2x2 - xyterm;
				d2 += ry2x2 - xyterm;
			}
			while (d2 < 0) {
				ybot = cy - y;
				ytop = cy + y;
				right = cx + x;
				left = cx - x;
				if (right < cliplft || left >= cliprgt) {
					allout = -1;
					break;
				}
				if (!botout) {
					if (ybot >= clipbot)
						botout = -1;
				} else if (topout) {
					allout = -1;
					break;
				}
				if (!topout && ytop < cliptop)
					topout = -1;
				gfx_ellipse_plot4(x, y, cx, cy, ytop, ybot, left, right, topout, botout, color);
				y--;
				yterm -= rx2x4;
				if (d1 < 0) {
					d1 += rx2x2 - yterm;
					d2 -= yterm;
				} else {
					x--;
					xterm -= ry2x4;
					xyterm = xterm + yterm;
					d1 += rx2x2 - xyterm;
					d2 += ry2x2 - xyterm;
				}
			}
			if (!allout) {
				do {
					ybot = cy - y;
					ytop = cy + y;
					right = cx + x;
					left = cx - x;
					if (right < cliplft || left >= cliprgt) {
						allout = -1;
						break;
					}
					if (!botout) {
						if (ybot >= clipbot)
							botout = -1;
					} else if (topout) {
						allout = -1;
						break;
					}
					if (!topout && ytop < cliptop)
						topout = -1;
					gfx_ellipse_plot4(x, y, cx, cy, ytop, ybot, left, right, topout, botout, color);
					x--;
					xterm -= ry2x4;
					if (d2 < 0) {
						y--;
						yterm -= rx2x4;
						d2 += ry2x2 - xterm - yterm;
					} else
						d2 += ry2x2 - xterm;
				} while (x >= 0);
				if (!allout) {
					ybot = cy - y;
					ytop = cy + y;
					c1 = cx + 1;
					clprec(ytop, cx, ytop + 1, c1, color);
					clprec(ybot, cx, ybot + 1, c1, color);
				}
			}
		} else if (ry == 0)
			clprec(cy, cx - rx, cy + 1, cx + rx + 1, color);
		else
			clprec(cy - ry, cx, cy + ry + 1, cx + 1, color);
	}
}

VOID gfx_draw_ellipse_v(cy, cx, ry, rx, color)
WORD cy;
WORD cx;
WORD ry;
WORD rx;
WORD color;
{
	scalexy(cy, cx, &cy, &cx);
	scalrel(cy, cx, ry, rx, &ry, &rx);
	gfx_draw_ellipse(ry - cy, rx - cx, cy, cx, color);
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
