/*
 * scrback.c - back-buffer flag and one palette entry (MicroMagic ST toolkit; Omega's scrback.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x198EC..0x19920.
 *
 *   C:198EC  scrback   returns scrshow                                (Ghidra: gfx_scrback)
 *   C:198FA  setcolr   Setcolor(index, (color >> 1) & 0x777) [dead: no caller]   (gfx_setcolr)
 */
#include "sf.h"

#include "sys.h"
extern BYTE scrshow;

BYTE scrback()
{
	return (scrshow);
}

VOID setcolr(index, color)
BYTE index;
WORD color;
{
	xbios(7, index, (color >> 1) & 0x777);
}
