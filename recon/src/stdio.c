/*
 * stdio.c - console printf/sprintf/putchar/puts on top of doprnt and the GEMDOS console.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1AFA2..0x1B06E.  Omega has the same set in its parse.c (printf, sputc, sprintf), but there
 * doprnt's character callback is putchar itself; Starflight goes through a one-line wrapper (putc_cb).
 * putchar/puts/putc_cb call each other with bsr.b, i.e. one module.  `_sbufp` (D:9DCC) is the write pointer of sprintf.
 *
 *   C:1AFA2  printf         printf(fmt, ...) to the console      (Ghidra: lib_printf, dead)
 *   C:1AFC0  sprintf_putc   doprnt callback: *_sbufp++ = c       (lib_sprintf_putc)
 *   C:1AFD4  sprintf        sprintf(buf, fmt, ...) -> length      (lib_sprintf)
 *   C:1B006  putchar        Cconout, LF becomes CR LF            (lib_putchar)
 *   C:1B036  puts           string to the console, no newline    (lib_puts, dead)
 *   C:1B05A  putc_cb        doprnt callback -> putchar           (lib_putc_cb)
 */
#include "sf.h"

LONG gemdos();
VOID doprnt(), putchar(), putc_cb(), sprintf_putc();

BYTE *_sbufp;

VOID printf(fmt)
BYTE *fmt;
{
	doprnt(fmt, &fmt + 1, putc_cb, 0L);
}

VOID sprintf_putc(c)
BYTE c;
{
	*_sbufp++ = c;
}

WORD sprintf(buf, fmt)
BYTE *buf;
BYTE *fmt;
{
	_sbufp = buf;
	doprnt(fmt, &fmt + 1, sprintf_putc, 0L);
	*_sbufp = '\0';
	return (_sbufp - buf);
}

VOID putchar(c)
BYTE c;
{
	if (c == '\n')
		gemdos(2, '\r');
	gemdos(2, c);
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
