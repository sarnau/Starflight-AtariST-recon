/*
 * plnmask.c - one bit plane's and-mask and xor value for a glyph/fill colour (Omega's plnmask.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19138..0x1918C.
 *
 *   C:19138  plnmask   mask/xor pair reducing a pattern to (pattern & *mask) ^ *xorv
 *
 * colors holds two colours, foreground in the low nibble and background in the high; plane is 1, 2, 4 or 8.
 * Identical to Omega's source.
 */
#include "sf.h"

#ifdef ATARI				/* the ST's alone (not in the Amiga build) */

VOID plnmask(mask, xorv, colors, plane)
register WORD *mask;
register WORD *xorv;
register BYTE colors;
register BYTE plane;
{
	register BYTE fore;

	fore = (colors >> 4) & plane;
	colors = colors & plane;
	if (colors == fore) {
		*mask = 0;
		*xorv = colors ? -1 : 0;
	} else {
		*mask = -1;
		*xorv = colors ? 0 : -1;
	}
}
#endif
