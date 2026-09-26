/*
 * bltbmsk.c - the byte-stepping masked screen blit (MicroMagic ST toolkit; Omega's bltbmsk.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19D20..0x19DB4.
 *
 *   C:19D20  bltbmsk   bltbmsk(image, mask, high, wide, skip): *dest = (*dest & *mask++) | *image++ per byte,
 *                      stepping like bltbcpy; image and mask advance by skip after each row     (Ghidra: gfx_bltbmsk)
 *
 * p and q (pointers beyond the two address registers) live in d4/d5.
 */
#include "sf.h"

extern UWORD nplanes, linewds;
LONG drwbyte();

VOID bltbmsk(image, mask, high, wide, skip)
register char *image;
register char *mask;
WORD high;
WORD wide;
WORD skip;
{
	register char *p;
	register char *q;
	register BYTE m;
	register WORD n;

	p = (char *) drwbyte();
	while (--high >= 0) {
		q = p;
		for (n = wide; --n >= 0;) {
			m = *mask++;
			*p = *p & m | *image++;
			if ((LONG) p & 1)
				p += nplanes + nplanes - 1;
			else
				p++;
		}
		mask += skip;
		image += skip;
		p = q + ((LONG) linewds + linewds);
	}
}
