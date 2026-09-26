/*
 * mem.c - the FAR-memory group allocator: long min/max/alloc, group setup, reserve, fill, drop, look up.
 *
 * Original: STARFLT.AGO hunk 0, C:0x147AA..0x14D70 (1478 bytes, 15 functions, five inline strings).  In Omega this is
 * the tail of txtrule.c (lmin, lmax, lalloc, grpsetup) prepended to grpmem.c; Starflight's group table has 16 groups
 * (Omega: 30), 14-byte file names, and the BYTE tables below.
 *
 *   C:147AA  lmin      smaller of two longs (register params)                 (Ghidra: lib_lmin)
 *   C:147CC  lmax      larger of two longs                                    (lib_lmax)
 *   C:147EE  lalloc    allocate a long size in chunks of 32766 bytes          (mem_lalloc)
 *   C:14848  grpsetup  set up group memory: `pages' K, clamped between what is free and 600000  (mem_grp_setup)
 *   C:14902  grpclear  grpdrop(0)                                              (mem_grp_clear)
 *   C:14912  grpresrv  reserve a group slot for a file; true if it is already loaded   (mem_grp_reserve)
 *   C:14AC4  group_add_to_group_memory(buf, n)  append n bytes to the group being loaded   (mem_grp_append)
 *   C:14B36  grpskip   advance the fill pointer by n, compacting once if full   (mem_grp_skip)
 *   C:14BA2  group_decr_slot_count  give back the reservation                  (mem_grp_decr_count)
 *   C:14BAE  grpfree   mark a group unloaded                                   (mem_grp_free)
 *   C:14BC4  grpdrop   free the groups loaded from a file (0 = all)             (mem_grp_drop)
 *   C:14C3E  grpappf   fileproc callback: read a file into group memory in 512-byte blocks   (mem_grp_read_cb)
 *   C:14CA4  grpload   reserve and read a whole file into a group              (mem_grp_load)
 *   C:14CD8  group_get_ptr  base address of a loaded group                     (mem_grp_ptr)
 *
 * Data (defined here in Omega; addresses in Starflight's data hunk as D:xxxx = a4 offset - 0x1FFE):
 *   grpaddr D:95B2 LONG[17] fill pointer per slot, grpname D:95F6 BYTE[16][14], grpslot D:96D6 BYTE[16] group -> slot,
 *   grplru D:96E6 BYTE[16], grpnum D:96F6, grpend D:96F8, (wrslot D:96FC belongs to grpwcb.c).
 * Differences from Omega: NGROUPS 16; grpappf zeroes the pad byte of an odd read; fname is BYTE[79].
 * Strings after their functions: "Insufficient FAR Memory!" (grpsetup), "Invalid group (%d)", "Group %d in use for '%s'",
 * "FCLoad: too many file groups" (grpresrv), "Out of FAR memory!" (grpskip), "Invalid group number (%d)" and
 * "Refrencing a non-loaded group (%d)" (group_get_ptr).
 */
#include "sf.h"

BYTE *grpaddr[17];
BYTE grpname[16][14];
BYTE grpslot[16];
BYTE grplru[16];
WORD grpnum;
BYTE *grpend;

BYTE *alloc();
VOID Error(), getfilename(), strcpy(), memmove_src2dest(), memset_n(), fileproc();
WORD streqi(), memchr();
WORD Fread();
BYTE grppurg();
VOID grpdel(), grpdrop();
BYTE grpskip(), group_add_to_group_memory(), grpresrv(), grpappf();

LONG lmin(a, b)
register LONG a;
register LONG b;
{
	if (a <= b)
		return (a);
	else
		return (b);
}

LONG lmax(a, b)
register LONG a;
register LONG b;
{
	if (a >= b)
		return (a);
	else
		return (b);
}

BYTE *lalloc(size)
LONG size;
{
	WORD chunk;
	BYTE *base;
	BYTE *p;

	base = 0;
	while (size > 0) {
		if (size > 32766)
			chunk = 32766;
		else
			chunk = size;
		if ((p = alloc(chunk)) == 0)
			return (0);
		if (!base)
			base = p;
		size -= chunk;
	}
	return (base);
}

VOID grpsetup(pages)
WORD pages;
{
	BYTE *base;
	LONG size;

	grpnum = 0;
	memset_n(grpslot, sizeof(grpslot), -1);
	memset_n(grpname, sizeof(grpname), 0);
	size = lmin(lmax((LONG) pages << 10, (LONG) &size - (LONG) alloc(0) - 6144), 600000L);
	base = lalloc(size);
	grpend = base + size;
	grpaddr[0] = base;
	if (size < (LONG) pages << 10)
		Error("Insufficient FAR Memory!");
}

VOID grpclear()
{
	grpdrop(0L);
}

BYTE grpresrv(name, group)
BYTE *name;
WORD group;
{
	WORD i;
	BYTE fname[79];

	getfilename(name, fname);
	fname[13] = 0;
	if (group < 0 || group >= 16)
		Error("Invalid group (%d)", group);
	if (grpslot[group] >= 0)
		Error("Group %d in use for '%s'", group, grpname[grpslot[group]]);
	for (i = 0; i < grpnum; i++) {
		if (streqi(grpname[i], fname)) {
			grpslot[group] = i;
			memmove_src2dest(grplru, grplru + 1, memchr(grplru, grpnum, i));
			grplru[0] = i;
			return (-1);
		}
	}
	if (grpnum >= 16 && !grppurg()) {
		Error("FCLoad: too many file groups");
		return (-1);
	}
	strcpy(grpname[grpnum], fname);
	grpslot[group] = grpnum;
	memmove_src2dest(grplru, grplru + 1, grpnum);
	grplru[0] = grpnum;
	grpnum++;
	grpaddr[grpnum] = grpaddr[grpnum - 1];
	return (0);
}

BYTE group_add_to_group_memory(buf, n)
BYTE *buf;
WORD n;
{
	BYTE *p;
	LONG off;

	off = (LONG) grpaddr[grpnum] - (LONG) grpaddr[grpnum - 1];
	if (!grpskip(n))
		return (0);
	p = grpaddr[grpnum - 1] + off;
	memmove_src2dest(buf, p, n + 1);
	return (-1);
}

BYTE grpskip(n)
WORD n;
{
	BYTE *p;

	do {
		p = grpaddr[grpnum] + n;
		if (p <= grpend) {
			grpaddr[grpnum] = p;
			return (-1);
		}
	} while (grppurg());
	Error("Out of FAR memory!");
	return (0);
}

VOID group_decr_slot_count()
{
	grpnum--;
}

VOID grpfree(group)
WORD group;
{
	grpslot[group] = -1;
}

VOID grpdrop(name)
BYTE *name;
{
	WORD i;
	BYTE fname[79];

	if (!name) {
		grpnum = 0;
		memset_n(grpslot, 16, -1);
	} else {
		getfilename(name, fname);
		fname[13] = 0;
		for (i = 0; i < grpnum; i++)
			if (streqi(grpname[i], fname))
				grpdel(i--);
	}
}

BYTE grpappf(fd)
WORD fd;
{
	WORD n;
	BYTE buf[512];

	while ((n = Fread(fd, buf, 512)) > 0) {
		if (n & 1) {
			buf[n] = 0;
			n++;
		}
		if (!group_add_to_group_memory(buf, n)) {
			n = -1;
			break;
		}
	}
	if (n < 0) {
		group_decr_slot_count();
		return (0);
	}
	return (-1);
}

VOID grpload(disk, name, group)
BYTE disk;
BYTE *name;
WORD group;
{
	if (!grpresrv(name, group))
		fileproc(disk, name, 0, grpappf);
}

BYTE *group_get_ptr(group)
WORD group;
{
	if (group < 0 || group >= 16)
		Error("Invalid group number (%d)", group);
	if (grpslot[group] < 0)
		Error("Refrencing a non-loaded group (%d)", group);
	return (grpaddr[grpslot[group]]);
}
