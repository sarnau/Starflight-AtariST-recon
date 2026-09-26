/*
 * grpwcb.c - write a loaded group out to a file.
 *
 * Original: STARFLT.AGO hunk 0, C:0x14D70..0x14ED6 (358 bytes, two functions, two strings).  Same module as Omega's
 * grpwcb.c (MicroMagic ST toolkit).
 *
 *   C:14D70  grpwcb   fileproc write callback: copies slot wrslot out of FAR memory through a 512-byte buffer and
 *                     Fwrites it; 0 on a short write, else -1                          (Ghidra: mem_grp_write_cb)
 *   C:14E1A  grpwrit  check the group number (0..15) and that it is loaded, point wrslot at its slot and hand grpwcb to
 *                     fileproc in mode 1 (create).  No caller in the game (dead).       (mem_grp_save)
 *
 * wrslot is D:96FC (mem.c owns D:95B2..96FA).  The two strings repeat group_get_ptr's; Aztec does not pool literals.
 */
#include "sf.h"

extern BYTE *grpaddr[17];
extern BYTE grpslot[16];
WORD wrslot;

WORD Fwrite();
VOID Error(), memmove_src2dest(), fileproc();

BYTE grpwcb(fh)
WORD fh;
{
	BYTE *p;
	LONG size;
	LONG left;
	WORD n;
	BYTE buf[512];

	p = grpaddr[wrslot];
	size = (LONG) grpaddr[wrslot + 1] - (LONG) grpaddr[wrslot];
	for (left = size; left > 0; left -= n) {
		if (left >= 512)
			n = 512;
		else
			n = left;
		memmove_src2dest(p, buf, n);
		if (Fwrite(fh, buf, n) < n)
			return (0);
		p = p + n;
	}
	return (-1);
}

VOID grpwrit(disk, name, grp)
BYTE disk;
BYTE *name;
BYTE grp;
{
	if (grp < 0 || grp >= 16)
		Error("Invalid group number (%d)", grp);
	if (grpslot[grp] < 0)
		Error("Refrencing a non-loaded group (%d)", grp);
	wrslot = grpslot[grp];
	fileproc(disk, name, 1, grpwcb);
}
