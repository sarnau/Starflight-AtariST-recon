/*
 * drwpat.c - fill a block from a 16-entry pattern (MicroMagic ST toolkit; Omega's drwpat.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19C44..0x19CB0.
 *
 *   C:19C44  drwpat   drwpat(rows, nbytes, pat, start): each row takes pat[i] (i counts up from start & 15,
 *                     wrapping), stored across nbytes/2 words stepping nplanes words
 *
 * The third pointer register variable (q) lands in d4 because only a2/a3 are address registers.
 */
#include "sf.h"
#include "gfx.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_blit.c */

VOID drwpat(rows, nbytes, pat, start)
WORD rows;
WORD nbytes;
register UWORD *pat;
WORD start;
{
	register WORD *p;
	register WORD *q;
	register WORD n;
	register WORD i;
	register WORD value;

	p = drwaddr();
	i = start & 15;
	nbytes >>= 1;
	while (--rows >= 0) {
		q = p;
		value = pat[i];
		for (n = nbytes; --n >= 0;) {
			*p = value;
			p += nplanes;
		}
		if (++i > 15)
			i = 0;
		p = q + linewds;
	}
}
#endif
