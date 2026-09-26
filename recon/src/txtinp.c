/*
 * txtinp.c - the line editor on the message strip and the number prompt built on it.
 * Starflight specific (nothing like it in Omega's toolkit); it uses the message strip state of msg.c.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11A96..0x11F96 (1280 bytes, two functions, inline strings).
 *
 *   C:11A96  inpline  inpline(prompt, buf, max, xoff): edit a string on the message strip; returns -1 on Return,
 *                     0 on ESC or `                                                       (Ghidra: txt_input_line_11a96)
 *   C:11ECE  inpnum   inpnum(min, max, fmt, ...): prompt (sprintf'd) and read a number, retry until min<=v<=max;
 *                     returns min if cancelled                                              (txt_input_number)
 *
 * inpline: prompt may be NULL (then xoff is the text column offset).  If buf holds a string followed by a 1 byte
 * (the byte after the terminator) it is shown as a default that is replaced by the first key typed; Return with the
 * default accepts it.  Only 0x20..0x7E are accepted, max characters; Backspace deletes; the cursor blinks by timrd() & 0x20.
 * inpnum passes its first vararg word as the x offset (used when there is no prompt).
 */
#include "sf.h"

extern WORD msgdepth;
extern WORD msgy[], msgx[], msgclr[];

BYTE kbd_stat();
WORD keyget(), mouschk(), strlen(), abs16(), atoi();
LONG timrd();
VOID mouse_restore(), mouse_show(), setshow(), scalewh(), fillrec(), prntat(), bonk(), sprintf();

BYTE inpline(prompt, buf, max, xoff)
BYTE *prompt;
BYTE *buf;
WORD max, xoff;
{
	LONG t;
	WORD n, x0, a, b, c;
	BYTE *p;
	BYTE key, run, ret, first;

	mouse_restore();
	first = *buf && buf[strlen(buf) + 1] == 1;
	p = buf;
	n = 0;
	setshow(-1);
	scalewh(msgy[msgdepth], 0x1798 - msgx[msgdepth], 0x7d2, 0, &a, &c);
	if (prompt) {
		fillrec(msgy[msgdepth], msgx[msgdepth] + 0x1748, a, c, msgclr[msgdepth] == -1 ? 0 : 1);
		prntat(msgy[msgdepth], msgx[msgdepth] + 0x1748, msgclr[msgdepth], "%s", prompt);
	}
	x0 = msgx[msgdepth] + 0x174a;
	if (prompt)
		x0 += strlen(prompt) * 2;
	else
		x0 += xoff;
	if (first) {
		prntat(msgy[msgdepth], x0, msgclr[msgdepth], "%s ", buf);
		n = -1;
	} else
		*p = 0;
	run = -1;
	do {
		if (((t = timrd()) & 0x1f) == 0)
			fillrec(msgy[msgdepth], x0 + n + n, a, x0 + n + n + 2, (t & 0x20) ? 1 : 0);
		if (mouschk(7, &b, &c))
			bonk();
		if (kbd_stat()) {
			switch (key = keyget()) {
			case 27:
			case '`':
				mouse_show();
				ret = 0;
				run = 0;
				break;
			case 10:
			case 13:
				if (first) {
					n = strlen(buf);
					first = 0;
				}
				if (n) {
					mouse_show();
					run = 0;
					ret = -1;
				} else
					bonk();
				break;
			case 8:
			case 0x106:
				if (first) {
					prntat(msgy[msgdepth], x0 - 2, msgclr[msgdepth], "%* ", strlen(buf) + 1);
					*p = 0;
					n = 0;
					first = 0;
				}
				if (n > 0) {
					prntat(msgy[msgdepth], x0 + n + n, msgclr[msgdepth], " ");
					n--;
					p--;
					*p = 0;
				}
				break;
			default:
				if (key < 0x20 || key > 0x7e || n >= max)
					bonk();
				else {
					if (first) {
						prntat(msgy[msgdepth], x0 - 2, msgclr[msgdepth], "%* ", strlen(buf) + 1);
						n = 0;
						first = 0;
					}
					*p++ = key;
					*p = 0;
					n++;
				}
			}
			prntat(msgy[msgdepth], x0, msgclr[msgdepth], "%s ", buf);
		}
	} while (run);
	return ret;
}

WORD inpnum(min, max, fmt, args)
WORD min, max;
BYTE *fmt;
WORD args;
{
	WORD w, v;
	BYTE pbuf[80];
	BYTE num[8];

	if (min < 0)
		w = 2;
	else
		w = 1;
	for (v = -abs16(max); v <= -10; v /= 10)
		w++;
	if (fmt)
		sprintf(pbuf, "%r", fmt, &args);
	for (;;) {
		if (!inpline(fmt ? pbuf : (BYTE *) 0, num, w, args))
			return min;
		v = atoi(num);
		if (v >= min && v <= max)
			return v;
		bonk();
	}
}
