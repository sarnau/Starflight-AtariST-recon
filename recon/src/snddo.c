/*
 * snddo.c - the digitised-sample player (MicroMagic ST toolkit; Omega's snddo.c + sndplay2.s).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A1A0..0x1A23C.
 *
 *   C:1A1A0  snd_playback   the Supexec loop that streams the buffer to the YM chip.  In Omega this is
 *                           hand-written assembly (movep); Starflight has a COMPILED C stub that only sets up
 *                           the loop's registers (0x800, 0x900, 0xa00, count-1, timer A data register
 *                           0xfffa1f, buffer, nibble table) and returns -- the body never made it into the
 *                           shipped game                                                  (Ghidra: snd_playback_loop)
 *   C:1A1D6  snd_do_playback(data, size, speed, count): silence the mixer (Giaccess 0xff -> reg 7), set timer A,
 *                           store buffer/size/period, Supexec the loop count times      (snd_do_playback)
 *
 * snd_size/snd_data/snd_period are this module's bss (D:9DC0..9DC8, in that order); sndtab is the 3 x 16
 * nibble-to-YM-register table (initialised data at D:37C2).  xbios: 28 = Giaccess, 31 = Xbtimer, 38 = Supexec.
 */
#include "sf.h"
#include "sys.h"

extern ULONG snd_size;
extern char *snd_data;
extern BYTE snd_period;
extern char sndtab[];

VOID snd_playback()
{
	register WORD vol_a;
	register WORD vol_b;
	register WORD vol_c;
	register WORD n;
	register char *port;
	register char *p;
	char *tab;

	vol_a = 0x800;		/* YM register 8 / 9 / 10: channel A / B / C volume, in the high byte */
	vol_b = 0x900;
	vol_c = 0xa00;
	n = snd_size - 1;
	port = (char *) 0xfffa1fL;
	p = snd_data;
	tab = sndtab;
}

VOID snd_do_playback(data, size, speed, count)
char *data;
UWORD size;
WORD speed;
WORD count;
{
	LONG unused[2];

	xbios(28, 255, 135);
	xbios(31, 0, 1, speed, -1L);
	snd_data = data;
	snd_size = size;
	snd_period = speed >> 1;
	while (--count >= 0)
		xbios(38, snd_playback);
}
