/*
 * tload.c - load a .TLB tile library into a group slot.
 *
 * Original: STARFLT.AGO hunk 0, C:0x133A2..0x134F6 (340 bytes, one function + the string "TLB").  Same module as Omega's
 * tload.c (MicroMagic ST toolkit).
 *
 *   C:133A2  TLoad     append ".TLB", reserve the group, fileproc(Tlbread) unless already loaded   (Ghidra: tlb_load)
 *
 * When grpresrv says the library is already in group memory, the table of n+1 words stored at its head is copied back out
 * and toffset[group] rebuilt from it.  group is a BYTE here: the group*10 / group*0x184 indexing goes through _lmul.
 */
#include "sf.h"

struct tlbh {
	LONG tl_magic;
	LONG tl_len;
	WORD tl_count;
};

extern struct tlbh tlbhdr[8];
extern LONG toffset[8][97];
extern WORD tcurgrp;

BYTE grpresrv();
BYTE *group_get_ptr();
VOID fileproc(), addext(), strcpy(), memmove_src2dest();
VOID Tconvgrp();
BYTE Tlbread();

VOID TLoad(disk, filename, group)
BYTE disk;
BYTE *filename;
BYTE group;
{
	UWORD sizes[97];
	WORD i;
	WORD n;
	BYTE path[79];

	strcpy(path, filename);
	addext(path, "TLB", (BYTE) -1);
	if (!grpresrv(path, group)) {
		tcurgrp = group;
		fileproc(disk, path, 0, Tlbread);
		Tconvgrp(group);
	} else {
		memmove_src2dest(group_get_ptr(group), sizes, sizeof(sizes));
		n = tlbhdr[group].tl_count = sizes[0];
		toffset[group][0] = (UWORD) ((n + 1) * 2);
		for (i = 1; i <= n; i++)
			toffset[group][i] = toffset[group][i - 1] + sizes[i];
	}
}
