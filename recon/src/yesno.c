/*
 * yesno.c - the modal Yes/No question of the message window.
 *
 * Original: STARFLT.AGO hunk 0, C:0x175E..0x1A8A (812 bytes).  Ghidra names in brackets.
 *
 *   C:0175E  tw_setcursor   set the message window cursor (row, column)                          (txt_set_cursor)
 *   C:01772  prompt_pos     set the screen position of the " Yes" / " No " toggle               (ui_set_prompt_pos)
 *   C:01786  yesno_input    the toggle: keys y / n / ESC / Enter, or the mouse over the 14-unit cell grid; answer in the
 *                           global yesno, returns it (0 / -1)                                    (ui_yesno_input)
 *   C:0196A  confirm        print a message (%r format + arguments) in the window, ask, echo " Yes" / " No"  (ui_confirm)
 *   C:01A10  confirm_at     print a string at a screen position and ask                          (ui_confirm_at)
 *
 * The toggle shows " Yes" in colour 23 and " No " in colour 18 at the prompt position and switches the mouse tile
 * (0x3F when yes, 0x40 when no).  A click toggles when it lands inside the cell.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:0CA8 2 bytes - current answer of the Yes/No toggle (0 no / -1 yes) */
BYTE yesno = 0;

/* D:0CA9 1 bytes */
BYTE data_0ca9 = 0;

extern WORD twrow, twcol;	/* D:9164, D:9166 message window cursor */
extern WORD winy, winx;		/* D:916C, D:916E window origin (in 4-unit steps) */
extern WORD prompty, promptx;	/* D:9266, D:9268 */
extern BYTE yesno;		/* D:0CA8 last answer */

VOID setshow(), abtwait(), Tmouse(), bonk(), unscale(), prntat(), tw_printf(), tw_reset_line_count(), msgclose();
BYTE kbd_stat(), scrback();
WORD mouschk();
WORD keyget(), tolower(), strlen();

VOID tw_setcursor(r, c)
WORD r, c;
{
	twrow = r;
	twcol = c;
}

VOID prompt_pos(y, x)
WORD y, x;
{
	prompty = y;
	promptx = x;
}

WORD yesno_input(unused)
LONG unused;
{
	WORD key;
	BYTE f3, f4, out;
	WORD x, y, ry, rx;
	BYTE done;

	setshow(-1);
	abtwait();
	done = 0;
	out = -1;
	f3 = -1;
	f4 = -1;
	for (;;) {
		Tmouse(0, yesno ? 0x3f : 0x40);
		if (kbd_stat()) {
			key = keyget();
			key = tolower(key);
			if (key == 0x1b || key == 'n') {
				yesno = 0;
				done = -1;
			} else if (key == 'y') {
				yesno = -1;
				done = -1;
			} else if (key == 0x0d)
				done = -1;
			else
				bonk();
		}
		if (!done) {
			done = (BYTE) mouschk(7, &x, &y);
			unscale(0x1f40, 0x1f40, x, y, &x, &y);
			ry = y % 14;
			rx = x % 14;
			if (ry == 0 || ry == 7)
				out = -1;
			else if (rx == 0 || rx == 7)
				out = -1;
			else {
				f4 = ry < 7;
				f3 = rx > 0 && rx < 7;
				out = 0;
			}
			if (!out) {
				if ((f4 && f3) || (!f4 && !f3))
					yesno = -1;
				else
					yesno = 0;
			}
		}
		if (yesno)
			prntat(prompty, promptx, 23, " Yes");
		else
			prntat(prompty, promptx, 18, " No ");
		if (done)
			break;
	}
	Tmouse(0, 3);
	return yesno;
}

BYTE confirm(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE shown, r;

	shown = scrback();
	setshow(-1);
	if (fmt)
		tw_printf("%r", fmt, &args);
	tw_reset_line_count();
	prompt_pos(twrow * 4 + winy, twcol * 4 + winx);
	r = yesno_input(0L);
	if (r)
		tw_printf(" Yes\n");
	else
		tw_printf(" No\n");
	tw_reset_line_count();
	msgclose();
	setshow(shown);
	return r;
}

WORD confirm_at(y, x, s)
WORD y, x;
BYTE *s;
{
	BYTE shown, r;

	shown = scrback();
	setshow(-1);
	if (s)
		prntat(y, x, -2, "%s", s);
	prompt_pos(y, strlen(s) * 4 + x);
	r = yesno_input(0L);
	setshow(shown);
	return r;
}
