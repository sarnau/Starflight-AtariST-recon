/*
 * bltbcpy.c - the byte-stepping screen blit (MicroMagic ST toolkit; Omega's bltbcpy.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19CB0..0x19D20.
 *
 *   C:19CB0  bltbcpy   bltbcpy(image, high, wide, skip): copy wide bytes per row from image to the screen
 *                      at drwbyte(), stepping +1 on an even destination address and nplanes*2-1 on an odd one;
 *                      image advances by skip after each row, the destination by linewds*2      (Ghidra: gfx_bltbcpy)
 */
#include "sf.h"

extern UWORD nplanes, linewds;
LONG drwbyte();

VOID bltbcpy(image, high, wide, skip)
register char *image;
WORD high;
WORD wide;
WORD skip;
{
	register char *p;
	register char *q;
	register WORD n;

	p = (char *) drwbyte();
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
