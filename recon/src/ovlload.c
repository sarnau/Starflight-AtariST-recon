/*
 * ovlload.c - the overlay file reader: GEMDOS read wrapper, the read callback and the loader.
 *
 * Original: STARFLT.AGO hunk 0, C:0x148C..0x1628.  Ghidra names in brackets.  See analysis/90-overlay-system.md.
 *
 *   C:0148C  file_read    GEMDOS Fread(handle, count, buffer): gemdos(0x3F, ...)             (file_read)
 *   C:014AC  ovl_read_cb  fileproc callback: skip the hunk long, read the size (longs), read the body into ovbuf  (ovl_read_cb)
 *   C:01512  ovl_load     called by the manager: returns the address of the overlay buffer.  fh >= 0: seek into the open
 *                         load file (dead in the shipping tree); else read "O%02d.OVL" (disk A for overlay 0, else B) through fileproc.
 *                                                                                              (ovl_load)
 *
 * ovl_read_cb -> file_read is a bsr.b (same file).  The inline string "O%02d.OVL" ends the module.
 */
#include "sf.h"

extern LONG ovbuf;		/* D:9160 the overlay buffer */

WORD Fread();
LONG Fseek(), gemdos();
VOID fileproc();
WORD sprintf();
BYTE ovl_read_cb();

LONG file_read(fh, buf, count)
WORD fh;
BYTE *buf;
LONG count;
{
	return gemdos(0x3f, fh, count, buf);
}

BYTE ovl_read_cb(fh)
WORD fh;
{
	LONG size;

	if (Fread(fh, &size, 4) != 4 || Fread(fh, &size, 4) != 4)
		return 0;
	size <<= 2;
	return file_read(fh, ovbuf, size) == size;
}

LONG ovl_load(fh, filepos, hunktab, n)
LONG fh;
BYTE *filepos;
LONG *hunktab;
LONG n;
{
	LONG size, hn;
	BYTE name[10];

	if (fh < 0) {
		n >>= 3;
		ovbuf = hunktab[n + 3];
		sprintf(name, "O%02d.OVL", (WORD) n);
		fileproc(n ? 'B' : 'A', name, 0, ovl_read_cb);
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
