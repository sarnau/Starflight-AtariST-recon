/*
 * tblit.c - the clipped tile blitter.  DEAD CODE (no caller), like Omega's.
 *
 * Original: STARFLT.AGO hunk 0, C:0x14008..0x14364 (860 bytes, one function).  Same module as Omega's tblit.c
 * (MicroMagic ST toolkit).
 *
 *   C:14008  Tblit   Tblit(y, x, group, tile, mode): clip a tile to the window (whole rows top and bottom, whole units
 *                    at each side, partial masks from lftmask/rgtmask for the edges), then draw plane by plane between
 *                    the mouse hide and show: copy, mask or hit-test according to mode           (Ghidra: tlb_blit)
 *
 * The three blitters it draws through (blthit=gfx_blthit_stub, bltcopy=gfx_bltcopy_stub, bltmask=gfx_bltmask) are
 * empty stubs in Starflight as in Omega for the first two.  lftmask (D:2ADC) and rgtmask (D:2AFC) are tlib.c's mask
 * tables; pixfrac is in tdraw.c.  Returns BYTE (the hit flag; `return 0' is a plain moveq).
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
extern WORD lftmask[], rgtmask[];

BYTE *Tlocate();
VOID scalexy(), ui_mouse_hide_rect(), gfx_setdraw(), gfx_setplane(), gfx_bltmask(), gfx_bltcopy_stub(), mouse_show();
BYTE gfx_blthit_stub(), getshow();
WORD plane_max(), numplan(), pixfrac();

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
	    x + (w << plane_max()) <= cliplft)
		return 0;
	nplanes = (hdr.th_type & 0x80) ? 1 : numplan();
	if ((hdr.th_type & 15) > 3)
		return 0;
	rowsz = hdr.th_rows * w;
	if (y < cliptop)
		top = cliptop - y;
	else
		top = 0;
	if (y + hdr.th_rows > clipbot)
		hdr.th_rows = clipbot - y;
	if (x < cliplft) {
		lskip = ((cliplft - x) >> plane_max()) & ~1;
		lmask = lftmask[pixfrac(cliplft - x)];
		x += lskip << plane_max();
	} else {
		lskip = 0;
		lmask = -1;
	}
	if (x + (w << plane_max()) > cliprgt) {
		over = x + (w << plane_max()) - cliprgt;
		rskip = (over >> plane_max()) & ~1;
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
		if (getshow())
			ui_mouse_hide_rect(y, x, y + hdr.th_rows, x + (w << plane_max()));
		bitoff = pixfrac(x);
		hit = 0;
		if (mode && mode != 2) {
			gfx_setdraw(y, x);
			for (plane = 0; plane < numplan(); plane++) {
				gfx_setplane(plane);
				hit |= gfx_blthit_stub(data, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
			}
		} else {
			gfx_setdraw(y, x);
			mask = data;
			if (hdr.th_type & 2)
				data += rowsz;
			for (plane = 0; plane < nplanes; plane++) {
				gfx_setplane(plane);
				if (mode)
					gfx_bltmask(data, mask, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
				else
					gfx_bltcopy_stub(data, hdr.th_rows, w, rskip, lmask, rmask, bitoff);
				data += rowsz;
			}
		}
		if (getshow())
			mouse_show();
	}
	return hit;
}
