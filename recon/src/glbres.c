/*
 * glbres.c - reading one part out of a GLB parts file ("GLBR" magic).
 *
 * Original: STARFLT.AGO hunk 0, C:0x15316..0x155FA (740 bytes).  No Omega counterpart (Omega has no GLB files); the shape
 * follows btxres.c: extension appended, callback given to fileproc.  Written from the bytes.
 *
 *   C:15316  glb_read_cb  fileproc callback: read the 12-byte header, check "GLBR" and the part number, sum the part sizes
 *                         from the 16-word size tables (32 bytes per block), Fseek to the part and Fread it to glbdest
 *                                                                     (Ghidra: glb_read_cb)
 *   C:1546A  glb_load     (disk, name, part, dest) -> size of the part; sets glbpart/glbdest and reads name.GLB
 *                                                                     (glb_load)
 *   C:154BC  glb_locate   (group, part, &size) -> pointer to the part inside a loaded group, no caller
 *                                                                     (glb_locate)
 *
 * Globals defined here (bss): glbdest (D:96FE, LONG), glbpart (D:9702, WORD), glbsize (D:9704, WORD).
 */
#include "sf.h"

typedef struct {
	LONG gh_magic;
	LONG gh_reserved;
	WORD gh_flags;
	WORD gh_count;
} GLBHDR;

BYTE *glbdest;			/* D:96FE  destination buffer of glb_load */
WORD glbpart;			/* D:9702  part number wanted */
WORD glbsize;			/* D:9704  size of that part; the bss run ends right before dlgbtn.c's dlgitems (D:9706) */

extern WORD Fread();
extern LONG Fseek();
extern VOID Error(), addext(), strcpy(), fileproc(), memmove_src2dest();
extern VOID *group_get_ptr();

BYTE glb_read_cb(fd)
WORD fd;
{
	GLBHDR hdr;
	LONG off;
	WORD i;
	WORD idx;
	UWORD tbl[16];

	if (Fread(fd, &hdr, 12) != 12)
		return (0);
	if (hdr.gh_magic != 0x474c4252L) {
		Error("Invalid Parts File");
		return (0);
	}
	if (glbpart < 0 || glbpart >= hdr.gh_count) {
		Error("Invalid part (%d/%d)", glbpart, hdr.gh_count);
		return (0);
	}
	off = 0;
	idx = 16;
	for (i = 0; i <= glbpart; i++) {
		if (idx >= 16) {
			if (Fread(fd, tbl, 32) != 32)
				return (0);
			idx = 0;
		}
		if (i < glbpart)
			off += tbl[idx++];
	}
	glbsize = tbl[idx];
	off += (UWORD) (12 + (hdr.gh_count << 1));
	if (Fseek(fd, off, 0) < 0)
		return (0);
	return (Fread(fd, glbdest, glbsize) == glbsize);
}

WORD glb_load(disk, filename, part, dest)
BYTE disk;
BYTE *filename;
WORD part;
BYTE *dest;
{
	BYTE path[79];

	glbpart = part;
	glbdest = dest;
	strcpy(path, filename);
	addext(path, "GLB", (BYTE) -1);
	fileproc(disk, path, 0, glb_read_cb);
	return (glbsize);
}

BYTE *glb_locate(group, part, sizep)
WORD group;
WORD part;
WORD *sizep;
{
	GLBHDR hdr;
	BYTE *p;
	LONG off;
	WORD i;
	WORD idx;
	UWORD tbl[16];

	p = group_get_ptr(group);
	memmove_src2dest(p, &hdr, sizeof(hdr));
	p += 12;
	if (hdr.gh_magic != 0x474c4252L) {
		Error("Invalid Parts File");
		return (0);
	}
	if (part < 0 || part >= hdr.gh_count) {
		Error("Invalid part (%d/%d)", part, hdr.gh_count);
		return (0);
	}
	off = 0;
	idx = 16;
	for (i = 0; i <= part; i++) {
		if (idx >= 16) {
			memmove_src2dest(p, tbl, 32);
			p += 32;
			idx = 0;
		}
		if (i < part)
			off += tbl[idx++];
	}
	off += (UWORD) (12 + (hdr.gh_count << 1));
	*sizep = tbl[idx];
	p = (BYTE *) group_get_ptr(group) + off;
	return (p);
}
