/*
 * drwaddr.c - the draw-address accessors and two block primitives (MicroMagic ST toolkit; Omega's drwaddr.c + blkclr.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19B32..0x19BF4.
 *
 *   C:19B32  drwaddr   draw address rounded down to even                                  (Ghidra: gfx_drwaddr)
 *   C:19B42  drwbyte   exact byte draw address                                            (gfx_drwbyte)
 *   C:19B4E  svblk     save ht rows of a block of one plane into a buffer [dead: no caller]   (gfx_svblk)
 *   C:19BA0  blkclr    blkclr(ht, wide): clear a block, all planes                        (gfx_blkclr)
 *
 * In Omega drwaddr.c and blkclr.c are separate modules.  Here svblk and blkclr reach drwaddr with a
 * bsr.b, which the assembler only produces inside one module, so the four functions are one module.
 * drawadr is the byte address setdraw()/drwmove() stored; nplanes and linewds (words per screen row) are UWORD.
 */
#include "sf.h"

extern BYTE *drawadr;
extern UWORD nplanes, linewds;
extern BYTE ismono, iscolor;

LONG drwaddr()
{
	return ((LONG) drawadr & ~1);
}

LONG drwbyte()
{
	return ((LONG) drawadr);
}

VOID svblk(buf, ht, wide)
WORD *buf;
WORD ht;
WORD wide;
{
	register WORD *p;
	register WORD *q;
	register WORD n;

	p = (WORD *) drwaddr();
	wide >>= 1;
	while (--ht >= 0) {
		q = p;
		for (n = wide; --n >= 0;) {
			*buf++ = *p;
			p += nplanes;
		}
		p = q + linewds;
	}
}

VOID blkclr(high, wide)
register WORD high;
register WORD wide;
{
	register WORD i;
	register WORD skip;
	register WORD *p;

	p = (WORD *) drwaddr();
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
