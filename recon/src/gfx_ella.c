/*
 * gfx_ella.c - the filled ellipse: integer rasterizer (horizontal spans) and its logical-coordinate front end.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xDD84..0xE1CE + 0xE1CE..0xE22E (1194 bytes).
 *
 *   C:0DD84  gfx_fill_ellipse(ry, rx, cy, cx, color)  filled midpoint ellipse (decision variables in 32 bits, 4*a^2, 4*b^2 ...):
 *            first the centre row, then region 1 (x steps slowly) drawing whole horizontal spans with gfx_ellipse_span2, then
 *            region 2 in x-decreasing order (one span per row, half-width halfw); everything is clipped to the clip rectangle
 *            D:C372..C378 (topout / botout: the upper / lower half has left the window, allout: the rest is outside);
 *            degenerate radii 0 give a line                                                                       (Ghidra: gfx_ellipse_raster_a)
 *   C:0E1CE  gfx_fill_ellipse_v(cy, cx, ry, rx, color)  centre in logical coordinates, radii as logical extents: scalexy the
 *            centre, scalrel for the pixel point centre + radius, then gfx_fill_ellipse with (ry - cy, rx - cx)   (gfx_ellipse_v)
 */
#include "sf.h"
#include "gfx.h"
#include "txt.h"

extern VOID gfx_ellipse_span2();
extern VOID gfx_fill_ellipse();

VOID gfx_fill_ellipse(ry, rx, cy, cx, color)
WORD ry;
WORD rx;
WORD cy;
WORD cx;
WORD color;
{
	WORD capl;
	WORD capr;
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
	WORD halfw;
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
			clprec(cy, left, cy + 1, right + 1, color);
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
				gfx_ellipse_span2(ytop, ybot, left, right, topout, botout, color);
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
				halfw = x;
				do {
					x--;
					xterm -= ry2x4;
					if (d2 < 0) {
						ybot = cy - y;
						ytop = cy + y;
						right = cx + halfw;
						left = cx - halfw;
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
						gfx_ellipse_span2(ytop, ybot, left, right, topout, botout, color);
						halfw = x;
						y--;
						yterm -= rx2x4;
						d2 += ry2x2 - xterm - yterm;
					} else
						d2 += ry2x2 - xterm;
				} while (x >= 0);
				if (!allout) {
					ybot = cy - y;
					ytop = cy + y;
					capl = cx - halfw;
					capr = cx + halfw + 1;
					if (!topout)
						clprec(ytop, capl, ytop + 1, capr, color);
					if (!botout)
						clprec(ybot, capl, ybot + 1, capr, color);
				}
			}
		} else if (ry == 0)
			clprec(cy, cx - rx, cy + 1, cx + rx + 1, color);
		else
			clprec(cy - ry, cx, cy + ry + 1, cx + 1, color);
	}
}

VOID gfx_fill_ellipse_v(cy, cx, ry, rx, color)
WORD cy;
WORD cx;
WORD ry;
WORD rx;
WORD color;
{
	scalexy(cy, cx, &cy, &cx);
	scalrel(cy, cx, ry, rx, &ry, &rx);
	gfx_fill_ellipse(ry - cy, rx - cx, cy, cx, color);
}
