/*
 * gfx_eplot.c - the plot helpers of the ellipse rasterizers: four symmetric pixels, or two symmetric horizontal spans.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xDC7C..0xDD84 (264 bytes).
 *
 *   C:0DC7C  gfx_ellipse_plot4  gfx_ellipse_plot4(x, y, cx, cy, ytop, ybot, xl, xr, topout, botout, color): the four pixels
 *            (cy+y, cx+x) (cy+y, cx-x) (cy-y, cx+x) (cy-y, cx-x), y <= 0; `topout' / `botout' (bytes) skip the pair at row
 *            ytop / ybot (rows outside the clip); (ytop, ybot, xl, xr) are the precomputed cy+y, cy-y, cx-x, cx+x         (Ghidra: gfx_ellipse_plot4_a)
 *   C:0DD24  gfx_ellipse_span2  gfx_ellipse_span2(ytop, ybot, xl, xr, topout, botout, color): the spans xl..xr at rows ytop and ybot,
 *            each unless its flag is set                                                                   (gfx_ellipse_plot4_b)
 * Both draw with clprec (the clipped rectangle fill of drwline.c).
 */
#include "sf.h"
#include "gfx.h"

VOID gfx_ellipse_plot4(x, y, cx, cy, ytop, ybot, xl, xr, topout, botout, color)
WORD x;
WORD y;
WORD cx;
WORD cy;
WORD ytop;
WORD ybot;
WORD xl;
WORD xr;
BYTE topout;
BYTE botout;
WORD color;
{
	WORD cy1;
	WORD xr1;
	register WORD cx1;
	register WORD ybot1;
	register WORD xl1;
	register WORD ytop1;

	cx1 = cx + 1;
	cy1 = cy + 1;
	xr1 = x + cx1;
	xl1 = cx1 - x;
	if (!topout) {
		ytop1 = y + cy1;
		clprec(ytop, xr, ytop1, xr1, color);
		clprec(ytop, xl, ytop1, xl1, color);
	}
	if (!botout) {
		ybot1 = cy1 - y;
		clprec(ybot, xr, ybot1, xr1, color);
		clprec(ybot, xl, ybot1, xl1, color);
	}
}

VOID gfx_ellipse_span2(ytop, ybot, xl, xr, topout, botout, color)
register WORD ytop;
register WORD ybot;
WORD xl;
register WORD xr;
WORD topout;
WORD botout;
WORD color;
{
	register WORD xr1;

	xr1 = xr + 1;
	if (!topout)
		clprec(ytop, xl, ytop + 1, xr1, color);
	if (!botout)
		clprec(ybot, xl, ybot + 1, xr1, color);
}
