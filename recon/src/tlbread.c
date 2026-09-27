/*
 * tlbread.c - the per-file callback that reads a .TLB tile library.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1316C..0x133A2 (566 bytes, one function + two strings).  Same module as Omega's
 * tlbread.c (MicroMagic ST toolkit).
 *
 *   C:1316C  Tlbread   fileproc callback: 10-byte header 'TLBR', n+1 long offsets, body      (Ghidra: tlb_read_cb)
 *
 * Its only reference is the pea inside TLoad (C:133A2), which passes it to fileproc.  A negative count marks a Huffman-packed
 * library (Thuffrd, dead); otherwise the body goes into group memory behind a table of n+1 words (reserved first with
 * grpskip, filled last: the count, then each tile's length), so every offset moves up by the size of that table.
 * tlbhdr[] is 10 bytes per group (LONG 'TLBR', LONG length, WORD count).
 */
#include "sf.h"

struct tlbh {
	LONG tl_magic;
	LONG tl_len;
	WORD tl_count;
};

struct tlbh tlbhdr[8];		/* D:C3D4 */
LONG toffset[8][97];		/* D:C424 */
extern WORD tcurgrp;

WORD Fread();
VOID Error(), memmove_src2dest();
BYTE grpskip();
WORD Thuffrd();
BYTE grpappf();
VOID *group_get_ptr();

BYTE Tlbread(fd)
WORD fd;
{
	WORD nbytes;
	WORD i;
	WORD sizes[97];
	WORD n;
	BYTE ok;

	if (Fread(fd, &tlbhdr[tcurgrp], sizeof(struct tlbh)) < sizeof(struct tlbh)
	    || tlbhdr[tcurgrp].tl_magic != 0x544c4252L) {
		Error("Tile library invalid at header.");
		return 0;
	}
	if (tlbhdr[tcurgrp].tl_count < 0) {
		if (Fread(fd, &n, sizeof(n)) < sizeof(n))
			return 0;
		tlbhdr[tcurgrp].tl_count = n;
		grpskip((n + 1) * 2);
		ok = Thuffrd(fd);
	} else {
		nbytes = (tlbhdr[tcurgrp].tl_count + 1) * 4;
		if (Fread(fd, toffset[tcurgrp], nbytes) < nbytes) {
			Error("Tile library read error on offsets");
			return 0;
		}
		n = tlbhdr[tcurgrp].tl_count;
		nbytes = (n + 1) * 2;
		grpskip(nbytes);
		for (i = 0; i <= n; i++)
			toffset[tcurgrp][i] += nbytes;
		ok = grpappf(fd);
	}
	sizes[0] = n;
	for (i = 1; i <= n; i++)
		sizes[i] = toffset[tcurgrp][i] - toffset[tcurgrp][i - 1];
	memmove_src2dest(sizes, group_get_ptr(tcurgrp), (n + 1) * 2);
	return ok;
}
