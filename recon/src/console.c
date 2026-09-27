/*
 * console.c - console input/output with one character of push-back, on GEMDOS Cconin/Crawio/Cconrs.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B152..0x1B2B6.  This is the console section of Omega's parse.c (conin, conwait, conwtim,
 * kbhit, conout, conflush, conrs, tick), in the same order.  `_ungot` (D:37F2, initialised data) says a character was read
 * ahead into `_ungotc` (D:9DD0).  kbhit/kbflush/kbskip call each other with bsr.b.
 *
 *   C:1B152  conin      getchar with push-back                          (Ghidra: lib_getchar, dead)
 *   C:1B182  conwait    drain console input                             (lib_kbflush, dead)
 *   C:1B19A  conwtim    wait/skip n console characters                  (lib_kbskip, dead)
 *   C:1B1D2  kbhit      non-blocking Crawio(0xff) peek; 0 = char waiting (lib_kbpeek)
 *   C:1B230  conout     Crawio(c)                                       (lib_conout_raw)
 *   C:1B24A  conflush   empty                                           (lib_stub_1b24a, dead)
 *   C:1B252  conrs      read a line into s                              (lib_gets, dead)
 *   C:1B29E  tick       busy loop of 10000 iterations                   (lib_spin_delay)
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:37C0 2 bytes */
BYTE lastclr[2] = { 1, 0 };

/* D:37C2 48 bytes */
BYTE sndtab[48] = { 0, 0, 2, 2, 2, 0, 4, 6, 8, 8, 0, 10, 12, 13, 14, 15, 0, 4, 6, 8, 8, 0, 10, 12, 13, 14, 15, 15, 15, 15, 15, 15, 0, 10, 12, 13, 14, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 };

LONG gemdos();
WORD min(), kbhit();
VOID tick(), putchar(), strcpy();

BYTE _ungot = 0;
WORD _ungotc;

WORD conin()
{
	if (_ungot) {
		_ungot = 0;
		gemdos(2, _ungotc);
		return (_ungotc);
	} else
		return (gemdos(1));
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
		c = gemdos(6, 0xff);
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
	gemdos(6, c);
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
	gemdos(10, pstr);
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
BYTE data_37f3 = 0;
