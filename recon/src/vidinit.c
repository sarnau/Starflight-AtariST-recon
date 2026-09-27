/*
 * vidinit.c - run main() on a stack below the screen pages, and the first-call video setup.
 *
 * Original: STARFLT.AGO hunk 0, C:0x18BAC..0x18C28 (124 bytes, two functions).  Omega's vidinit.c (same two functions).
 *
 *   C:18BAC  stkmain   recurse until the frame is below the stack limit, then call main(argc, argv) (`gamemain` here) and Pterm(0)   (Ghidra: init_stkmain)
 *   C:18BE8  vidinit   first call (from sysinit): chkorig(), move the stack under the screen (Physbase - 32768), scrinit()  (init_vidinit)
 *
 * stkdone (D:2FBE) is the "stack already moved" flag; scrgem (D:2F9C) is 1 while the desktop still owns the screen.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2FBE 1 bytes */
BYTE stkdone = 0;

extern BYTE scrgem;
extern BYTE stkdone;
LONG xbios();
VOID chkorig(), scrinit(), gamemain(), Pterm_exit();	/* gamemain is main(): renamed only because verify.py's link stubs define _main themselves */

VOID stkmain(stklim, argc, argv)
BYTE *stklim;
WORD argc;
BYTE **argv;
{
	BYTE pad[64];

	if ((BYTE *) &stklim > stklim)
		stkmain(stklim, argc, argv);
	else
		gamemain(argc, argv);
	Pterm_exit(0);
}

VOID vidinit(argc, argv)
WORD argc;
BYTE **argv;
{
	if (scrgem) {
		if (!stkdone) {
			stkdone = -1;
			chkorig();
			stkmain(xbios(2) - 32768L, argc, argv);
		}
		scrinit();
	}
}
