/*
 * tdraw.c - draw a tile: the three tile renderers Tdrawp dispatches to, Tdrawp, Tdraw, and small helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x13D62..0x14008 (678 bytes, eight functions).  In Omega this is two modules
 * (tdrawn.c and tdraw.c); in Starflight it is one: Tdraw8/Tdraw13 call Tdrawp with a short `bsr.b', which the assembler
 * only emits within one object file.  Two extra functions are only in Starflight.
 *
 *   C:13D62  Tdrawn      move back by the row hotspot and Trender the tile    (Ghidra: tlb_draw_n)
 *   C:13DAE  Tdraw8      composite tile of records {UBYTE tile; UBYTE dy; WORD dx}      (tlb_draw8)
 *   C:13E24  Tdraw13     composite tile of records {UBYTE tile; UBYTE pad; WORD dy; WORD dx}   (tlb_draw13)
 *   C:13E98  Tdrawp      tile in pixels: locate, hotspot, dispatch on the type          (tlb_drawp)
 *   C:13F50  Tdraw       logical position: scalexy, then Tdrawp (14 callers)            (tlb_draw)
 *   C:13F84  Tdraw2      byte-identical copy of Tdraw (dead; name invented)             (tlb_draw_dup)
 *   C:13FB8  Tsplit      set splitrows = (numplan == 1 ? 2n : n)  (Starflight only)     (tlb_set_split_rows)
 *   C:13FDE  pixfrac     sub-pixel remainder of a column                                (tlb_pixfrac)
 *
 * The tile header (Tlocate copies it out, 8 bytes): WORD rows, WORD y (row hotspot), WORD x (column hotspot), UBYTE width,
 * UBYTE type.  Type low nibble 13 -> Tdraw13, (type & 10) == 8 -> Tdraw8, anything else Tdrawn (which applies the row
 * hotspot itself; for Tdraw8/13 the y word holds a record count in its high byte and a y offset in its low byte).
 * splitrows (D:93A8) is the row count of the bottom cap of tall/split tiles; Trender/Tconvgrp read it.
 * pixmask[] = {1,3,7,15} is tlib.c's table at D:2AD8.
 */
#include "sf.h"

struct tilehdr {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	UBYTE th_width;
	UBYTE th_type;
};

extern BYTE pixmask[];
WORD splitrows;

BYTE *Tlocate();
VOID Trender(), memmove_src2dest(), scalexy();
WORD plane_max(), numplan();
VOID Tdrawp();

VOID Tdrawn(y, x, h, data, group)
WORD y;
WORD x;
struct tilehdr *h;
BYTE *data;
BYTE group;
{
	WORD w;

	y -= h->th_y;
	w = h->th_width;
	Trender(data, h->th_rows, w, y, x, h->th_type);
}

VOID Tdraw8(y, x, h, data, group)
WORD y;
WORD x;
struct tilehdr *h;
BYTE *data;
BYTE group;
{
	struct {
		UBYTE p_tile;
		UBYTE p_y;
		WORD p_x;
	} p;
	WORD n;

	y -= h->th_y & 0xff;
	n = (h->th_y >> 8) & 0xff;
	while (--n >= 0) {
		memmove_src2dest(data, &p, 4);
		data += 4;
		Tdrawp(p.p_y + y, x + p.p_x, group, p.p_tile);
	}
}

VOID Tdraw13(y, x, h, data, group)
WORD y;
WORD x;
struct tilehdr *h;
BYTE *data;
BYTE group;
{
	struct {
		UBYTE p_tile;
		UBYTE p_pad;
		WORD p_y;
		WORD p_x;
	} p;
	WORD n;

	y -= h->th_y & 0xff;
	for (n = (h->th_y >> 8) & 0xff; --n >= 0;) {
		memmove_src2dest(data, &p, 6);
		data += 6;
		Tdrawp(y + p.p_y, x + p.p_x, group, p.p_tile);
	}
}

VOID Tdrawp(y, x, group, tile)
WORD y;
WORD x;
BYTE group;
BYTE tile;
{
	struct tilehdr hdr;
	BYTE *data;

	if (!(data = Tlocate(group, tile, &hdr)))
		return;
	x -= hdr.th_x;
	if ((hdr.th_type & 15) == 13)
		Tdraw13(y, x, &hdr, data, group);
	else if ((hdr.th_type & 10) == 8)
		Tdraw8(y, x, &hdr, data, group);
	else
		Tdrawn(y, x, &hdr, data, tile);
}

VOID Tdraw(y, x, group, tile)
WORD y;
WORD x;
WORD group;
WORD tile;
{
	scalexy(y, x, &y, &x);
	Tdrawp(y, x, group, tile);
}

VOID Tdraw2(y, x, group, tile)
WORD y;
WORD x;
WORD group;
WORD tile;
{
	scalexy(y, x, &y, &x);
	Tdrawp(y, x, group, tile);
}

VOID Tsplit(n)
WORD n;
{
	if (numplan() == 1)
		splitrows = n + n;
	else
		splitrows = n;
}

WORD pixfrac(n)
WORD n;
{
	return ((pixmask[plane_max()] & n) << (3 - plane_max()));
}
