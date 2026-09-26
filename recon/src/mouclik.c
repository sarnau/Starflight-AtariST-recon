/*
 * mouclik.c - the two mouse-position readers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18154..0x181F6 (162 bytes, two functions).  Omega's mouclik.c.
 *
 *   C:18154  mouclik   position; with a double-click record pending, overwrite it by the release position and consume it   (Ghidra: ui_mouse_clip_click)
 *   C:181D0  moupos    current pointer position through the resolution scalers                                              (ui_mouse_get_pos)
 */
#include "sf.h"

extern WORD gmousex, gmousey, gmldx, gmldy, gmrdx, gmrdy;
extern BYTE gmclick, gmldbl, gmrdbl;
WORD mouscrx(), mouscry();
VOID moupos();

BYTE mouclik(yp, xp)
WORD *yp;
WORD *xp;
{
	moupos(yp, xp);
	if (gmclick == 0) {
		if (gmldbl)
			return (0);
		*yp = mouscry(gmldy);
		*xp = mouscrx(gmldx);
		gmldbl = -1;
		return ((BYTE) -1);
	} else {
		if (gmrdbl)
			return (0);
		*yp = mouscry(gmrdy);
		*xp = mouscrx(gmrdx);
		gmrdbl = -1;
		return ((BYTE) -1);
	}
}

VOID moupos(yp, xp)
WORD *yp;
WORD *xp;
{
	*yp = mouscry(gmousey);
	*xp = mouscrx(gmousex);
}
