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
#include "sf.h"
#include "sys.h"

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
