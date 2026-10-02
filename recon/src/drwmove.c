/*
 * drwmove.c - compute the draw address (MicroMagic ST toolkit; Omega's drwmove.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19A7A..0x19B32.
 *
 *   C:19A7A  drwmove   drwmove(y, x): drawadr = scrdraw + row/column offset for the current mode and plane
 */
#include "sf.h"
#include "gfx.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_draw.c */

VOID drwmove(y, x)
WORD y;
WORD x;
{
	BYTE *p;

	p = scrdraw;
	if (ismono)
		drawadr = p + y * 80 + (x >> 3);
	else if (iscolor)
		drawadr = p + y * 160 + ((x & ~15) >> 1) + ((x & 8) >> 3)
			+ curplan + curplan;
	else
		drawadr = p + y * 160 + ((x & ~15) >> 2) + ((x & 8) >> 3)
			+ curplan + curplan;
}
#endif
