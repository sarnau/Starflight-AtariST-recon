/*
 * scrlrec.c - the rectangle scroller (MicroMagic ST toolkit; Omega's scrlrec.c, older version).
 *
 * Original: STARFLT.AGO hunk 0, C:0x19552..0x19788.
 *
 *   C:19552  scrlrec   scrlrec(y1, x1, y2, x2, dy, dx, colour): slide the rectangle by (dy,dx) with one cpyrect,
 *                      then fill the vacated strips with fillrec unless colour is -1     (Ghidra: gfx_scrlrec)
 *
 * Omega's scalrel is scalewh here.  This version has no lpart/rpart handling: x1 is rounded down and x2 up to
 * a multiple of 8 and cpyrect copies byte columns.  linewds is the row pitch in words, drawadr the address
 * setdraw() computed.
 */
#include "sf.h"

extern WORD linewds;
extern char *drawadr;
VOID scalexy(), scalewh(), setplane(), setdraw(), mouhide(), moudraw(), cpyrect(), fillrec();

VOID scrlrec(y1, x1, y2, x2, dy, dx, color)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD dy;
WORD dx;
WORD color;
{
	char *src;
	WORD sy;
	WORD sx;
	WORD dsty;
	WORD dstx;
	WORD wds;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	scalewh(y1, x1, dy, dx, &dy, &dx);
	dy -= y1;
	dx -= x1;
	x1 &= ~7;
	x2 = (x2 + 7) & ~7;
	if (dx > 0) {
		sx = x1 + dx;
		dstx = x1;
		wds = (x2 - sx) >> 3;
	} else {
		sx = x1;
		dstx = x1 - dx;
		wds = (x2 - dstx) >> 3;
	}
	setplane(0);
	mouhide(y1, x1, y2, x2);
	if (dy > 0) {
		sy = y1 + dy;
		dsty = y1;
		setdraw(sy, sx);
		src = drawadr;
		setdraw(dsty, dstx);
		cpyrect(src, drawadr, y2 - sy, wds, linewds);
	} else {
		sy = y2 + dy - 1;
		dsty = y2 - 1;
		setdraw(sy, sx);
		src = drawadr;
		setdraw(dsty, dstx);
		cpyrect(src, drawadr, sy - y1 + 1, wds, -linewds);
	}
	moudraw();
	if (color >= 0) {
		if (dy > 0)
			fillrec(y2 - dy, x1, y2, x2, color);
		else
			fillrec(y1, x1, y1 - dy, x2, color);
		if (dx > 0)
			fillrec(y1, x2 - dx, y2, x2, color);
		else
			fillrec(y1, x1, y2, x1 - dx, color);
	}
}
