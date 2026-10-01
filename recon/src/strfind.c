/*
 * strfind.c - bounded two-character search and an empty hook (MicroMagic ST toolkit; Omega's strfind.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A15A..0x1A1A0.
 *
 *   C:1A15A  strfindchar  index of the first byte of buf[0..len) equal to c1 or c2, or len if none   (dead)
 *   C:1A198  nullproc     empty; sits between this module and the sample player                     (dead)
 *
 * Same source as Omega's strfind.c (the name nullproc is Omega's coinage).
 */
#include "sf.h"

WORD strfindchar(s, n, c1, c2)
register BYTE *s;
register WORD n;
register BYTE c1;
register BYTE c2;
{
	register WORD i;

#ifdef AMIGA				/* the Amiga's: one loop condition, steps past a c2 match */
	for (i = 0; i < n && *s != c1 && *s++ != c2; i++)
		;
	return (i);
#else
	for (i = 0; i < n; i++) {
		if (*s == c1 || *s == c2)
			return (i);
		s++;
	}
	return (n);
#endif
}

#ifdef ATARI				/* not in the Amiga's */
VOID nullproc()
{
}
#endif
