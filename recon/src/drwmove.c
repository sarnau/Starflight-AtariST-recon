/*
 * drwmove.c - compute the draw address (MicroMagic ST toolkit; Omega's drwmove.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19A7A..0x19B32.
 *
 *   C:19A7A  drwmove   drwmove(y, x): drawadr = scrdraw + row/column offset for the current mode and plane   (Ghidra: gfx_setdraw)
 *
 * (The fill/copy modules of the toolkit call this "setdraw".)
 */
#include "sf.h"

extern BYTE *scrdraw;
extern BYTE ismono, iscolor;
extern WORD curplan;
extern BYTE *drawadr;

VOID drwmove(y, x)
WORD y;
WORD x;
{
	LONG p;

	p = (LONG) scrdraw;
	if (ismono)
		drawadr = (BYTE *) (p + y * 80 + (x >> 3));
	else if (iscolor)
		drawadr = (BYTE *) (p + y * 160 + ((x & ~15) >> 1) + ((x & 8) >> 3)
			+ curplan + curplan);
	else
		drawadr = (BYTE *) (p + y * 160 + ((x & ~15) >> 2) + ((x & 8) >> 3)
			+ curplan + curplan);
}
