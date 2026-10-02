/*
 * tblit.c - the clipped tile blitter (Omega's has no caller; here the combat view, the star map and the Starport draw with it).
 *
 * Original: STARFLT.AGO hunk 0, C:0x14008..0x14364 (860 bytes, one function).  Same module as Omega's tblit.c
 * (MicroMagic ST toolkit).
 *
 *   C:14008  Tblit   Tblit(y, x, group, tile, mode): clip a tile to the window (whole rows top and bottom, whole units
 *                    at each side, partial masks from lftmask/rgtmask for the edges), then draw plane by plane between
 *                    the mouse hide and show: copy, mask or hit-test according to mode
 *
 * Of the three blitters it draws through, blthit and bltcopy (bltstub.c) are empty stubs in Starflight as in Omega;
 * bltshift (gfxasm.a68) draws through the mask.  lftmask (D:2ADC) and rgtmask (D:2AFC) are tlib.c's mask
 * tables; pixfrac is in tdraw.c.  Returns BYTE (the hit flag; `return 0' is a plain moveq).
 */
#include "sf.h"
#include "gfx.h"
#include "txt.h"


BYTE Tblit(y, x, group, tile, mode)
WORD y, x, group, tile;
BYTE mode;
{
	struct tilehdr hdr;
	BYTE *data;
	BYTE *mask;
	WORD w;
	WORD rowsz;
	WORD top;
	WORD lskip;
	WORD rskip;
	WORD over;
	WORD plane;
	WORD nplanes;
	WORD bitoff;
	WORD lmask;
	WORD rmask;
	BYTE hit;

	if ((data = Tlocate(group, tile, &hdr)) == 0)
		return 0;
	scalexy(y, x, &y, &x);
	x -= hdr.th_x;
	y -= hdr.th_y;
	w = hdr.th_width;
	if (y >= clipbot || y + hdr.th_rows <= cliptop || x >= cliprgt ||
	    x + (w << pixshft()) <= cliplft)
		return 0;
	nplanes = (hdr.th_type & TT_ONEPLANE) ? 1 : numplan();
	if ((hdr.th_type & TT_KIND) > TT_MASKED_B)
		return 0;
	rowsz = hdr.th_rows * w;
	if (y < cliptop)
		top = cliptop - y;
	else
		top = 0;
	if (y + hdr.th_rows > clipbot)
		hdr.th_rows = clipbot - y;
	if (x < cliplft) {
		lskip = ((cliplft - x) >> pixshft()) & ~1;
		lmask = lftmask[pixfrac(cliplft - x)];
		x += lskip << pixshft();
	} else {
		lskip = 0;
		lmask = -1;
	}
	if (x + (w << pixshft()) > cliprgt) {
		over = x + (w << pixshft()) - cliprgt;
		rskip = (over >> pixshft()) & ~1;
		rmask = rgtmask[pixfrac(over)];
	} else {
		rskip = 0;
		rmask = -1;
	}
	y += top;
	data += top * w + lskip;
	rskip += lskip;
	w -= rskip;
	hdr.th_rows -= top;
	if (hdr.th_rows > 0 && w > 0) {
#ifdef ATARI				/* the ST hides its software pointer while drawing; the Amiga's is a sprite */
		if (scrback())
			mouhide(y, x, y + hdr.th_rows, x + (w << pixshft()));
#endif
		bitoff = pixfrac(x);
		hit = 0;
		if (mode && mode != TB_MASKED) {
			drwmove(y, x);
			for (plane = 0; plane < numplan(); plane++) {
				setplan(plane);
				hit |= blthit(data, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
			}
		} else {
			drwmove(y, x);
			mask = data;
			if (hdr.th_type & TT_MASKED)
				data += rowsz;
			for (plane = 0; plane < nplanes; plane++) {
				setplan(plane);
				if (mode)
					bltshift(data, mask, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
				else
					bltcopy(data, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
				data += rowsz;
			}
		}
#if SF_MONO
		monomarky(y, hdr.th_rows);	/* sf.h: the rows for the mono screen */
#endif
#ifdef ATARI
		if (scrback())
			moudraw();
#endif
	}
	return hit;
}
