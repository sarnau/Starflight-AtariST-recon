/*
 * thuffrd.c - convert a loaded tile group, and load a Huffman-compressed one.
 *
 * Original: STARFLT.AGO hunk 0, C:0x12EE4..0x1316C (648 bytes, two functions).  Same module as Omega's thuffrd.c
 * (MicroMagic ST toolkit).
 *
 *   C:12EE4  Tconvgrp  walk every tile of a group, Tconv the planar bodies     (Ghidra: tlb_convgrp)
 *   C:1300C  Thuffrd   read a Huffman-packed .TLB body (dead: no packed file)  (tlb_huff_read)
 *
 * Tconvgrp: types 2 and 3 are rows*width bytes past the data; 15 (split tile) has (rows - splitrows)*width, 14 (tall)
 * (rows - 36)*width.  The tile header is {WORD rows; WORD y; WORD x; UBYTE width; UBYTE type}.
 * tlbhdr[] is 10 bytes per group: LONG magic 'TLBR', LONG file length, WORD tile count at +8.
 * toffset[group][] are the tiles' byte offsets within the group (0x184 = 97 longs per group).
 * Differences from Omega: the case-15 arm (Omega has only 2, 3, 14).  Thuffrd returns WORD here (moveq #-1, no ext.w).
 */
#include "sf.h"

struct tlbh {
	LONG tl_magic;
	LONG tl_len;
	WORD tl_count;
};

struct tilehdr {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	UBYTE th_width;
	UBYTE th_type;
};

extern struct tlbh tlbhdr[8];
extern LONG toffset[8][97];
extern WORD tcurgrp;
extern WORD splitrows;
extern BYTE *dbbase, *tdtable;

BYTE *Tlocate();
VOID Tconv(), Error(), unhuff();
WORD Fread();
BYTE group_add_to_group_memory();

VOID Tconvgrp(group)
WORD group;
{
	struct tilehdr hdr;
	BYTE *data;
	BYTE *p;
	WORD i;
	WORD n;
	WORD rows;

	for (i = 0; i < tlbhdr[group].tl_count; i++) {
		if (!(data = Tlocate(group, i, &hdr)))
			return;
		rows = hdr.th_rows;
		switch (hdr.th_type & 15) {
		case 2:
		case 3:
			p = data;
			data += rows * hdr.th_width;
			Tconv(data, p, rows * hdr.th_width);
			break;
		case 15:
			p = data;
			n = hdr.th_width * (rows - splitrows);
			data += n;
			Tconv(data, p, n);
			break;
		case 14:
			p = data;
			n = hdr.th_width * (rows - 36);
			data += n;
			Tconv(data, p, n);
			break;
		}
	}
}

WORD Thuffrd(fd)
WORD fd;
{
	WORD cnt;
	WORD len;
	WORD i;
	WORD lens[97];
	BYTE *src;

	if (!dbbase)
		Error("Can't load Huff");
	cnt = tlbhdr[tcurgrp].tl_count;
	len = cnt * 2;
	if (Fread(fd, lens, len) < len)
		return 0;
	toffset[tcurgrp][0] = (UWORD) (len + 2);
	for (i = 0; i < cnt; i++) {
		len = lens[i];
		src = dbbase + 16000L - len;
		if (Fread(fd, src, len) < len)
			return 0;
		len = *(WORD *) src;
		unhuff(src + 2, dbbase, len, tdtable);
		if (len & 1)
			len++;
		if (!group_add_to_group_memory(dbbase, len))
			return 0;
		toffset[tcurgrp][i + 1] = toffset[tcurgrp][i] + len;
	}
	return -1;
}
