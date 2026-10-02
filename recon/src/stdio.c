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

#if PART(1)				/* the Amiga links this file in two places (sf.h: PART) */

VOID putc_cb(), sputc();

#ifdef AMIGA
extern LONG Output(), Write();		/* dos.library (Aztec's stubs) */
extern VOID conputc();			/* the Amiga's console code */

/* the Amiga's: the character as it is (its console takes a bare LF); printf's callback, as in Omega */
VOID putchar(c)
BYTE c;
{
	conputc(c);
}
#endif

VOID printf(fmt)
BYTE *fmt;
{
	doprnt(fmt, &fmt + 1, PLAT(putc_cb, putchar), NULL);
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
#ifdef ATARI				/* the Amiga's returns nothing */
	return (_sbufp - buf);
#endif
}

#ifdef AMIGA
/* the Amiga's: format into a line and write it to the CLI's output in one go */
VOID conprintf(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE buf[256];

	sprintf(buf, "%r", fmt, &args);
	Write(Output(), buf, strlen(buf));
}
#endif

#ifdef ATARI				/* the Amiga's putchar is above */
VOID putchar(c)
BYTE c;
{
	if (c == '\n')
		Cconout('\r');
	Cconout(c);
}
#endif

#endif

#if PART(2)
VOID puts(s)
#ifdef AMIGA
register BYTE *s;
#else
BYTE *s;
#endif
{
	while (*s)
		putchar(*s++);
}
#endif

#if PART(1)

#ifdef ATARI				/* the Amiga's printf calls putchar itself */
VOID putc_cb(c)
BYTE c;
{
	putchar(c);
}
#endif
#endif
