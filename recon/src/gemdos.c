/*
 * gemdos.c - the file-related GEMDOS calls as real functions, and the bump allocator.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B61E..0x1B820.  Same module as Omega's gemdos.c (MicroMagic ST toolkit).  The file names are
 * copied to a local buffer and upper-cased before they reach GEMDOS.  The trap wrapper `gemdos()` (C:0x44 region) is the
 * Developer's Kit's; `endgbl` (ldr_freemem, D:0C84) is the address the loader hands over as the first free memory.
 *
 *   C:1B61E  Pterm       (0: restore the loader's sp first)
 *   C:1B63E  Fopen       gemdos 0x3d, 32 callers
 *   C:1B66E  Fcreate     gemdos 0x3c, attribute 0
 *   C:1B69C  Fread       gemdos 0x3f
 *   C:1B6C0  Fwrite      gemdos 0x40
 *   C:1B6E4  Fclose      gemdos 0x3e
 *   C:1B6FA  Fdelete     gemdos 0x41
 *   C:1B726  Frename     gemdos 0x56                                 (dead)
 *   C:1B76C  Fseek       gemdos 0x42
 *   C:1B78C  Fseek128    seek to blk*128                             (dead)
 *   C:1B7C8  get_BSS_top first free memory from the loader
 *   C:1B7D4  stackprobe  address of a local                          (dead)
 *   C:1B7E2  alloc       bump allocator; 0 when within 2040 bytes of the stack
 */
#include "sf.h"
#include "sys.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_dos.c */

#define STACK_RESERVE	2036		/* alloc keeps this many bytes below the stack free */

BYTE *get_BSS_top();

VOID Pterm(retcode)
WORD retcode;
{
	if (!retcode)
		ldr_return();
	gemdos(G_PTERM, retcode);
}

WORD Fopen(fname, mode)
BYTE *fname;
WORD mode;
{
	BYTE name[PATH_LEN];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) gemdos(G_FOPEN, name, mode));
}

WORD Fcreate(fname)
BYTE *fname;
{
	BYTE name[PATH_LEN];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) gemdos(G_FCREATE, name, 0));
}

WORD Fread(handle, buf, count)
WORD handle;
BYTE *buf;
WORD count;
{
	return ((WORD) gemdos(G_FREAD, handle, (LONG) count, buf));
}

WORD Fwrite(handle, buf, count)
WORD handle;
BYTE *buf;
WORD count;
{
	return ((WORD) gemdos(G_FWRITE, handle, (LONG) count, buf));
}

WORD Fclose(handle)
WORD handle;
{
	return ((WORD) gemdos(G_FCLOSE, handle));
}

WORD Fdelete(fname)
BYTE *fname;
{
	BYTE name[PATH_LEN];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) gemdos(G_FDELETE, name));
}

WORD Frename(oldname, newname)
BYTE *oldname;
BYTE *newname;
{
	BYTE name1[PATH_LEN];
	BYTE name2[PATH_LEN];

	strcpy(name1, oldname);
	strupper(name1);
	strcpy(name2, newname);
	strupper(name2);
	return ((WORD) gemdos(G_FRENAME, 0, name1, name2));
}

LONG Fseek(handle, offset, mode)
WORD handle;
LONG offset;
WORD mode;
{
	return (gemdos(G_FSEEK, offset, handle, mode));
}

WORD Fseek128(handle, position)
WORD handle;
UWORD position;
{
	LONG l;

	l = position;
	l = l << 7;
	return (gemdos(G_FSEEK, l, handle, 0) < 0L ? -1 : 0);
}

BYTE *get_BSS_top()
{
	return (ldr_freemem);
}

BYTE *stackprobe()
{
	BYTE here;

	return (&here);
}

VOID *alloc(size)
WORD size;
{
	BYTE *p;

	if (allocTop == NULL)
		allocTop = get_BSS_top();
	if (allocTop + size > (BYTE *) &p - STACK_RESERVE)
		return (NULL);
	p = allocTop;
	allocTop += size;
	return (p);
}
#endif
