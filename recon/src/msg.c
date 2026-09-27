/*
 * msg.c - the message strip: a text line drawn centred into a strip of the screen, with a nesting level,
 * and a yes/no question on it.  Starflight specific (nothing like it in Omega's toolkit).
 *
 * Original: STARFLT.AGO hunk 0, C:0x122BA..0x12642 (904 bytes, nine functions, inline string "%r").
 *
 *   C:122BA  msgcur    remember (group, tile) of the mouse tile shown while a message waits  (Ghidra: ui_msg_set_cursor)
 *   C:122CE  msgopen   open a message level (max 5): margins y/x, colour -1                  (txt_msg_open)
 *   C:12318  msgcolr   colour of the current level                                           (txt_msg_set_colour)
 *   C:12332  msgbeep   flag: beep when a message is shown (dead code)                        (txt_msg_set_beep)
 *   C:12340  msgclose  pop one level                                                          (txt_msg_close)
 *   C:12352  msgdraw   sprintf "%r" into a buffer, clear the strip, draw the text centred     (txt_msg_draw)
 *   C:12450  msg       show a message (dead code)                                            (txt_msg_show)
 *   C:12466  msgfront  setshow(-1), then msgdraw                                             (txt_msg_show_front)
 *   C:12486  msgwait   msgfront + optional beep + wait for a key with the message mouse tile (txt_msg_wait, dead)
 *   C:124E0  msgask    message with a Y/N answer or a click test (dead)                      (txt_msg_yesno)
 *
 * Data (defined here, D:2AAE..2AD2, and D:C384): msgdepth, msggrp, msgy[5], msgx[5], msgclr[5], msgbeepf, msgtile.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2AAE 2 bytes */
WORD msgdepth = 0;

/* D:2AB0 2 bytes */
WORD msggrp = -1;

/* D:2AB2 10 bytes */
WORD msgy[5] = { 9996, 0, 0, 0, 0 };

/* D:2ABC 10 bytes */
WORD msgx[5] = { 0, 0, 0, 0, 0 };

/* D:2AC6 10 bytes */
WORD msgclr[5] = { -1, 0, 0, 0, 0 };

/* D:2AD0 2 bytes */
BYTE msgbeepf = -1;

/* D:2AD1 1 bytes */
BYTE data_2ad1 = 0;

extern WORD msgdepth;
extern WORD msggrp;
extern WORD msgy[5];
extern WORD msgx[5];
extern WORD msgclr[5];
extern BYTE msgbeepf;
WORD msgtile;

BYTE kbd_stat();
WORD mouschk();
WORD keyget(), tolower(), strlen();
VOID setshow(), scalrel(), fillrec(), prntat(), bonk(), kbwait(), Tmouse(), abtwait(), unscale();
WORD sprintf();

VOID msgcur(g, t)
WORD g, t;
{
	msggrp = g;
	msgtile = t;
}

VOID msgopen(y, x)
WORD y, x;
{
	if (msgdepth < 4)
		msgdepth++;
	msgy[msgdepth] = y;
	msgx[msgdepth] = x;
	msgclr[msgdepth] = -1;
}

VOID msgcolr(c)
WORD c;
{
	msgclr[msgdepth] = c;
}

VOID msgbeep(b)
BYTE b;
{
	msgbeepf = b;
}

VOID msgclose()
{
	if (msgdepth > 0)
		msgdepth--;
}

VOID msgdraw(fmt, argp)
BYTE *fmt;
BYTE *argp;
{
	WORD w, h;
	BYTE buf[80];

	scalrel(msgy[msgdepth], 0x1798 - msgx[msgdepth], 0x7d2, 0, &w, &h);
	fillrec(msgy[msgdepth], msgx[msgdepth] + 0x1748, w, h, msgclr[msgdepth] == -1 ? 0 : 1);
	sprintf(buf, "%r", fmt, argp);
	buf[0x28 - msgx[msgdepth]] = 0;
	prntat(msgy[msgdepth], 0x1770 - strlen(buf), msgclr[msgdepth], buf);
}

VOID msg(fmt, args)
BYTE *fmt;
WORD args;
{
	msgdraw(fmt, &args);
}

VOID msgfront(fmt, args)
BYTE *fmt;
WORD args;
{
	setshow(-1);
	msgdraw(fmt, &args);
}

VOID msgwait(fmt, args)
BYTE *fmt;
WORD args;
{
	setshow(-1);
	msgdraw(fmt, &args);
	if (msgbeepf)
		bonk();
	if (msggrp >= 0)
		Tmouse(msggrp, msgtile + 1);
	kbwait();
	if (msggrp >= 0)
		Tmouse(msggrp, msgtile);
}

BYTE msgask(fmt, args)
BYTE *fmt;
WORD args;
{
	WORD key, y, x;
	BYTE clicked, inside;

	setshow(-1);
	if (fmt)
		msgdraw(fmt, &args);
	bonk();
	abtwait();
	for (;;) {
		if (kbd_stat()) {
			key = keyget();
			key = tolower(key);
			if (key == 27 || key == '`' || key == 'n') {
				key = 0;
				break;
			}
			if (key == 'y') {
				key = -1;
				break;
			}
			bonk();
		}
		clicked = (BYTE) mouschk(7, &y, &x);
		unscale(msgy[msgdepth], msgx[msgdepth] + 0x1748, y, x, &y, &x);
		inside = y >= 0 && y < 4 && x >= 0 && x < 0x50 - 2 * msgx[msgdepth];
		if (clicked) {
			key = inside;
			break;
		}
		if (msggrp >= 0)
			Tmouse(msggrp, msgtile + (inside ? 0 : 1));
	}
	if (msggrp >= 0)
		Tmouse(msggrp, msgtile);
	return key;
}
