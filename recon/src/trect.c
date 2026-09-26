/*
 * trect.c - where a tile would land on screen, clipped.
 *
 * Original: STARFLT.AGO hunk 0, C:0x14364..0x14470 (268 bytes, one function).  Same module as Omega's trect.c
 * (MicroMagic ST toolkit).
 *
 *   C:14364  Trect   Trect(y, x, group, tile, &y1, &x1, &y2, &x2): the rectangle Tdraw would paint (Ghidra: tlb_rect)
 *
 * Copies the header out through Tlocate, scales the logical corner, moves back by the hotspot (offset 2 = row, offset 4 =
 * column; for a tile with (type & 10) == 8 only the low byte of the row word), adds height and width << pixshft, clips to
 * the window.  An empty rectangle comes back as four zeros; an unloaded tile leaves the outputs untouched.
 * max/min are the library's max16/min16.
 */
#include "sf.h"

struct tilehdr {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	UBYTE th_width;
	UBYTE th_type;
};

extern WORD cliptop, clipbot, cliplft, cliprgt;

BYTE *Tlocate();
VOID scalexy();
WORD plane_max(), max16(), min16();

VOID Trect(y, x, group, tile, y1, x1, y2, x2)
WORD y;
WORD x;
WORD group;
WORD tile;
WORD *y1;
WORD *x1;
WORD *y2;
WORD *x2;
{
	struct tilehdr th;
	WORD ye;
	WORD xe;

	if (!Tlocate(group, tile, &th))
		return;
	scalexy(y, x, &y, &x);
	x -= th.th_x;
	if ((th.th_type & 10) == 8)
		y -= th.th_y & 0xff;
	else
		y -= th.th_y;
	ye = y + th.th_rows;
	xe = x + (th.th_width << plane_max());
	*y1 = max16(y, cliptop);
	*x1 = max16(x, cliplft);
	*y2 = min16(ye, clipbot);
	*x2 = min16(xe, cliprgt);
	if (*y1 >= *y2 || *x1 >= *x2)
		*y1 = *y2 = *x1 = *x2 = 0;
}
