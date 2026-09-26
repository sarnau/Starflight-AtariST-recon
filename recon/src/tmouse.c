/*
 * tmouse.c - a tile as the mouse cursor, and a tile as the palette.
 *
 * Original: STARFLT.AGO hunk 0, C:0x14626..0x147AA (388 bytes, two functions, one string).  Same module as Omega's
 * tmouse.c (MicroMagic ST toolkit).
 *
 *   C:14626  Tmouse      Tmouse(group, tile): copy a tile into a mouse form and moudef() it        (Ghidra: tlb_mouse)
 *   C:1470E  TPallette   TPallette(group, tile, set, mode): a palette tile (type 10) set at once or faded to  (tlb_palette)
 *
 * Tmouse: the header's y/x low bytes become the hotspot, width and height are 16, the first 32 bytes are the mask and each
 * further plane up to numplan() is 32 more; a type with bit 0x80 is a one-plane cursor (only plane 0 copied, others
 * cleared).  tmform (D:93AE, 4 bytes), tmmask (D:93B2, 256) and tmplane (D:94B2, 4 x 64) are bss defined by tlib.c in Omega.
 * The mask copy uses n = 32 as in Omega.  memset_n is memset(ptr, count, value) as in Omega's mem.c.
 */
#include "sf.h"

struct tilehdr {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	UBYTE th_width;
	UBYTE th_type;
};

extern BYTE tmform[4];
extern BYTE tmmask[256];
extern BYTE tmplane[4][64];

BYTE *Tlocate();
VOID memmove_src2dest(), memset_n(), moudef(), Error(), gfx_newpal(), gfx_setpal();
WORD numplan();

VOID Tmouse(group, tile)
WORD group;
WORD tile;
{
	struct tilehdr hdr;
	BYTE *p;
	WORD n;
	WORD i;
	WORD size;

	if (!(p = Tlocate(group, tile, &hdr)))
		return;
	tmform[0] = hdr.th_y;
	tmform[1] = hdr.th_x;
	tmform[2] = tmform[3] = 16;
	size = hdr.th_width * hdr.th_rows;
	n = 32;
	memmove_src2dest(p, tmmask, n);
	p += size;
	for (i = 0; i < numplan(); i++) {
		if (i == 0 || !(hdr.th_type & 0x80))
			memmove_src2dest(p, tmplane[i], n);
		else
			memset_n(tmplane[i], n, 0);
		p += size;
	}
	moudef(tmform);
}

VOID TPallette(group, tile, set, mode)
WORD group;
WORD tile;
BYTE set;
BYTE mode;
{
	struct tilehdr hdr;
	BYTE *p;
	BYTE pal[64];

	if (!(p = Tlocate(group, tile, &hdr)))
		return;
	if ((hdr.th_type & 15) != 10) {
		Error("Invalid TPallette call %d %d", group, tile);
		return;
	}
	memmove_src2dest(p, pal, 64);
	if (set)
		gfx_newpal(pal, mode);
	else
		gfx_setpal(pal);
}
