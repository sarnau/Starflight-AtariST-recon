/*
 * btxres.c - loading and releasing a BTX text resource.
 *
 * Original: STARFLT.AGO hunk 0, C:0x15176..0x15216 (160 bytes).  Omega counterpart: btxres.c (same MicroMagic toolkit source).
 *
 *   C:15176  stub1        empty, no caller             (Ghidra: btx_stub1)
 *   C:1517E  stub2        empty, no caller             (btx_stub2)
 *   C:15186  btx_load     add the extension "btx", reserve the group, read the file through the txt callback
 *                         unless the group was already loaded   (btx_load)
 *   C:151DC  btx_release  free the group                (btx_release)
 *   C:151EE  btx_size     number of texts: the count of the 12-byte header at the start of the group  (btx_size)
 */
#include "sf.h"

typedef struct {
	LONG th_magic;
	LONG th_reserved;
	WORD th_flags;
	WORD th_count;
} TEXTHDR;

extern VOID fileproc();
extern BYTE grpresrv(), txt_resource();
extern VOID grpfree(), addext(), strcpy(), memmove_src2dest();
extern VOID *group_get_ptr();

VOID stub1()
{
}

VOID stub2()
{
}

VOID btx_load(disk, filename, group)
BYTE disk;
BYTE *filename;
WORD group;
{
	BYTE path[79];

	strcpy(path, filename);
	addext(path, "btx", (BYTE) -1);
	if (!grpresrv(path, group))
		fileproc(disk, path, 0, txt_resource);
}

VOID btx_release(group)
WORD group;
{
	grpfree(group);
}

WORD btx_size(group)
WORD group;
{
	TEXTHDR hdr;

	memmove_src2dest(group_get_ptr(group), &hdr, sizeof(hdr));
	return (hdr.th_count);
}
