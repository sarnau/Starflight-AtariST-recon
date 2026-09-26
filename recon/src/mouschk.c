/*
 * mouschk.c - poll for a mouse click.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1808A..0x18154 (202 bytes, one function).  Omega's mouschk.c, with the polarity of the
 * gm?down flags inverted (gmldown/gmrdown are 0 while the button is held, as mousvec.c sets them).
 *
 *   C:1808A  mouschk   mask 1 = left, 2 = right: take a pending press, return 1/2 and its position, else the current position and 0   (Ghidra: ui_mouse_schk)
 */
#include "sf.h"

extern WORD gmlpx, gmlpy, gmlrx, gmlry, gmldx, gmldy;
extern WORD gmrpx, gmrpy, gmrrx, gmrry, gmrdx, gmrdy;
extern BYTE gmleft, gmright, gmldown, gmrdown, gmldbl, gmrdbl, gmclick;
WORD mouscrx(), mouscry();
VOID moupos();

WORD mouschk(mask, yp, xp)
BYTE mask;
WORD *yp;
WORD *xp;
{
	if ((mask & 1) && !gmleft) {
		if (gmldown) {
			gmldx = gmlrx;
			gmldy = gmlry;
			gmldbl = 0;
		} else
			gmldbl = -1;
		*yp = mouscry(gmlpy);
		*xp = mouscrx(gmlpx);
		gmleft = -1;
		gmclick = 0;
		return (1);
	} else if ((mask & 2) && !gmright) {
		if (gmrdown) {
			gmrdx = gmrrx;
			gmrdy = gmrry;
			gmrdbl = 0;
		} else
			gmrdbl = -1;
		*yp = mouscry(gmrpy);
		*xp = mouscrx(gmrpx);
		gmright = -1;
		gmclick = 1;
		return (2);
	}
	moupos(yp, xp);
	return (0);
}
