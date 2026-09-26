/*
 * trender.c - draw one tile body by its type, clipped.
 *
 * Original: STARFLT.AGO hunk 0, C:0x13994..0x13D62 (974 bytes, one function).  Same module as Omega's trender.c
 * (MicroMagic ST toolkit); Starflight's copy differs in the split-tile arm (see below).
 *
 *   C:13994  Trender  Trender(data, rows, width, y, x, type)                      (Ghidra: tlb_render)
 *
 * It returns at once for a tile wholly outside the clip window, takes one plane for a type with bit 0x80 and numplan()
 * otherwise, then goes by the low nibble of the type:
 *   14  a tall tile: drawn as two, the last 36 rows separately;
 *   15  a split tile: masked top and plain bottom; the bottom cap has `splitrows' rows (set by C:13FB8, see tdraw.c) and
 *       the sizes differ for one plane (2 bytes per row unit) and four planes (5);
 *    7  run-length packed: two-word header (Tdim), then rleplot per plane;
 *    5  handed to Trle;
 *   any other type is clipped top, left and right and handed to Tplane.
 * Externals: cliptop D:C372, clipbot D:C374, cliplft D:C376, cliprgt D:C378 (a4 offsets 4374..437a), pixshft=plane_max,
 * scrback=getshow, mouhide=ui_mouse_hide_rect, moudraw=mouse_show, setplan=gfx_setplane, drwmove=gfx_setdraw,
 * rleplot=gfx_rleplot, max=max16.
 */
#include "sf.h"

extern WORD cliptop, clipbot, cliplft, cliprgt;
extern WORD splitrows;

WORD plane_max(), numplan(), max16();
BYTE getshow();
VOID ui_mouse_hide_rect(), mouse_show(), gfx_setplane(), gfx_setdraw(), gfx_rleplot();
VOID Tplane(), Trle();
BYTE *Tdim();

VOID Trender(data, rows, width, y, x, type)
BYTE *data;
WORD rows;
WORD width;
WORD y;
WORD x;
UBYTE type;
{
	BYTE *rle;
	WORD top;
	WORD skipl;
	WORD skipr;
	WORD i;
	WORD planes;
	UWORD size;
	UWORD hdr;

	if (y >= clipbot || y + rows <= cliptop || x >= cliprgt ||
	    x + (width << plane_max()) <= cliplft)
		return;
	planes = (type & 0x80) ? 1 : numplan();
	type &= 15;
	if (type == 14) {
		if (rows > 36)
			Trender(data, rows - 36, width, y, x, 0x82);
		Trender(data + 2 * width * (rows - 36), 36, width, y + rows - 36, x, 0x80);
		return;
	}
	if (type == 15) {
		top = splitrows;
		switch (planes) {
		case 1:
			size = 2 * width * (rows - top);
			i = 0x80;
			break;
		case 4:
			i = 0;
			size = (rows - top) * width * 5;
			break;
		}
		if (rows > top)
			Trender(data, rows - top, width, y, x, i + 2);
		Trender(data + size, top, width, y + rows - top, x, i);
		return;
	}
	size = rows * width;
	if (y < cliptop)
		top = cliptop - y;
	else
		top = 0;
	if (y + rows > clipbot)
		rows = clipbot - y;
	if (x < cliplft)
		skipl = (cliplft - x) >> plane_max();
	else
		skipl = 0;
	if (x + (width << plane_max()) > cliprgt)
		skipr = (x + (width << plane_max()) - cliprgt) >> plane_max();
	else
		skipr = 0;
	y += top;
	x = max16(x, cliplft);
	rows -= top;
	if (type == 7) {
		rle = Tdim(data, &hdr, &size);
		data = rle + hdr;
		if (getshow())
			ui_mouse_hide_rect(y, x, y + rows, x + ((width - skipl - skipr) << plane_max()));
		for (i = 0; i < planes; i++) {
			gfx_setplane(i);
			gfx_setdraw(y, x);
			gfx_rleplot(top, rows, skipl, width - skipl - skipr, rle, data);
			data += size;
		}
		if (getshow())
			mouse_show();
		return;
	}
	if (type == 5) {
		Trle(y, x, rows, width, planes, top, skipl, skipr, data);
		return;
	}
	data += top * width + skipl;
	skipr += skipl;
	width -= skipr;
	if (rows <= 0 || width <= 0)
		return;
	Tplane(data, y, x, size, rows, width, planes, skipr, type);
}
