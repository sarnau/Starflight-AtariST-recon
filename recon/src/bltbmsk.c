/*
 * bltbmsk.c - the byte-stepping masked screen blit (MicroMagic ST toolkit; Omega's bltbmsk.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19D20..0x19DB4.
 *
 *   C:19D20  bltbmsk   bltbmsk(image, mask, high, wide, skip): *dest = (*dest & *mask++) | *image++ per byte,
 *                      stepping like bltbcpy; image and mask advance by skip after each row
 *
 * p and q (pointers beyond the two address registers) live in d4/d5.
 */
#include "sf.h"
#include "gfx.h"

VOID bltbmsk(image, mask, high, wide, skip)
register BYTE *image;
register BYTE *mask;
WORD high;
WORD wide;
WORD skip;
{
#ifdef AMIGA
	register UBYTE *p;
	register UBYTE *q;
#else
	register BYTE *p;
	register BYTE *q;
	register BYTE m;
#endif
	register WORD n;

	p = drwbyte();
	while (--high >= 0) {
		q = p;
#ifdef AMIGA				/* the Amiga's planes lie apart, and the mask is inverted: the image is xored in */
		for (n = wide; --n >= 0; p++)
			*p = *p & ~*mask++ ^ *image++;
#else
		for (n = wide; --n >= 0;) {
			m = *mask++;
			*p = *p & m | *image++;
			if ((LONG) p & 1)
				p += nplanes + nplanes - 1;
			else
				p++;
		}
#endif
		mask += skip;
		image += skip;
		p = q + ((LONG) linewds + linewds);
	}
}
