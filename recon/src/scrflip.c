/*
 * scrflip.c - the page flip (MicroMagic ST toolkit; Omega's scrflip.c plus one extra function).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19788..0x19828.
 *
 *   C:19788  scrswap   scrflip() [dead: no caller]                                (Ghidra: gfx_scrswap)
 *   C:19792  scrfcpy   scrflip() then scrcopy() -- both pages identical            (gfx_flip_and_copy)
 *   C:197A0  scrflip   hide the mouse, save its image, Setscreen to the other page, swap scrdraw/scralt,
 *                      Vsync, restore image, redraw mouse                          (gfx_scrflip)
 *
 * scrswap and scrfcpy reach scrflip with bsr.b, so all three are one module.  scrfcpy (name coined) is not
 * in Omega.  moufreeze() is mouhide(-1,-1,-1,-1); mousave/mourimg save and restore the cursor background.
 */
#include "sf.h"

extern BYTE *scrdraw, *scralt;
extern BYTE scrshow;
WORD xbios();
VOID mouhide(), mousave(), mourimg(), moudraw(), scrcopy();

VOID scrflip();

VOID scrswap()
{
	scrflip();
}

VOID scrfcpy()
{
	scrflip();
	scrcopy();
}

VOID scrflip()
{
	char *old;
	WORD msave[128];

	mouhide(-1, -1, -1, -1);
	mousave(msave);
	if (scrshow)
		xbios(5, scralt, scralt, -1);
	else
		xbios(5, scrdraw, scrdraw, -1);
	old = scrdraw;
	scrdraw = scralt;
	scralt = old;
	xbios(37);
	mourimg(msave);
	moudraw();
}
