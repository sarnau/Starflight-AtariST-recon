/*
 * tsave.c - writing a tile library back to disk, and three small group accessors.
 *
 * Original: STARFLT.AGO hunk 0, C:0x134F6..0x136BE (456 bytes, five functions).  Same module as Omega's tsave.c
 * (MicroMagic ST toolkit).
 *
 *   C:134F6  Twrite   fileproc callback: header, offsets, tile data in 16384-byte Fwrites (dead)   (Ghidra: tlb_write_cb)
 *   C:135F8  TSave    "name" + .TLB written through Twrite (dead)                                  (tlb_save)
 *   C:1367C  Tfree    release a group                                                              (tlb_free)
 *   C:13692  Tdrop    release the groups loaded from a file (0 = all)                              (tlb_drop)
 *   C:136A4  Tcount   the tile count of a group (dead)                                             (tlb_count)
 *
 * TSave is TLoad's inverse (the editor that wrote tile libraries is not in the game): tlbhdr, count+1 offsets, then the
 * tile bodies from group memory.  Error string "No such group (%d) '%s'" follows TSave.
 * tsavgrp is the group TSave hands to Twrite.  Tfree calls the a4 stub named grp_release by tools/stubs.csv (grpfree).
 */
#include "sf.h"

struct tlbh {
	LONG tl_magic;
	LONG tl_len;
	WORD tl_count;
};

extern struct tlbh tlbhdr[8];
extern LONG toffset[8][97];
extern WORD tsavgrp;

WORD Fwrite();
VOID *group_get_ptr();
VOID Error(), fileproc(), addext(), strcpy(), grpfree(), grpdrop();

WORD Twrite(fd)
WORD fd;
{
	BYTE *data;
	WORD n;
	LONG total;
	LONG left;

	if (Fwrite(fd, &tlbhdr[tsavgrp], sizeof(struct tlbh)) < sizeof(struct tlbh))
		return 0;
	n = (tlbhdr[tsavgrp].tl_count + 1) * 4;
	if (Fwrite(fd, toffset[tsavgrp], n) < n)
		return 0;
	total = toffset[tsavgrp][tlbhdr[tsavgrp].tl_count];
	data = group_get_ptr(tsavgrp);
	for (left = total; left > 0; left -= n) {
		if (left >= 16384)
			n = 16384;
		else
			n = left;
		if (Fwrite(fd, data, n) < n)
			return 0;
		data += n;
	}
	return -1;
}

VOID TSave(disk, name, group)
BYTE disk;
BYTE *name;
BYTE group;
{
	BYTE path[79];

	if ((tsavgrp = group) < 0) {
		Error("No such group (%d) '%s'", group, name);
		return;
	}
	strcpy(path, name);
	addext(path, "TLB", (BYTE) -1);
	fileproc(disk, path, 1, Twrite);
}

VOID Tfree(group)
BYTE group;
{
	grpfree(group);
}

VOID Tdrop(name)
BYTE *name;
{
	grpdrop(name);
}

WORD Tcount(group)
WORD group;
{
	return (tlbhdr[group].tl_count);
}
