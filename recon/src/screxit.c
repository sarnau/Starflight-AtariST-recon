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
#include "colours.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_screen.c */

VOID screxit()
{
	register WORD i;

	memset(scrdraw, SCREEN_BYTES, 0);
	memset(scralt, SCREEN_BYTES, 0);
#if SF_MONO
	if (monoout) {			/* sf.h: the screen and the shifter's palette are still TOS's */
		monoout = 0;
		memset(monoscr, SCREEN_BYTES, 0);
	} else {
#endif
	for (i = 0; i < NCOLOURS; i++)
		scrpal[i] = (WORD) Setcolor(i, scrpal[i]);
	if (scrdraw < scralt)
		Setscreen(scralt, scralt, scrrez);
	else
		Setscreen(scrdraw, scrdraw, scrrez);
#if SF_MONO
	}
#endif
	scrgem = -1;
}

VOID scrquit()
{
	if (!scrgem)
		screxit();
}
#endif
