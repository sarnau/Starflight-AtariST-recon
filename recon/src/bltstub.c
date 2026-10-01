/*
 * bltstub.c - two empty blit primitives (MicroMagic ST toolkit; the same three empty stubs Omega has at the start of gfxasm.s).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A14A..0x1A15A.
 *
 *   C:1A14A  blthit    empty (link/unlk/rts)
 *   C:1A152  bltcopy   empty
 *
 * In Omega blthit, bltcopy and bltmask are the first three (empty) routines of the assembly module gfxasm.s.
 * Starflight has them as ordinary compiled C (link a5); the third (bltmask) is 0x1A198, which by its position
 * between strfind's search routine and the sample player is nullproc (see strfind.c), so it is not a bltmask
 * here.  The names blthit/bltcopy are Omega's; the game code passes them full argument lists that nothing reads.
 */#include "sf.h"

#ifdef ATARI				/* the Amiga's blthit and bltcopy are real blitters (its hardware code) */
BYTE blthit()
{
}

VOID bltcopy()
{
}
#endif
