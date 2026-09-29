/*
 * stdio.c - console printf/sprintf/putchar/puts on top of doprnt and the GEMDOS console.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1AFA2..0x1B06E.  Omega has the same set in its parse.c (printf, sputc, sprintf), but there
 * doprnt's character callback is putchar itself; Starflight goes through a one-line wrapper (putc_cb).
 * putchar/puts/putc_cb call each other with bsr.b, i.e. one module.  `_sbufp` (D:9DCC) is the write pointer of sprintf.
 *
 *   C:1AFA2  printf         printf(fmt, ...) to the console      (dead)
 *   C:1AFC0  sputc   doprnt callback: *_sbufp++ = c
 *   C:1AFD4  sprintf        sprintf(buf, fmt, ...) -> length
 *   C:1B006  putchar        Cconout, LF becomes CR LF
 *   C:1B036  puts           string to the console, no newline    (dead)
 *   C:1B05A  putc_cb        doprnt callback -> putchar
 */
#include "sf.h"
#include "sys.h"

VOID putc_cb(), sputc();

VOID printf(fmt)
BYTE *fmt;
{
	doprnt(fmt, &fmt + 1, putc_cb, NULL);
}

VOID sputc(c)
BYTE c;
{
	*_sbufp++ = c;
}

WORD sprintf(buf, fmt)
BYTE *buf;
BYTE *fmt;
{
	_sbufp = buf;
	doprnt(fmt, &fmt + 1, sputc, NULL);
	*_sbufp = '\0';
	return (_sbufp - buf);
}

VOID putchar(c)
BYTE c;
{
	if (c == '\n')
		gemdos(G_CCONOUT, '\r');
	gemdos(G_CCONOUT, c);
}

VOID puts(s)
BYTE *s;
{
	while (*s)
		putchar(*s++);
}

VOID putc_cb(c)
BYTE c;
{
	putchar(c);
}
