/*
 * screxit.c - putting the screen back (MicroMagic ST toolkit, same module as Omega's screxit.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x18C28..0x18CDA.
 *
 *   C:18C28  screxit   wipe both pages, swap TOS's palette back, Setscreen to the TOS page
 *   C:18CC8  scrquit   screxit() unless scrgem says it already ran
 */
#include "sf.h"
#include "sys.h"
#include "gfx.h"

VOID screxit()
{
	register WORD i;

	memset(scrdraw, 32000, 0);
	memset(scralt, 32000, 0);
	for (i = 0; i < 16; i++)
		scrpal[i] = (WORD) xbios(X_SETCOLOR, i, scrpal[i]);
	if (scrdraw < scralt)
		xbios(X_SETSCREEN, scralt, scralt, scrrez);
	else
		xbios(X_SETSCREEN, scrdraw, scrdraw, scrrez);
	scrgem = -1;
}

VOID scrquit()
{
	if (!scrgem)
		screxit();
}
