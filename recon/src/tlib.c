/*
 * tlib.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: grpmem, tlib.
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"

/*
 * grpmem: group (tile) memory setup and teardown.
 *
 * Original: STARFLT.AGO hunk 0, C:0x12CC6..0x12CF8 (50 bytes, two functions).  Omega's sndidle.c ends with the same pair
 * (grpinit: grpsetup + Tnoclip; grpterm: Tdrop(0) + grpclear); Starflight's grpinit also sets the split rows.
 *
 *   C:12CC6  grpinit  grpinit(pages): set up group memory (C:14848), clip to the whole screen (C:12E86), split rows 8 (C:13FB8)
 *                                                                                        (Ghidra: mem_grp_init)
 *   C:12CE4  grpterm  drop every loaded group and clear group memory                       (mem_grp_term)
 */
VOID grpsetup(), Tsplit(), Tdrop(), grpclear();

VOID grpinit(pages)
WORD pages;
{
	grpsetup(pages);
	Tnoclip();
	Tsplit(8);
}

VOID grpterm()
{
	Tdrop(NULL);
	grpclear();
}

/*
 * tlib: the head of the tile library.
 *
 * Original: STARFLT.AGO hunk 0, C:0x12CF8..0x12EE4 (492 bytes, twelve functions).  Same module as Omega's tlib.c
 * (MicroMagic ST toolkit); in Starflight the code is at 0x12CF8 and the inline strings follow the functions that use them.
 *
 *   C:12CF8  DBInit    allocate the tile database (dead)               (Ghidra: tlb_db_init)
 *   C:12D3C  DBaddr    its base (dead)                                 (tlb_db_addr)
 *   C:12D48  Tlocate   a tile's header and data within its group       (tlb_locate)
 *   C:12D9C  Tdim      two words off the front of a packed tile        (tlb_dim)
 *   C:12DCE  TDecode   read the Huffman decode table                   (tlb_decode_read)
 *   C:12E40  Ttable    open table.dec and run TDecode on it (dead)     (tlb_table_open)
 *   C:12E68  Tclip     set the clip window                             (gfx_clip_set)
 *   C:12E86  Tnoclip   clip to the whole screen                        (gfx_clip_none)
 *   C:12E92  Tsvclip   save the clip window and set a new one (dead)   (gfx_clip_save_set)
 *   C:12EB4  Trsclip   restore it (dead)                               (gfx_clip_restore)
 *   C:12EC0  Tsetmap   empty                                           (tlb_setmap)
 *   C:12EC8  Tconv     empty per-platform hook (three register params) (tlb_conv)
 *
 * Differences from Omega: DBInit here also remembers the size in a second word; TDecode's Fsize/Fread use plain WORD
 * lengths; toffset is [8][97] longs (group*0x184 + tile*4).
 */
VOID *lalloc();
LONG Fsize();
VOID scrrect();


/*
 * Data of this file in Omega's tlib.c (the addresses are Starflight's a4-relative data hunk, D:xxxx): dbbase D:2AD4,
 * pixmask D:2AD8, lftmask D:2ADC and rgtmask D:2AFC (used by tblit.c/tdraw.c); the bss of the tile layer: tcurgrp D:93A0
 * (tlbread.c, tload.c), tsavgrp D:93A2 (tsave.c), tdtable D:93A4, splitrows D:93A8 (tdraw.c), dbsize D:93AA, tmform D:93AE,
 * tmmask D:93B2, tmplane D:94B2 (tmouse.c).  Only code and inline strings are verified so far; the order of the bss
 * variables is not.  tlbhdr D:C3D4 (8 x 10 bytes) and toffset D:C424 (8 x 97 longs) are defined in tlbread.c.
 */
BYTE *dbbase = 0;
BYTE pixmask[] = { 1, 3, 7, 15 };
WORD lftmask[] = {
	0xffff, 0x7fff, 0x3fff, 0x1fff, 0x0fff, 0x07ff, 0x03ff, 0x01ff,
	0x00ff, 0x007f, 0x003f, 0x001f, 0x000f, 0x0007, 0x0003, 0x0001
};
WORD rgtmask[] = {
	0xffff, 0xfffe, 0xfffc, 0xfff8, 0xfff0, 0xffe0, 0xffc0, 0xff80,
	0xff00, 0xfe00, 0xfc00, 0xf800, 0xf000, 0xe000, 0xc000, 0x8000
};
extern WORD tsavgrp;
extern BYTE *tdtable;
extern LONG dbsize;
extern BYTE tmform[4];
extern BYTE tmmask[256];
extern BYTE tmplane[4][64];

VOID DBInit(size)
LONG size;
{
	dbbase = lalloc(size);
	if (!dbbase)
		Error("Out of memory in DBInit");
	dbsize = size;
}

BYTE *DBaddr()
{
	return (dbbase);
}

BYTE *Tlocate(group, tile, hdr)
WORD group;
WORD tile;
BYTE *hdr;
{
	BYTE *p;

	p = (BYTE *) group_get_ptr(group) + toffset[group][tile];
	memmove_src2dest(p, hdr, 8);
	return (p + 8);
}

BYTE *Tdim(p, a, b)
BYTE *p;
WORD *a;
WORD *b;
{
	WORD w[2];

	memmove_src2dest(p, w, 4);
	*a = w[0];
	*b = w[1];
	return (p + 4);
}

BYTE TDecode(fd)
WORD fd;
{
	WORD n;

	if (!tdtable) {
		n = Fsize(fd);
		if (!(tdtable = alloc(n))) {
			Error("Out of memory on TDecode");
			return (0);
		}
	}
	return (Fread(fd, tdtable, n) == n);
}

VOID Ttable()
{
	fileproc('A', "table.dec", 0, TDecode);
}

VOID Tclip(a, b, c, d)
WORD a, b, c, d;
{
	setclip(a, b, c, d);
}

VOID Tnoclip()
{
	scrfull();
}

VOID Tsvclip(a, b, c, d)
WORD a, b, c, d;
{
	savrect();
	scrrect(a, b, c, d);
}

VOID Trsclip()
{
	resrect();
}

VOID Tsetmap(map)
BYTE *map;
{
}

VOID Tconv(src, dst, n)
register BYTE *src;
register BYTE *dst;
register WORD n;
{
}
