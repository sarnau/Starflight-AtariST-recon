/*
 * wrdfill.c - fill a block of one plane with a word (MicroMagic ST toolkit; no Omega source, see drwpat.c for the sibling).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19BF4..0x19C44.
 *
 *   C:19BF4  drwfill   drwfill(ht, wide, word): ht rows of wide/2 words at drwaddr(), stepping nplanes words
 *
 * Called by fillrec for a solid colour (plane by plane).  Omega's 0x2a2ae is the same routine.
 */
#include "sf.h"
#include "gfx.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_blit.c */

VOID drwfill(ht, wide, word)
register WORD ht;
register WORD wide;
register WORD word;
{
	register WORD *p;
	register WORD *q;
	register WORD n;

	p = drwaddr();
	wide >>= 1;
	while (--ht >= 0) {
		q = p;
		for (n = wide; --n >= 0;) {
			*p = word;
			p += nplanes;
		}
		p = q + linewds;
	}
}
#endif
