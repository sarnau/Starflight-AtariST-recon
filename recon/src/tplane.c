/*
 * tplane.c - the two tile plotters below the tile dispatcher.
 *
 * Original: STARFLT.AGO hunk 0, C:0x136BE..0x13994 (726 bytes, two functions).  Same module as Omega's tplane.c
 * (MicroMagic ST toolkit).
 *
 *   C:136BE  Tplane   draw an uncompressed tile a bitplane at a time, mouse hidden      (Ghidra: tlb_plane_blit)
 *   C:1387E  Trle     draw a run-length-compressed tile, clipped                        (tlb_rle_blit)
 *
 * Each has one caller, the tile renderer Trender (C:13994).  Tplane: modes 0 (copy) and 2 (mask, first plane is the
 * mask) use the word blitters only when the width is even; an odd width falls through (missing break) to the byte
 * blitters bltbcpy/bltbmsk that modes 1 and 3 use outright.  Trle unrle()s each visible row, splits it into 40-byte
 * planes with toplane() and copies each plane's visible part with bltbcpy.
 * External names (Omega/Ghidra): scrback=getshow, pixshft=plane_max, mouhide=ui_mouse_hide_rect, setplan=gfx_setplane,
 * drwmove=gfx_setdraw, blt_copy=gfx_blt_copy, blt_mask=gfx_blt_mask, moudraw=mouse_show.
 */
#include "sf.h"

BYTE scrback();
WORD pixshft();
VOID mouhide(), setplan(), drwmove(), blt_copy(), blt_mask(), bltbcpy(), bltbmsk();
VOID moudraw();
BYTE *unrle();
VOID toplane();

VOID Tplane(data, y, x, rowsz, rows, w, nplane, skip, mode)
BYTE *data;
WORD y;
WORD x;
WORD rowsz;
WORD rows;
WORD w;
WORD nplane;
WORD skip;
UBYTE mode;
{
	BYTE *mask;
	WORD plane;

	if (scrback())
		mouhide(y, x, y + rows, x + (w << pixshft()));
	switch (mode) {
	case 0:
		if (!(w & 1)) {
			for (plane = 0; plane < nplane; plane++) {
				setplan(plane);
				drwmove(y, x);
				blt_copy(data, rows, w, skip);
				data += rowsz;
			}
			break;
		}
	case 1:
		for (plane = 0; plane < nplane; plane++) {
			setplan(plane);
			drwmove(y, x);
			bltbcpy(data, rows, w, skip);
			data += rowsz;
		}
		break;
	case 2:
		if (!(w & 1)) {
			mask = data;
			for (plane = 0; plane < nplane; plane++) {
				data += rowsz;
				setplan(plane);
				drwmove(y, x);
				blt_mask(data, mask, rows, w, skip);
			}
			break;
		}
	case 3:
		mask = data;
		for (plane = 0; plane < nplane; plane++) {
			data += rowsz;
			setplan(plane);
			drwmove(y, x);
			bltbmsk(data, mask, rows, w, skip);
		}
		break;
	}
	if (scrback())
		moudraw();
}

VOID Trle(y, x, rows, w, nplane, top, lskip, rskip, data)
WORD y;
WORD x;
WORD rows;
WORD w;
WORD nplane;
WORD top;
WORD lskip;
WORD rskip;
BYTE *data;
{
	WORD plane;
	WORD n;
	WORD wide;
	BYTE row[160];
	BYTE planes[4][40];

	n = w * nplane;
	wide = w - lskip - rskip;
	while (--top >= 0)
		data = unrle(data, row, n);
	if (scrback())
		mouhide(y, x, y + rows, x + (wide << pixshft()));
	while (--rows >= 0) {
		data = unrle(data, row, n);
		drwmove(y, x);
		toplane(row, planes, 40, n);
		for (plane = 0; plane < nplane; plane++) {
			setplan(plane);
			bltbcpy(&planes[plane][lskip], 1, wide, 0);
		}
		y++;
	}
	if (scrback())
		moudraw();
}
