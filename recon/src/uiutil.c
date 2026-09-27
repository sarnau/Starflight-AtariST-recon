/*
 * uiutil.c - small screen helpers: the one-tick beep, tile-font text, the screen title banner, palette reset, the
 * "bridge is underway" test and the abort-input check.
 *
 * Original: STARFLT.AGO hunk 0, C:0x0F5C..0x1106.  Ghidra names in brackets.
 *
 *   C:00F5C  tickbeep      wait for a tick, sound a short beep on voice 2 for one tick   (snd_beep)
 *   C:00FC0  tiletext      draw a string with the tile font: letters only, tile = upper(c) - 0x27, 8 units apart  (gfx_draw_tile_text)
 *   C:01014  screen_title  clear the screen, draw the banner frame and the title, open the message strip  (ui_draw_screen_title)
 *   C:01076  palette_reset TPallette(0, 0, -1, -1)                                          (gfx_reset_palette)
 *   C:01090  underway      GS.sub is not 10, 1 or 7                                         (bridge_is_underway)
 *   C:010B8  abort_enable  set the abort-input flag                                         (ui_set_abort_enable)
 *   C:010C6  check_abort   refresh the dialog pointer state, then -1 if input is pending    (ui_check_abort)
 */
#include "gs.h"

extern BYTE abortflag;		/* D:0CA7 */

LONG timrd();
VOID sndclik(), idle_tick(), sndfrq(), Tdraw(), setshow(), clrscrn(), msgopen(), msgcolr(), TPallette();
VOID savrect(), scrfull(), resrect();
WORD dlghit();
WORD isalpha(), toupper();
BYTE kbchk();
WORD tv_is_busy();

VOID tickbeep()
{
	LONG t;

	sndclik(0);
	t = timrd();
	while (timrd() == t)
		idle_tick();
	sndfrq(2, 0x47, 0x7f);
	while (timrd() == t + 1)
		idle_tick();
	sndfrq(2, 0, 0);
	sndclik((BYTE) -1);
}

VOID tiletext(y, x, s)
WORD y, x;
BYTE *s;
{
	for (; *s; s++, x += 8)
		if (isalpha(*s))
			Tdraw(y, x, 0, toupper(*s) - 0x27);
}

VOID screen_title(s)
BYTE *s;
{
	setshow(0);
	clrscrn(1);
	Tdraw(0x1f40, 0x1f40, 0, 54);
	Tdraw(0x1f48, 0x2e90, 0, 52);
	tiletext(0x1f48, 0x2ea0, s);
	msgopen(0x2709, 2);
	msgcolr(-2);
}

VOID palette_reset()
{
	TPallette(0, 0, -1, -1);
}

BYTE underway()
{
	return gs_sub != 10 && gs_sub != 1 && gs_sub != 7;
}

VOID abort_enable(v)
BYTE v;
{
	abortflag = v;
}

WORD check_abort(n)
WORD n;
{
	savrect();
	scrfull();
	dlghit();
	resrect();
	if (abortflag) {
		if (kbchk() || (n == 3 && (BYTE) tv_is_busy()))
			return -1;
		return 0;
	}
	return 0;
}
