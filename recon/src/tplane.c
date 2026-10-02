/*
 * tplane.c - the two tile plotters below the tile dispatcher.
 *
 * Original: STARFLT.AGO hunk 0, C:0x136BE..0x13994 (726 bytes, two functions).  Same module as Omega's tplane.c
 * (MicroMagic ST toolkit).
 *
 *   C:136BE  Tplane   draw an uncompressed tile a bitplane at a time, mouse hidden
 *   C:1387E  Trle     draw a run-length-compressed tile, clipped
 *
 * Each has one caller, the tile renderer Trender (C:13994).  Tplane: modes 0 (copy) and 2 (mask, first plane is the
 * mask) use the word blitters only when the width is even; an odd width falls through (missing break) to the byte
 * blitters bltbcpy/bltbmsk that modes 1 and 3 use outright.  Trle unrle()s each visible row, splits it into 40-byte
 * planes with toplane() and copies each plane's visible part with bltbcpy.
 */
#include "sf.h"
#include "gfx.h"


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

#ifdef ATARI				/* the ST hides its software pointer while drawing; the Amiga's is a sprite */
	if (scrback())
		mouhide(y, x, y + rows, x + (w << pixshft()));
#endif
	switch (mode) {
	case TT_PLAIN:
		if (!(w & 1)) {
			for (plane = 0; plane < nplane; plane++) {
				setplan(plane);
				drwmove(y, x);
				blt_copy(data, rows, w, skip);
				data += rowsz;
			}
			break;
		}
	case TT_PLAIN_B:
		for (plane = 0; plane < nplane; plane++) {
			setplan(plane);
			drwmove(y, x);
			bltbcpy(data, rows, w, skip);
			data += rowsz;
		}
		break;
	case TT_MASKED:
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
	case TT_MASKED_B:
		mask = data;
		for (plane = 0; plane < nplane; plane++) {
			data += rowsz;
			setplan(plane);
			drwmove(y, x);
			bltbmsk(data, mask, rows, w, skip);
		}
		break;
	}
#if SF_MONO
	monomarky(y, rows);		/* sf.h: the rows for the mono screen */
#endif
#ifdef ATARI
	if (scrback())
		moudraw();
#endif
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
#ifdef ATARI				/* the ST hides its software pointer while drawing; the Amiga's is a sprite */
	if (scrback())
		mouhide(y, x, y + rows, x + (wide << pixshft()));
#endif
	while (--rows >= 0) {
		data = unrle(data, row, n);
		drwmove(y, x);
		toplane(row, planes, 40, n);
		for (plane = 0; plane < nplane; plane++) {
			setplan(plane);
			bltbcpy(&planes[plane][lskip], 1, wide, 0);
		}
#if SF_MONO
		monomarky(y, 1);		/* sf.h */
#endif
		y++;
	}
#ifdef ATARI
	if (scrback())
		moudraw();
#endif
}
