/*
 * scalrel.c - a logical corner plus a logical extent, in pixels.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1873C..0x18810 (212 bytes, one function).  Omega's scalrel.c (operand order of the sums
 * differs: the scaled extent is added to the corner from the left here).
 *
 *   C:1873C  scalrel   (y,x) corner and (dy,dx) extent, both logical: pixel corner of the far side   (Ghidra: gfx_scalrel)
 */
#include "sf.h"

#include "txt.h"
extern BYTE iscolor;

VOID scalrel(y, x, dy, dx, ry, rx)
WORD y;
WORD x;
WORD dy;
WORD dx;
WORD *ry;
WORD *rx;
{
	WORD scale;

	scale = iscolor ? 4 : 8;
	scalexy(y, x, &y, &x);
	if (dy > 3000)
		*ry = (dy - 4000) * (scale >> 1) + y;
	else if (dy > 1000)
		*ry = (dy - 2000) * scale + y;
	else
		*ry = y + dy;
	if (dx > 3000)
		*rx = (dx - 4000) * (scale >> 1) + x;
	else if (dx > 1000)
		*rx = (dx - 2000) * scale + x;
	else
		*rx = x + dx;
}
