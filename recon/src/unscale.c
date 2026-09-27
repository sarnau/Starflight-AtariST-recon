/*
 * unscale.c - pixels back to a logical extent.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18698..0x1873C (164 bytes, one function).  Omega's unscale.c.
 *
 *   C:18698  unscale   (y,x) logical corner, (y2,x2) pixel corner: the extent in logical units (cells), rounded away from zero   (Ghidra: gfx_unscale)
 */
#include "sf.h"

#include "txt.h"
extern BYTE iscolor;

VOID unscale(y, x, y2, x2, ry, rx)
WORD y;
WORD x;
WORD y2;
WORD x2;
WORD *ry;
WORD *rx;
{
	WORD sy;
	WORD sx;
	WORD scale;

	scale = iscolor ? 4 : 8;
	sy = scale;
	if (y > 7000)
		sy = sy >> 1;
	sx = scale;
	if (x > 7000)
		sx = sx >> 1;
	scalexy(y, x, &y, &x);
	y2 -= y;
	if (y2 < 0)
		y2 -= sy - 1;
	*ry = y2 / sy;
	x2 -= x;
	if (x2 < 0)
		x2 -= sx - 1;
	*rx = x2 / sx;
}
