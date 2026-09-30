/*
 * console.c - console input/output with one character of push-back, on GEMDOS Cconin/Crawio/Cconrs.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B152..0x1B2B6.  This is the console section of Omega's parse.c (conin, conwait, conwtim,
 * kbhit, conout, conflush, conrs, tick), in the same order.  `_ungot` (D:37F2, initialised data) says a character was read
 * ahead into `_ungotc` (D:9DD0).  kbhit/kbflush/kbskip call each other with bsr.b.
 *
 *   C:1B152  conin      getchar with push-back                          (dead)
 *   C:1B182  conwait    drain console input                             (dead)
 *   C:1B19A  conwtim    wait/skip n console characters                  (dead)
 *   C:1B1D2  kbhit      non-blocking Crawio(0xff) peek; 0 = char waiting
 *   C:1B230  conout     Crawio(c)
 *   C:1B24A  conflush   empty                                           (dead)
 *   C:1B252  conrs      read a line into s                              (dead)
 *   C:1B29E  tick       busy loop of 10000 iterations
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"

/* D:37C0 2 bytes - the colours drwchar's plane masks were last made for (drwchar.c's: it stays here, since as a word behind
   drwchar.c's odd-sized data it needs an alignment the relink cannot reproduce; sndtab, snddo.c's, must then follow it) */
WORD lastclr = 0x0100;

/* D:37C2 48 bytes */
BYTE sndtab[48] = { 0, 0, 2, 2, 2, 0, 4, 6, 8, 8, 0, 10, 12, 13, 14, 15, 0, 4, 6, 8, 8, 0, 10, 12, 13, 14, 15, 15, 15, 15, 15, 15, 0, 10, 12, 13, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 };

WORD kbhit();
VOID tick();

BYTE _ungot = 0;

WORD conin()
{
	if (_ungot) {
		_ungot = 0;
		Cconout(_ungotc);
		return (_ungotc);
	} else
		return (Cconin());
}

WORD conwait()
{
	while (kbhit())
		;
	_ungot = 0;
	return (_ungotc);
}

WORD conwtim(n)
UWORD n;
{
	if (n) {
		while (n-- > 0) {
			if (!kbhit())
				return (-1);
			tick();
		}
		return (0);
	}
	while (kbhit())
		;
	return (-1);
}

WORD kbhit()
{
	LONG c;

	if (!_ungot) {
		c = Crawio(0xff);
		if (c) {
			if ((c & 0xffffL) == 0)
				_ungotc = (WORD) ((c >> 16) + 256);
			else
				_ungotc = (WORD) c;
			_ungot = -1;
		}
	}
	return (!_ungot ? 1 : 0);
}

VOID conout(c)
BYTE c;
{
	Crawio(c);
}

VOID conflush()
{
}

VOID conrs(s, maxlen)
BYTE *s;
WORD maxlen;
{
	BYTE pstr[130];

	pstr[0] = (BYTE) min(maxlen, 128);
	Cconrs(pstr);
	putchar(10);
	(&pstr[2])[pstr[1]] = '\0';
	strcpy(s, &pstr[2]);
}

VOID tick()
{
	WORD i;

	for (i = 0; i < 10000; i++)
		;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:37F3 1 bytes */
BYTE console_pad = 0;
