/*
 * glbres.c - reading one part out of a GLB parts file ("GLBR" magic).
 *
 * Original: STARFLT.AGO hunk 0, C:0x15316..0x155FA (740 bytes).  No Omega counterpart (Omega has no GLB files); the shape
 * follows btxres.c: extension appended, callback given to fileproc.  Written from the bytes.
 *
 *   C:15316  glb_read_cb  fileproc callback: read the 12-byte header, check "GLBR" and the part number, sum the part sizes
 *                         from the 16-word size tables (32 bytes per block), Fseek to the part and Fread it to glbdest
 *   C:1546A  glb_load     (disk, name, part, dest) -> size of the part; sets glbpart/glbdest and reads name.GLB
 *   C:154BC  glb_locate   (group, part, &size) -> pointer to the part inside a loaded group, no caller
 *
 * Globals defined here (bss): glbdest (D:96FE, LONG), glbpart (D:9702, WORD), glbsize (D:9704, WORD).
 */
#include "sf.h"
#include "sys.h"
#include "txt.h"

#ifdef ATARI				/* the ST's alone (not in the Amiga build) */

typedef struct {
	LONG gh_magic;
	LONG gh_reserved;
	WORD gh_flags;
	WORD gh_count;
} GLBHDR;
#define GLB_MAGIC	0x474c4252L	/* gh_magic: "GLBR" */
#define GLB_CHUNK	16		/* the part sizes read at a time */

BYTE glb_read_cb(fd)
WORD fd;
{
	GLBHDR hdr;
	LONG off;
	WORD i;
	WORD idx;
	UWORD tbl[GLB_CHUNK];

	if (Fread(fd, &hdr, sizeof(hdr)) != sizeof(hdr))
		return (0);
	if (hdr.gh_magic != GLB_MAGIC) {
		Error("Invalid Parts File");
		return (0);
	}
	if (glbpart < 0 || glbpart >= hdr.gh_count) {
		Error("Invalid part (%d/%d)", glbpart, hdr.gh_count);
		return (0);
	}
	off = 0;
	idx = GLB_CHUNK;
	for (i = 0; i <= glbpart; i++) {
		if (idx >= GLB_CHUNK) {
			if (Fread(fd, tbl, sizeof(tbl)) != sizeof(tbl))
				return (0);
			idx = 0;
		}
		if (i < glbpart)
			off += tbl[idx++];
	}
	glbsize = tbl[idx];
	off += (UWORD) (sizeof(hdr) + (hdr.gh_count << 1));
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
	BYTE path[PATH_LEN];

	glbpart = part;
	glbdest = dest;
	strcpy(path, filename);
	addext(path, "GLB", (BYTE) -1);
	fileproc(disk, path, FA_READ, glb_read_cb);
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
	UWORD tbl[GLB_CHUNK];

	p = group_get_ptr(group);
	memmove_src2dest(p, &hdr, sizeof(hdr));
	p += sizeof(hdr);
	if (hdr.gh_magic != GLB_MAGIC) {
		Error("Invalid Parts File");
		return (0);
	}
	if (part < 0 || part >= hdr.gh_count) {
		Error("Invalid part (%d/%d)", part, hdr.gh_count);
		return (0);
	}
	off = 0;
	idx = GLB_CHUNK;
	for (i = 0; i <= part; i++) {
		if (idx >= GLB_CHUNK) {
			memmove_src2dest(p, tbl, sizeof(tbl));
			p += sizeof(tbl);
			idx = 0;
		}
		if (i < part)
			off += tbl[idx++];
	}
	off += (UWORD) (sizeof(hdr) + (hdr.gh_count << 1));
	*sizep = tbl[idx];
	p = (BYTE *) group_get_ptr(group) + off;
	return (p);
}
#endif
