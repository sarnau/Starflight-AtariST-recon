/*
 * gfx_fill.c - fill of one horizontal span, and the clipped scanline fill of a polygon from its left / right edge arrays.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xD3E0..0xD60E (558 bytes).
 *
 *   C:0D3E0  gfx_fill_span       fillrec(y, x0, y + 1, x1 + 1, color) when x0 <= x1                          (Ghidra: gfx_fill_span)
 *   C:0D41A  gfx_fill_scanlines  gfx_fill_scanlines(mode, i, off, end, left, right, y, color): for i..end fill scanline y from
 *                                left[i] to right[i] clipped to the clip rectangle D:C372..C378 (top, bottom, left, right);
 *                                mode 0: left[i], right[i]; -1: left[i + off], right[i]; else left[i], right[i + off];
 *                                scanlines above the clip top are skipped, the first one below the bottom ends the fill;
 *                                returns the next y                                                          (gfx_fill_scanlines)
 */
#include "sf.h"

extern WORD clip_top;			/* D:C372 */
extern WORD clip_bottom;		/* D:C374 */
extern WORD clip_left;			/* D:C376 */
extern WORD clip_right;			/* D:C378 */

extern VOID fillrec();
extern VOID gfx_fill_span();

VOID gfx_fill_span(x0, x1, y, color)
WORD x0;
WORD x1;
WORD y;
WORD color;
{
	if (x0 < x1 + 1)
		fillrec(y, x0, y + 1, x1 + 1, color);
}

WORD gfx_fill_scanlines(mode, i, off, end, left, right, y, color)
WORD mode;
register WORD i;
register WORD off;
register WORD end;
register WORD *left;
register WORD *right;
register WORD y;
WORD color;
{
	if (mode == 0) {
		while (i <= end) {
			if (y >= clip_top) {
				if (y < clip_bottom) {
					if (clip_left > left[i])
						left[i] = clip_left;
					if (clip_right <= right[i])
						right[i] = clip_right - 1;
					gfx_fill_span(left[i], right[i], y, color);
					y++;
					i++;
				} else
					break;
			} else {
				while (y < clip_top && i <= end) {
					y++;
					i++;
				}
			}
		}
	} else if (mode == -1) {
		while (i <= end) {
			if (y >= clip_top) {
				if (y < clip_bottom) {
					if (clip_left > left[i + off])
						left[i + off] = clip_left;
					if (clip_right <= right[i])
						right[i] = clip_right - 1;
					gfx_fill_span(left[i + off], right[i], y, color);
					y++;
					i++;
				} else
					break;
			} else {
				while (y < clip_top && i <= end) {
					y++;
					i++;
				}
			}
		}
	} else {
		while (i <= end) {
			if (y >= clip_top) {
				if (y < clip_bottom) {
					if (clip_left > left[i])
						left[i] = clip_left;
					if (clip_right <= right[i + off])
						right[i + off] = clip_right - 1;
					gfx_fill_span(left[i], right[i + off], y, color);
					y++;
					i++;
				} else
					break;
			} else {
				while (y < clip_top && i <= end) {
					y++;
					i++;
				}
			}
		}
	}
	return (y);
}
