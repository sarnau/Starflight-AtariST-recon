/*
 * gemdos.c - the file-related GEMDOS calls as real functions, and the bump allocator.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B61E..0x1B820.  Same module as Omega's gemdos.c (MicroMagic ST toolkit).  The file names are
 * copied to a local buffer and upper-cased before they reach GEMDOS.  The trap wrapper `gemdos()` (C:0x44 region) is the
 * Developer's Kit's; `endgbl` (D:0C84) is the address the loader hands over as the first free memory.
 *
 *   C:1B61E  Pterm       (0: restore the loader's sp first)          (Ghidra: dos_pterm)
 *   C:1B63E  Fopen       gemdos 0x3d, 32 callers                     (dos_fopen)
 *   C:1B66E  Fcreate     gemdos 0x3c, attribute 0                    (dos_fcreate)
 *   C:1B69C  Fread       gemdos 0x3f                                 (dos_fread)
 *   C:1B6C0  Fwrite      gemdos 0x40                                 (dos_fwrite)
 *   C:1B6E4  Fclose      gemdos 0x3e                                 (dos_fclose)
 *   C:1B6FA  Fdelete     gemdos 0x41                                 (dos_fdelete)
 *   C:1B726  Frename     gemdos 0x56                                 (dos_frename, dead)
 *   C:1B76C  Fseek       gemdos 0x42                                 (dos_fseek)
 *   C:1B78C  Fseek128    seek to blk*128                             (dos_fseek128, dead)
 *   C:1B7C8  get_BSS_top first free memory from the loader           (mem_free_base)
 *   C:1B7D4  stackprobe  address of a local                          (mem_stackprobe, dead)
 *   C:1B7E2  alloc       bump allocator; 0 when within 2040 bytes of the stack   (mem_alloc)
 */
#include "sf.h"

extern LONG ldr_freemem;
extern BYTE *allocTop;

LONG gemdos();
VOID strcpy(), strupper(), init_return_to_loader();
BYTE *get_BSS_top();

VOID Pterm(retcode)
WORD retcode;
{
	if (!retcode)
		init_return_to_loader();
	gemdos(0x4c, retcode);
}

WORD Fopen(fname, mode)
BYTE *fname;
WORD mode;
{
	BYTE name[79];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) gemdos(0x3d, name, mode));
}

WORD Fcreate(fname)
BYTE *fname;
{
	BYTE name[79];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) gemdos(0x3c, name, 0));
}

WORD Fread(handle, buf, count)
WORD handle;
BYTE *buf;
WORD count;
{
	return ((WORD) gemdos(0x3f, handle, (LONG) count, buf));
}

WORD Fwrite(handle, buf, count)
WORD handle;
BYTE *buf;
WORD count;
{
	return ((WORD) gemdos(0x40, handle, (LONG) count, buf));
}

WORD Fclose(handle)
WORD handle;
{
	return ((WORD) gemdos(0x3e, handle));
}

WORD Fdelete(fname)
BYTE *fname;
{
	BYTE name[79];

	strcpy(name, fname);
	strupper(name);
	return ((WORD) gemdos(0x41, name));
}

WORD Frename(oldname, newname)
BYTE *oldname;
BYTE *newname;
{
	BYTE name1[79];
	BYTE name2[79];

	strcpy(name1, oldname);
	strupper(name1);
	strcpy(name2, newname);
	strupper(name2);
	return ((WORD) gemdos(0x56, 0, name1, name2));
}

LONG Fseek(handle, offset, mode)
WORD handle;
LONG offset;
WORD mode;
{
	return (gemdos(0x42, offset, handle, mode));
}

WORD Fseek128(handle, position)
WORD handle;
UWORD position;
{
	LONG l;

	l = position;
	l = l << 7;
	return (gemdos(0x42, l, handle, 0) < 0L ? -1 : 0);
}

BYTE *get_BSS_top()
{
	return ((BYTE *) ldr_freemem);
}

BYTE *stackprobe()
{
	BYTE here;

	return (&here);
}

BYTE *alloc(size)
WORD size;
{
	BYTE *p;

	if (allocTop == (BYTE *) 0)
		allocTop = get_BSS_top();
	if (allocTop + size > (BYTE *) &p - 2036)
		return ((BYTE *) 0);
	p = allocTop;
	allocTop += size;
	return (p);
}
