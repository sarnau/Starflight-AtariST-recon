/*
 * scrrect.c - the clip window: whole screen, or intersected with a rectangle.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18946..0x189FE (184 bytes, two functions).  Omega's scrrect.c (Omega's scrfull is called
 * scrnoclip in this build's stubs; the name comes from the caller list of the Ghidra project).
 *
 *   C:18946  scrfull   clip window = the whole screen                                      (Ghidra: gfx_scrfull)
 *   C:18966  scrrect   intersect the clip window with a logical rectangle (empty -> zeros) (gfx_scrrect)
 */
#include "sf.h"

extern WORD cliptop, cliplft, clipbot, cliprgt;
WORD scrhigh(), scrwide(), max(), min();
VOID scalexy();

VOID scrfull()
{
	cliptop = cliplft = 0;
	clipbot = scrhigh();
	cliprgt = scrwide();
}

VOID scrrect(y1, x1, y2, x2)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
{
	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	cliptop = max(cliptop, y1);
	cliplft = max(cliplft, x1);
	clipbot = min(clipbot, y2);
	cliprgt = min(cliprgt, x2);
	if (cliptop >= clipbot || cliplft >= cliprgt)
		cliptop = cliplft = clipbot = cliprgt = 0;
}
