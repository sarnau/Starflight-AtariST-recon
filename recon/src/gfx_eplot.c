/*
 * gfx_eplot.c - the plot helpers of the ellipse rasterizers: four symmetric pixels, or two symmetric horizontal spans.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xDC7C..0xDD84 (264 bytes).
 *
 *   C:0DC7C  gfx_ellipse_plot4_a  gfx_ellipse_plot4_a(x, y, cx, cy, yr, yl, xl, xr, top, bot, color): the four pixels
 *            (cy+y, cx+x) (cy+y, cx-x) (cy-y, cx+x) (cy-y, cx-x); `top' / `bot' (bytes) skip the pair at row yr / yl
 *            (rows outside the clip); (yr, yl, xl, xr) are the precomputed cy+y, cy-y, cx-x, cx+x         (Ghidra: gfx_ellipse_plot4_a)
 *   C:0DD24  gfx_ellipse_plot4_b  gfx_ellipse_plot4_b(yr, yl, xl, xr, top, bot, color): the spans xl..xr at rows yr and yl,
 *            each unless its flag is set                                                                   (gfx_ellipse_plot4_b)
 * Both draw with clprec (the clipped rectangle fill of drwline.c).
 */
#include "sf.h"

extern VOID clprec();

VOID gfx_ellipse_plot4_a(x, y, cx, cy, yr, yl, xl, xr, top, bot, color)
WORD x;
WORD y;
WORD cx;
WORD cy;
WORD yr;
WORD yl;
WORD xl;
WORD xr;
BYTE top;
BYTE bot;
WORD color;
{
	WORD cy1;
	WORD right;
	register WORD cx1;
	register WORD yt;
	register WORD left;
	register WORD yb;

	cx1 = cx + 1;
	cy1 = cy + 1;
	right = x + cx1;
	left = cx1 - x;
	if (!top) {
		yb = y + cy1;
		clprec(yr, xr, yb, right, color);
		clprec(yr, xl, yb, left, color);
	}
	if (!bot) {
		yt = cy1 - y;
		clprec(yl, xr, yt, right, color);
		clprec(yl, xl, yt, left, color);
	}
}

VOID gfx_ellipse_plot4_b(yr, yl, xl, xr, top, bot, color)
register WORD yr;
register WORD yl;
WORD xl;
register WORD xr;
WORD top;
WORD bot;
WORD color;
{
	register WORD yr1;

	yr1 = xr + 1;
	if (!top)
		clprec(yr, xl, yr + 1, yr1, color);
	if (!bot)
		clprec(yl, xl, yl + 1, yr1, color);
}
