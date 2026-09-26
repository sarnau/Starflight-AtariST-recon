/*
 * fillrec.c - the clipped rectangle fill (MicroMagic ST toolkit; Omega's fillrec.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1918C..0x19420.
 *
 *   C:1918C  fillrec   fillrec(y1, x1, y2, x2, colour): scale, clip, then fill plane by plane   (Ghidra: gfx_fillrec)
 *
 * colour is a plane mask (bit n = plane n set), 0x80 = exclusive-or.  The corners are converted by scalexy and
 * trimmed to the clipping window (cliptop, clipbot, cliplft, cliprgt); the span is a left part word (fllmask),
 * nwords whole words and a right part word (flrmask).  Omega's drwmove(y, x) is setdraw(y, x) here, setplan is
 * setplane, drwfill is wrdfill; boxfill is a hand-written assembly routine of the toolkit (C:0x1A586).
 */
#include "sf.h"

extern WORD fllmask[], flrmask[];
extern WORD cliptop, clipbot, cliplft, cliprgt;
extern BYTE ismono, iscolor, scrshow;
WORD numplan();
VOID scalexy(), mouhide(), moudraw(), setplane(), setdraw(), boxfill(), blkclr(), wrdfill();

VOID fillrec(y1, x1, y2, x2, colour)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
BYTE colour;
{
	register WORD lmask;
	register WORD rmask;
	register WORD bits;
	WORD nwords;
	WORD plane;
	WORD xoff;
	BYTE hidden;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	if (y1 < cliptop)
		y1 = cliptop;
	if (x1 < cliplft)
		x1 = cliplft;
	if (y2 > clipbot)
		y2 = clipbot;
	if (x2 > cliprgt)
		x2 = cliprgt;
	if (y1 >= y2 || x1 >= x2)
		return;
	lmask = fllmask[x1 & 15];
	rmask = flrmask[x2 & 15];
	nwords = (x2 >> 4) - (x1 >> 4) - 1;
	x1 &= ~15;
	x2 &= ~15;
	xoff = 16;
	y2 -= y1;
	if (nwords < 0) {
		nwords = 0;
		lmask &= rmask;
		rmask = 0;
	}
	if (lmask == -1) {
		xoff = 0;
		nwords++;
	}
	if (ismono) {
		if (colour)
			colour |= 1;
	} else if (!iscolor && colour && !(colour & 3))
		colour |= 3;
	if (hidden = scrshow)
		mouhide(y1, x1, y2 + y1, x2);
	for (plane = 0; plane < numplan(); plane++) {
		bits = (colour >> plane) & 1 ? -1 : 0;
		setplane(plane);
		setdraw(y1, x1);
		if (xoff)
			boxfill(bits & lmask, (colour & 0x80) ? -1 : ~lmask, y2, 2);
		if (nwords > 0) {
			setdraw(y1, x1 + xoff);
			if (colour & 0x80)
				boxfill(bits, -1, y2, nwords + nwords);
			else if (colour == 0) {
				if (plane == 0)
					blkclr(y2, nwords + nwords);
			} else
				wrdfill(y2, nwords + nwords, bits);
		}
		if (rmask) {
			setdraw(y1, x2);
			boxfill(bits & rmask, (colour & 0x80) ? -1 : ~rmask, y2, 2);
		}
	}
	if (hidden)
		moudraw();
}
