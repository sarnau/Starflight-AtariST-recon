/*
 * am_dos.c - the Amiga's GEMDOS: the toolkit's file and memory calls on AmigaDOS and exec (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x13CD2..0x13E64, C:0x13FF6..0x143A0 (two parts: sf.h's PART).  The ST's
 * gemdos.c in the Amiga's terms: a GEMDOS handle is a slot of fhtab, which holds the AmigaDOS file handle (-1: free);
 * Fseek takes GEMDOS's modes; memory comes from exec, refused when it would leave less than 48 bytes.
 *
 *   C:13CD2  fhfree     the first free slot, or -1
 *   C:13D02  Fcreate    open a new file (MODE_NEWFILE) into a free slot
 *   C:13D4A  Fdelete    DeleteFile: 0, or -1
 *   C:13D6C  conyesno   a question on the CLI: Y, y or Space yes (-1), N, n, Backspace or Delete no (0)  (no caller)
 *   C:13DF0  alloc      n bytes of public memory, 0 when the largest block is not 48 bytes larger
 *   C:13E2C  lalloc     the same for a long size
 *   (C:13E64..13FF6 stdio.c and ctype.c)
 *   C:13FF6  conputc    a character to the CLI
 *   C:1400A  conwrite   Write(Output(), &c, 1)
 *   C:14028  Fopen      open an existing file (MODE_OLDFILE; the mode is not looked at) into a free slot
 *   C:1406C  Fwrite     Write
 *   C:14098  Fseek128   to block blk (of 128 bytes) from the start                              (no caller)
 *   C:140C6  Fseek      GEMDOS's mode 0 / 1 / 2 as OFFSET_BEGINNING / CURRENT / END; the new position, or -1
 *   C:1413E  Fsize      the file's size: to the end and back
 *   C:14184  prefixmatch  is s (all of it) a case-insensitive prefix of t: -1, else 0
 *   C:141D0  atoi       counting down, as the ST's memlib.c
 *   C:14228  conrs      read a line from the CLI into s (at most maxlen - 1 characters, Backspace edits)
 *   C:142A2  min, C:142C4 max, C:142E6 abs
 *   C:14302  strcmp     -1, 0 or 1
 *   C:14340  Fread      Read
 *   C:1436C  Fclose     Close and free the slot
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/dos.h>
#include "sf.h"
#include "sys.h"
#include "amiga.h"

#define NHANDLES	8

#if PART(1)
/* D:188C the AmigaDOS handle of each GEMDOS handle; -1: free */
LONG fhtab[NHANDLES] = { -1, -1, -1, -1, -1, -1, -1, -1 };


WORD fhfree()
{
	register WORD i;

	for (i = 0; i < NHANDLES; i++)
		if (fhtab[i] == -1L)
			return (i);
	return (-1);
}

WORD Fcreate(name, attr)
register BYTE *name;
register WORD attr;
{
	register LONG fh;
	register WORD slot;

	if ((slot = fhfree()) < 0)
		return (-1);
	if (!(fh = Open(name, (LONG) MODE_NEWFILE)))
		return (-1);
	fhtab[slot] = fh;
	return (slot);
}

WORD Fdelete(name)
register BYTE *name;
{
	if (!DeleteFile(name))
		return (-1);
	return (0);
}

WORD conyesno(fmt, args)
register BYTE *fmt;
WORD args;
{
	printf("%r", fmt, &args);
	for (;;)
		switch (keyget()) {
		case ' ':
		case 'Y':
		case 'y':
			printf("Yes\n");
			return (-1);
		case 8:
		case 'N':
		case 'n':
		case 0x7f:
			printf("No\n");
			return (0);
		}
}

VOID *alloc(n)
register WORD n;
{
	if (AvailMem(MEMF_LARGEST | MEMF_PUBLIC) < n + 48)
		return (0);
	return (AllocMem((LONG) n, MEMF_PUBLIC));
}

VOID *lalloc(n)
register LONG n;
{
	if (AvailMem(MEMF_LARGEST | MEMF_PUBLIC) < n + 48)
		return (0);
	return (AllocMem(n, MEMF_PUBLIC));
}

#endif

/* (C:13E64..13FF6: stdio.c, ctype.c) */

#if PART(2)

VOID conputc(c)
BYTE c;
{
	conwrite(c);
}

VOID conwrite(c)
BYTE c;
{
	Write(Output(), &c, 1L);
}

WORD Fopen(name, mode)
BYTE *name;
WORD mode;
{
	register LONG fh;
	register WORD slot;

	if ((slot = fhfree()) < 0)
		return (-1);
	if (!(fh = Open(name, (LONG) MODE_OLDFILE)))
		return (-1);
	fhtab[slot] = fh;
	return (slot);
}

WORD Fwrite(fh, buf, n)
WORD fh;
BYTE *buf;
WORD n;
{
	return (Write(fhtab[fh], buf, (LONG) n));
}

LONG Fseek128(fh, blk)
WORD fh;
WORD blk;
{
	return (Seek(fhtab[fh], (LONG) blk << 7, (LONG) OFFSET_BEGINNING));
}

LONG Fseek(handle, offset, mode)
register WORD handle;
LONG offset;
register WORD mode;
{
	switch (mode) {
	case 0:
		mode = OFFSET_BEGINNING;
		break;
	case 1:
		mode = OFFSET_CURRENT;
		break;
	case 2:
		mode = OFFSET_END;
		break;
	}
	if (Seek(fhtab[handle], offset, (LONG) mode) < 0)
		return (-1);
	return (Seek(fhtab[handle], 0L, 0L));
}

WORD Fsize(fh)
WORD fh;
{
	register LONG pos;

	pos = Seek(fhtab[fh], 0L, (LONG) OFFSET_END);
	return (Seek(fhtab[fh], pos, (LONG) OFFSET_BEGINNING));
}

BYTE prefixmatch(s, t)
register BYTE *s, *t;
{
	while (*s) {
		if (!*t || tolower(*s) != tolower(*t))
			return (0);
		s++;
		t++;
	}
	return (-1);
}

WORD atoi(s)
register BYTE *s;
{
	register BYTE neg;
	register WORD n;

	n = 0;
	if (*s == '-') {
		neg = -1;
		s++;
	} else
		neg = 0;
	while (isdigit(*s))
		n = n * 10 - (*s++ - '0');
	return (neg ? n : -n);
}

VOID conrs(s, maxlen)
register BYTE *s;
register WORD maxlen;
{
	register BYTE *p;
	register WORD n;
	register BYTE c;

	p = s;
	n = 0;
	for (;;) {
		c = keyget();
		if (c == 8) {
			if (p > s) {
				p--;
				n--;
				conputc(8);
				conputc(' ');
				conputc(8);
			}
		} else if (c == '\r' || c == '\n') {
			*p = 0;
			return;
		} else if (n < maxlen - 1) {
			conputc(c);
			*p++ = c;
			n++;
		}
	}
}

WORD min(a, b)
register WORD a;
register WORD b;
{
	if (a <= b)
		return (a);
	return (b);
}

WORD max(a, b)
register WORD a;
register WORD b;
{
	if (a >= b)
		return (a);
	return (b);
}

WORD abs(a)
register WORD a;
{
	if (a < 0)
		return (-a);
	return (a);
}

WORD strcmp(a, b)
register BYTE *a;
register BYTE *b;
{
	while (*a == *b && *a) {
		a++;
		b++;
	}
	if (*a < *b)
		return (-1);
	if (*a > *b)
		return (1);
	return (0);
}

WORD Fread(fh, buf, n)
WORD fh;
BYTE *buf;
WORD n;
{
	return (Read(fhtab[fh], buf, (LONG) n));
}

WORD Fclose(fh)
WORD fh;
{
	Close(fhtab[fh]);
	fhtab[fh] = -1L;
	return (0);
}
#endif
