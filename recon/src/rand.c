/*
 * rand.c - the refusal tone, compass headings and the random numbers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x116E0..0x11878.  Same module as Omega's rand.c (MicroMagic ST toolkit).
 *
 *   C:116E0  bonk      refusal tone                                    (Ghidra: ui_beep)
 *   C:11748  dirto     eight-way heading from (y,x) to (ty,tx)         (lib_direction8)
 *   C:117C2  rndinit   seed from XBIOS Random()                        (lib_rndinit)
 *   C:117D2  rndterm   empty
 *   C:117DA  rand      0..n-1                                          (lib_rand)
 *   C:11836  clrscrn   fill the screen with one colour                 (gfx_clear_screen)
 *   C:1185E  txtfgbg   text colour from foreground/background          (txt_fgbg)
 */
#include "sf.h"
#include "sndfrq.h"

extern BYTE txtgray;

LONG timrd();
VOID idle_tick(), sndclik(), sndfrq(), fillrec();
WORD scrhigh(), scrwide();
LONG Random();

LONG rseed;
WORD txtclr;
WORD txtx;
WORD txty;

VOID bonk()
{
	LONG t;

	t = timrd();
	sndclik(0);
	sndfrq(SV_C, NOTE_E5, SND_FULL);
	while (timrd() < t + 5)
		idle_tick();
	sndfrq(SV_C, 0, SND_OFF);
	while (timrd() < t + 6)
		idle_tick();
	sndclik((BYTE) -1);
}

WORD dirto(y, x, ty, tx)
WORD y, x, ty, tx;
{
	if (ty < y) {
		if (tx < x)
			return 7;
		if (tx > x)
			return 1;
		return 8;
	}
	if (ty > y) {
		if (tx < x)
			return 5;
		if (tx > x)
			return 3;
		return 4;
	}
	if (tx < x)
		return 6;
	if (tx > x)
		return 2;
	return -1;
}

VOID rndinit()
{
	rseed = Random();
}

VOID rndterm()
{
}

WORD rand(n)
WORD n;
{
	LONG lim;

	if (n <= 1)
		return 0;
	lim = 0x3fffffffL + n;
	lim = lim / n;
	rseed = rseed * 27941 + 1;
	return (rseed & 0x3fffffffL) / lim;
}

VOID clrscrn(colour)
BYTE colour;
{
	fillrec(0, 0, scrhigh(), scrwide(), colour);
}

VOID txtfgbg(fg, bg)
WORD fg, bg;
{
	txtclr = (bg << 4) + fg;
	txtgray = 0;
}
