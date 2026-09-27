/*
 * screxit.c - putting the screen back (MicroMagic ST toolkit, same module as Omega's screxit.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x18C28..0x18CDA.
 *
 *   C:18C28  screxit   wipe both pages, swap TOS's palette back, Setscreen to the TOS page   (Ghidra: gfx_screxit)
 *   C:18CC8  scrquit   screxit() unless scrgem says it already ran                            (gfx_scrquit)
 */
#include "sf.h"

extern BYTE *scrdraw, *scralt;
extern WORD scrpal[];
extern WORD scrrez;
extern BYTE scrgem;
LONG xbios();
VOID memset();

VOID screxit()
{
	register WORD i;

	memset(scrdraw, 32000, 0);
	memset(scralt, 32000, 0);
	for (i = 0; i < 16; i++)
		scrpal[i] = (WORD) xbios(7, i, scrpal[i]);
	if (scrdraw < scralt)
		xbios(5, scralt, scralt, scrrez);
	else
		xbios(5, scrdraw, scrdraw, scrrez);
	scrgem = -1;
}

VOID scrquit()
{
	if (!scrgem)
		screxit();
}
