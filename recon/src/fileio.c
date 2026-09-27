/*
 * fileio.c - path searching and file name helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B2B6..0x1B50E.  Same module as Omega's fileio.c (MicroMagic ST toolkit); the string pool
 * ("A:", "\etc", "\bin") sits after fopensearch.  `fs_sep` (D:37F4, initialised '\\') is this file's data: which separator this
 * TOS answers with; fsdrive.c sets it, appendsep() writes it.
 *
 *   C:1B2B6  fopensearch  try name, then A: / \etc / \bin by type   (Ghidra: file_open_search)
 *   C:1B3F2  Fsize        file length via Fseek(0,end) and back     (file_size)
 *   C:1B440  addext       append ".ext" if none (or forced)         (file_addext)
 *   C:1B4C6  appendsep    add a path separator if missing           (file_append_sep)
 */
#include "sf.h"

BYTE fs_sep = '\\';

LONG gemdos();
WORD Fopen(), strlen();
VOID strcpy(), strcat(), appendsep();

WORD fopensearch(filename, mode, type, resolved)
BYTE *filename;
WORD mode;
BYTE type;
BYTE *resolved;
{
	BYTE name[79];
	BYTE paths[256];
	BYTE *q;
	WORD h;

	if ((h = Fopen(filename, mode)) >= 0) {
		if (resolved)
			strcpy(resolved, filename);
		return (h);
	}
	paths[0] = '\0';
	strcpy(paths, "A:");
	for (q = paths; *q; q++)
		if (*q == ';')
			*q = '\0';
	if (type == 1) {
		strcpy(++q, "\\etc");
		q += 4;
	} else if (type == 2) {
		strcpy(++q, "\\bin");
		q += 4;
	}
	q[1] = '\0';
	q = paths;
	while (*q) {
		strcpy(name, q);
		appendsep(name);
		strcat(name, filename);
		if ((h = Fopen(name, mode)) >= 0) {
			if (resolved)
				strcpy(resolved, name);
			return (h);
		}
		while (*q++)
			;
	}
	return (-1);
}

LONG Fsize(handle)
WORD handle;
{
	LONG cpos;
	LONG epos;

	cpos = gemdos(0x42, 0L, handle, 1);
	epos = gemdos(0x42, 0L, handle, 2);
	gemdos(0x42, cpos, handle, 0);
	return (epos);
}

VOID addext(path, ext, force)
BYTE *path;
BYTE *ext;
BYTE force;
{
	BYTE *p;
	BYTE *end;

	p = end = path + strlen(path);
	while (p > path && *p != '.' && *p != '/' && *p != '\\')
		p--;
	if (*p != '.')
		p = end;
	if (force || *p == '\0') {
		*p++ = '.';
		strcpy(p, ext);
	}
}

VOID appendsep(path)
BYTE *path;
{
	BYTE *p;

	p = path + strlen(path) - 1;
	if (*p != '/' && *p != '\\') {
		p++;
		*p = fs_sep;
		p++;
		*p = '\0';
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:37F5 1 bytes */
BYTE fileio_pad = 0;
