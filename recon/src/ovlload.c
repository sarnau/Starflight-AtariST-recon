/*
 * ovlload.c - the overlay file reader: GEMDOS read wrapper, the read callback and the loader.
 *
 * Original: STARFLT.AGO hunk 0, C:0x148C..0x1628.  See analysis/90-overlay-system.md.
 *
 *   C:0148C  file_read    GEMDOS Fread(handle, count, buffer): gemdos(G_FREAD, ...)
 *   C:014AC  ovl_read_cb  fileproc callback: skip the hunk long, read the size (longs), read the body into ovbuf
 *   C:01512  ovl_load     called by the manager: returns the address of the overlay buffer.  fh >= 0: seek into the open
 *                         load file (dead in the shipping tree); else read "O%02d.OVL" (disk A for overlay 0, else B)
 *                         through fileproc.
 *
 * ovl_read_cb -> file_read is a bsr.b (same file).  The inline string "O%02d.OVL" ends the module.
 */
#ifdef AMIGA
#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/dos.h>
#endif
#include "sf.h"
#include "sys.h"
#ifdef AMIGA
#include "amiga.h"

/*
 * The Amiga's: called by Manx's segment loader with the program file it keeps open (ovfopen) and the BPTR of the
 * segment table, positioned before an overlay's hunk: skip the hunk header, read the hunk number and its size, read the
 * body into new memory laid out as an AmigaDOS segment (its size, the link to the next one, the code) and enter that
 * segment's BPTR in the table.  The USA build's ovl_load on AmigaDOS calls.
 */
LONG ovl_load(fh, hunktab)
LONG fh;
LONG hunktab;
{
	LONG size, hn;
	ULONG *mem;
	LONG *tab;

	if (Seek(fh, 8L, (LONG) OFFSET_CURRENT) < 0)
		return (0);
	if (Read(fh, &hn, 4L) != 4)
		return (0);
	if (Seek(fh, 16L, (LONG) OFFSET_CURRENT) < 0)
		return (0);
	if (Read(fh, &size, 4L) != 4)
		return (0);
	size <<= 2;
	if (!(mem = (ULONG *) AllocMem(size + 8, MEMF_PUBLIC)))
		return (0);
	if (Read(fh, mem + 2, size) != size) {
		FreeMem(mem, size + 8);
		return (0);
	}
	mem[0] = size + 8;
	mem[1] = 0;
	tab = (LONG *) (hunktab << 2);
	tab[hn] = ((LONG) mem + 4) >> 2;
	return (((LONG) mem + 4) >> 2);
}
#else

#if !SF_USA
BYTE ovl_read_cb();
#endif

LONG file_read(fh, buf, count)
WORD fh;
BYTE *buf;
LONG count;
{
	return gemdos(G_FREAD, fh, count, buf);
}

#if SF_USA
/* the USA build: the overlays are hunks of STARFLT.AGO itself, read from the load file the loader keeps open */
BYTE *ovl_load(fh, filepos, hunktab)
LONG fh;
LONG filepos;
BYTE **hunktab;
{
	LONG size, hn;
	BYTE *buf;
	LONG pos;
	WORD f;

	f = fh;
	if (Fseek(f, filepos + 8, 0) < 0)
		return 0;
	if (Fread(f, &hn, 4) != 4)
		return 0;
	if (Fseek(f, 16L, 1) < 0)
		return 0;
	if (Fread(f, &size, 4) != 4)
		return 0;
	size <<= 2;
	buf = hunktab[hn];
	if (file_read(f, buf, size) != size)
		return 0;
	return buf;
}
#else
BYTE ovl_read_cb(fh)
WORD fh;
{
	LONG size;

	if (Fread(fh, &size, 4) != 4 || Fread(fh, &size, 4) != 4)
		return 0;
	size <<= 2;
	return file_read(fh, ovbuf, size) == size;
}

BYTE *ovl_load(fh, filepos, hunktab, n)
LONG fh;
LONG filepos;
BYTE **hunktab;
LONG n;
{
	LONG size, hn;
	BYTE name[10];

	if (fh < 0) {
		n >>= 3;
		ovbuf = hunktab[n + 3];
		sprintf(name, "O%02d.OVL", (WORD) n);
		fileproc(n ? 'B' : 'A', name, FA_READ, ovl_read_cb);
	} else {
		if (Fseek((WORD) fh, filepos + 12, 0) < 0)
			return 0;
		if (Fread((WORD) fh, &hn, 4) != 4)
			return 0;
		if (Fseek((WORD) fh, 12L, 1) < 0)
			return 0;
		if (Fread((WORD) fh, &size, 4) != 4)
			return 0;
		size <<= 2;
		ovbuf = hunktab[hn];
		if (file_read((WORD) fh, ovbuf, size) != size)
			return 0;
	}
	return ovbuf;
}
#endif
#endif
