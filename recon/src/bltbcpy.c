/*
 * bltbcpy.c - the byte-stepping screen blit (MicroMagic ST toolkit; Omega's bltbcpy.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19CB0..0x19D20.
 *
 *   C:19CB0  bltbcpy   bltbcpy(image, high, wide, skip): copy wide bytes per row from image to the screen
 *                      at drwbyte(), stepping +1 on an even destination address and nplanes*2-1 on an odd one;
 *                      image advances by skip after each row, the destination by linewds*2
 */
#include "sf.h"
#include "gfx.h"

#ifdef ATARI				/* the Amiga's bltbcpy is in drwaddr.c */

VOID bltbcpy(image, high, wide, skip)
register BYTE *image;
WORD high;
WORD wide;
WORD skip;
{
	register BYTE *p;
	register BYTE *q;
	register WORD n;

	p = drwbyte();
	while (--high >= 0) {
		q = p;
		for (n = wide; --n >= 0;) {
			*p = *image++;
			if ((LONG) p & 1)
				p += nplanes + nplanes - 1;
			else
				p++;
		}
		image += skip;
		p = q + ((LONG) linewds + linewds);
	}
}
#endif
