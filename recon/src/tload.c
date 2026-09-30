/*
 * tload.c - load a .TLB tile library into a group slot.
 *
 * Original: STARFLT.AGO hunk 0, C:0x133A2..0x134F6 (340 bytes, one function + the string "TLB").  Same module as Omega's
 * tload.c (MicroMagic ST toolkit).
 *
 *   C:133A2  TLoad     append ".TLB", reserve the group, fileproc(Tlbread) unless already loaded
 *
 * When grpresrv says the library is already in group memory, the table of n+1 words stored at its head is copied back out
 * and toffset[group] rebuilt from it.  group is a BYTE here: the group*10 / group*0x184 indexing goes through _lmul.
 */
#include "sf.h"
#include "sys.h"
#include "gfx.h"


VOID TLoad(disk, filename, group)
BYTE disk;
BYTE *filename;
BYTE group;
{
	UWORD sizes[TLB_MAXTILES + 1];	/* the count, then the tiles' sizes */
	WORD i;
	WORD n;
	BYTE path[PATH_LEN];

	strcpy(path, filename);
	addext(path, "TLB", (BYTE) -1);
	if (!grpresrv(path, group)) {
		tcurgrp = group;
		fileproc(disk, path, FA_READ, Tlbread);
		Tconvgrp(group);
	} else {
		memmove_src2dest(group_get_ptr(group), sizes, sizeof(sizes));
		n = tlbhdr[group].tl_count = sizes[0];
		toffset[group][0] = (UWORD) ((n + 1) * 2);
		for (i = 1; i <= n; i++)
			toffset[group][i] = toffset[group][i - 1] + sizes[i];
	}
}
