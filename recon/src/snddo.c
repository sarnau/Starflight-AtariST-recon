/*
 * snddo.c - the digitised-sample player (MicroMagic ST toolkit; Omega's snddo.c + sndplay2.s).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A1A0..0x1A23C.
 *
 *   C:1A1A0  snd_playback   the Supexec loop that streams the buffer to the YM chip.  In Omega this is
 *                           hand-written assembly (movep); Starflight has a COMPILED C stub that only sets up
 *                           the loop's registers (0x800, 0x900, 0xa00, count-1, timer A data register
 *                           0xfffa1f, buffer, nibble table) and returns -- the body never made it into the
 *                           shipped game
 *   C:1A1D6  snd_do_playback(data, size, speed, count): silence the mixer (Giaccess 0xff -> reg 7), set timer A,
 *                           store buffer/size/period, Supexec the loop count times
 *
 * snd_size/snd_data/snd_period are this module's bss (D:9DC0..9DC8, in that order); sndtab is the 3 x 16
 * nibble-to-YM-register table (sndtab, initialised data at D:37C2).  xbios: 28 = Giaccess, 31 = Xbtimer, 38 = Supexec.
 */
#include "sf.h"
#include "sys.h"
#include "snd.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_snd.c */

#define MFP_TADR	0xfffa1fL	/* the MFP's timer A data register */

VOID snd_playback()
{
	register WORD vol_a;
	register WORD vol_b;
	register WORD vol_c;
	register WORD n;
	register BYTE *port;
	register BYTE *p;
	BYTE *tab;

	vol_a = YM_VOL << 8;	/* the volume registers of channel A / B / C, in the high byte */
	vol_b = YM_VOL + 1 << 8;
	vol_c = YM_VOL + 2 << 8;
	n = snd_size - 1;
	port = (BYTE *) MFP_TADR;
	p = snd_data;
	tab = sndtab;
}

VOID snd_do_playback(data, size, speed, count)
BYTE *data;
UWORD size;
WORD speed;
WORD count;
{
	LONG unused[2];	/* never used: keeps the stack frame the original allocates */

	Giaccess(YM_MIX_OFF, YM_WRITE | YM_MIXER);
	Xbtimer(0, 1, speed, -1L);
	snd_data = data;
	snd_size = size;
	snd_period = speed >> 1;
	while (--count >= 0)
		Supexec(snd_playback);
}
#endif
