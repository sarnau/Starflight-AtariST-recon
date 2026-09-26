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

BYTE getshow();
WORD plane_max();
VOID ui_mouse_hide_rect(), gfx_setplane(), gfx_setdraw(), gfx_blt_copy(), gfx_blt_mask(), gfx_bltbcpy(), gfx_bltbmsk();
VOID mouse_show();
BYTE *lib_unrle();
VOID gfx_toplane();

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

	if (getshow())
		ui_mouse_hide_rect(y, x, y + rows, x + (w << plane_max()));
	switch (mode) {
	case 0:
		if (!(w & 1)) {
			for (plane = 0; plane < nplane; plane++) {
				gfx_setplane(plane);
				gfx_setdraw(y, x);
				gfx_blt_copy(data, rows, w, skip);
				data += rowsz;
			}
			break;
		}
	case 1:
		for (plane = 0; plane < nplane; plane++) {
			gfx_setplane(plane);
			gfx_setdraw(y, x);
			gfx_bltbcpy(data, rows, w, skip);
			data += rowsz;
		}
		break;
	case 2:
		if (!(w & 1)) {
			mask = data;
			for (plane = 0; plane < nplane; plane++) {
				data += rowsz;
				gfx_setplane(plane);
				gfx_setdraw(y, x);
				gfx_blt_mask(data, mask, rows, w, skip);
			}
			break;
		}
	case 3:
		mask = data;
		for (plane = 0; plane < nplane; plane++) {
			data += rowsz;
			gfx_setplane(plane);
			gfx_setdraw(y, x);
			gfx_bltbmsk(data, mask, rows, w, skip);
		}
		break;
	}
	if (getshow())
		mouse_show();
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
		data = lib_unrle(data, row, n);
	if (getshow())
		ui_mouse_hide_rect(y, x, y + rows, x + (wide << plane_max()));
	while (--rows >= 0) {
		data = lib_unrle(data, row, n);
		gfx_setdraw(y, x);
		gfx_toplane(row, planes, 40, n);
		for (plane = 0; plane < nplane; plane++) {
			gfx_setplane(plane);
			gfx_bltbcpy(&planes[plane][lskip], 1, wide, 0);
		}
		y++;
	}
	if (getshow())
		mouse_show();
}
