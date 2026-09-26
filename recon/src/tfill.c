/*
 * tfill.c - fill a rectangle with a pattern tile.  DEAD CODE (no caller).
 *
 * Original: STARFLT.AGO hunk 0, C:0x14470..0x14626 (438 bytes, one function).  Same module as Omega's tfill.c
 * (MicroMagic ST toolkit).
 *
 *   C:14470  Tfill   Tfill(y1, x1, y2, x2, group, tile): scale both corners, locate the tile, hide the mouse, then per
 *                    bit plane pattern-fill the rectangle (gfx_patfill = Omega's drwpat).  A tile of 16 rows or fewer is
 *                    one 16-word pattern per plane repeated down the whole height; a taller one is a cap of up to 16
 *                    rows followed by a repeating body.                                   (Ghidra: tlb_fill)
 */
#include "sf.h"

struct tilehdr {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	UBYTE th_width;
	UBYTE th_type;
};

BYTE *Tlocate();
VOID scalexy(), ui_mouse_hide_rect(), gfx_setplane(), gfx_setdraw(), gfx_patfill(), mouse_show();
WORD plane_max(), numplan(), min16();
BYTE getshow();

VOID Tfill(y1, x1, y2, x2, group, tile)
WORD y1;
WORD x1;
WORD y2;
WORD x2;
WORD group;
WORD tile;
{
	struct tilehdr hdr;
	BYTE *pat;
	WORD plane;
	WORD rows;

	scalexy(y1, x1, &y1, &x1);
	scalexy(y2, x2, &y2, &x2);
	if (y2 <= y1 || x2 <= x1)
		return;
	if (!(pat = Tlocate(group, tile, &hdr)))
		return;
	x2 -= x1;
	y2 -= y1;
	if (getshow())
		ui_mouse_hide_rect(y1, x1, y2, x2);
	if (hdr.th_rows > 16) {
		rows = min16(hdr.th_rows - 16, 16);
		for (plane = 0; plane < numplan(); plane++) {
			gfx_setplane(plane);
			gfx_setdraw(y1, x1);
			gfx_patfill(rows, x2 >> plane_max(), pat + plane * hdr.th_rows * 2, 0);
			if (y2 > rows)
				gfx_patfill(y2 - rows, x2 >> plane_max(), pat + plane * hdr.th_rows * 2 + rows * 2, 0);
		}
	} else {
		for (plane = 0; plane < numplan(); plane++) {
			gfx_setplane(plane);
			gfx_setdraw(y1, x1);
			gfx_patfill(y2, x2 >> plane_max(), pat + plane * 32, 0);
		}
	}
	if (getshow())
		mouse_show();
}
