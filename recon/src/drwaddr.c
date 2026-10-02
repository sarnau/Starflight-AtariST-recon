/*
 * drwaddr.c - the draw-address accessors and two block primitives (MicroMagic ST toolkit; Omega's drwaddr.c + blkclr.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19B32..0x19BF4.
 *
 *   C:19B32  drwaddr   draw address rounded down to even
 *   C:19B42  drwbyte   exact byte draw address
 *   C:19B4E  bltread     save ht rows of a block of one plane into a buffer [dead: no caller]
 *   C:19BA0  blkclr    blkclr(ht, wide): clear a block, all planes (the Amiga has bltbcpy here)
 *
 * In Omega drwaddr.c and blkclr.c are separate modules.  Here bltread and blkclr reach drwaddr with a
 * bsr.b, which the assembler only produces inside one module, so the four functions are one module.
 * drawadr is the byte address drwmove() stored; nplanes and linewds (words per screen row) are UWORD.
 */
#include "sf.h"
#include "gfx.h"

WORD *drwaddr()
{
	return ((WORD *) ((LONG) drawadr & ~1));
}

BYTE *drwbyte()
{
	return (drawadr);
}

VOID bltread(buf, ht, wide)
WORD *buf;
WORD ht;
WORD wide;
{
	register WORD *p;
	register WORD *q;
	register WORD n;

	p = drwaddr();
	wide >>= 1;
	while (--ht >= 0) {
		q = p;
		for (n = wide; --n >= 0;) {
#ifdef AMIGA				/* the Amiga's planes lie apart */
			*buf++ = *p++;
#else
			*buf++ = *p;
			p += nplanes;
#endif
		}
		p = q + linewds;
	}
}

#ifdef AMIGA
/* the Amiga's file has bltbcpy here (it reaches drwbyte with a bsr.b; the ST's is bltbcpy.c), for linear planes */
VOID bltbcpy(image, high, wide, skip)
register BYTE *image;
register WORD high;
register WORD wide;
register WORD skip;
{
	register BYTE *p;
	register BYTE *q;
	WORD n;

	p = drwbyte();
	while (--high >= 0) {
		q = p;
		for (n = wide; --n >= 0;)
			*p++ = *image++;
		image += skip;
		p = q + ((LONG) linewds + linewds);
	}
}
#else
VOID blkclr(high, wide)
register WORD high;
register WORD wide;
{
	register WORD i;
	register WORD skip;
	register WORD *p;

	p = drwaddr();
	if (ismono)
		wide >>= 1;
	else if (iscolor)
		wide <<= 1;
	skip = linewds - wide;
	while (--high >= 0) {
		for (i = wide; --i >= 0;)
			*p++ = 0;
		p += skip;
	}
}
#endif
