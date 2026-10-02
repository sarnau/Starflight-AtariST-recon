/*
 * vidinit.c - run main() on a stack below the screen pages, and the first-call video setup.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18BAC..0x18C28 (124 bytes, two functions).  Omega's vidinit.c (same two functions).
 *
 *   C:18BAC  stkmain   recurse until the frame is below the stack limit, then call main(argc, argv) and Pterm(0)
 *   C:18BE8  vidinit   first call (from sysinit): chkorig(), move the stack under the screen (Physbase - 32768), scrinit()
 *
 * stkdone (D:2FBE) is the "stack already moved" flag; scrgem (D:2F9C) is 1 while the desktop still owns the screen.
 */
#include "sf.h"
#include "sys.h"
#include "gfx.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_screen.c */

/* D:2FBE 1 byte */
BYTE stkdone = 0;


VOID stkmain(stklim, argc, argv)
BYTE *stklim;
WORD argc;
BYTE **argv;
{
	BYTE pad[64];	/* never used: the frame each recursion level of stkmain takes */

	if ((BYTE *) &stklim > stklim)
		stkmain(stklim, argc, argv);
	else
		main(argc, argv);
	Pterm(0);
}

VOID vidinit(argc, argv)
WORD argc;
BYTE **argv;
{
	if (scrgem) {
		if (!stkdone) {
			stkdone = -1;
			chkorig();
#if SF_MONO
			/* sf.h: in mono the copy and the two pages lie below the screen (scrinit) */
			stkmain(Physbase() - (Getrez() == REZ_HIGH ? 98304L : 32768L), argc, argv);
#else
			stkmain(Physbase() - 32768L, argc, argv);
#endif
		}
		scrinit();
	}
}
#endif
