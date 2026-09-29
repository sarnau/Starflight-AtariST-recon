/*
 * tmouse.c - a tile as the mouse cursor, and a tile as the palette.
 *
 * Original: STARFLT.AGO hunk 0, C:0x14626..0x147AA (388 bytes, two functions, one string).  Same module as Omega's
 * tmouse.c (MicroMagic ST toolkit).
 *
 *   C:14626  Tmouse      Tmouse(group, tile): copy a tile into a mouse form and moudef() it
 *   C:1470E  TPallette   TPallette(group, tile, set, mode): a palette tile (TT_PALETTE) set at once or faded to
 *
 * Tmouse: the header's y/x low bytes become the hotspot, width and height are 16, the first 32 bytes are the mask and each
 * further plane up to numplan() is 32 more; a type with bit 0x80 is a one-plane cursor (only plane 0 copied, others
 * cleared).  tmform (D:93AE, a struct mcursor: the header, the mask at D:93B2, the planes at D:94B2) is bss defined by tlib.c
 * in Omega (there three arrays tmform, tmmask, tmplane).
 * The mask copy uses n = 32 as in Omega.  memset_n is memset(ptr, count, value) as in Omega's mem.c.
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"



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
	tmform.mc_hoty = hdr.th_y;
	tmform.mc_hotx = hdr.th_x;
	tmform.mc_w = tmform.mc_h = 16;
	size = hdr.th_width * hdr.th_rows;
	n = 32;
	memmove_src2dest(p, tmform.mc_mask, n);
	p += size;
	for (i = 0; i < numplan(); i++) {
		if (i == 0 || !(hdr.th_type & TT_ONEPLANE))
			memmove_src2dest(p, tmform.mc_image[i], n);
		else
			memset(tmform.mc_image[i], n, 0);
		p += size;
	}
	moudef(&tmform);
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
	if ((hdr.th_type & TT_KIND) != TT_PALETTE) {
		Error("Invalid TPallette call %d %d", group, tile);
		return;
	}
	memmove_src2dest(p, pal, 64);
	if (set)
		newpal(pal, mode);
	else
		setpal(pal);
}
