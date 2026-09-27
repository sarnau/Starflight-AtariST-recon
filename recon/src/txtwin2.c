/*
 * txtwin2.c - formatted output to the message window, BTX paragraphs, line input, the --more-- prompt.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1EBC..0x2142.  Ghidra names in brackets.  Window globals: see txtwin1.c.
 *
 *   C:01EBC  tw_printf     sprintf(buf, "%r", fmt, &args) into a 330-byte buffer, then tw_puts      (txt_printf)
 *   C:01EE8  tw_printf_nh  the same through tw_puts_nh                                              (txt_printf_nohide)
 *   C:01F14  tw_printf_sel flag: tw_printf, or reset the line count and tw_printf_nh                (txt_printf_sel)
 *   C:01F52  tw_btx        print BTX text id: lines are fetched one after the other while they start with '&'  (txt_print_btx)
 *   C:01F96  tw_input      print the prompt, read a line with inpline in a message-strip level, echo it  (txt_input_line)
 *   C:02062  tw_more       draw "--more--", wait for a key, scroll the row left by 8 columns          (txt_more_prompt)
 *
 * tw_printf_sel calls tw_printf and tw_printf_nh with bsr.b (same file).
 */
#include "sf.h"

extern WORD twrow, twcol;	/* D:9164, D:9166 */
extern WORD winy, winx;		/* D:916C, D:916E */
extern WORD winh, winw;		/* D:9170, D:9172 */
extern WORD wincol;		/* D:9174 */
extern WORD twlines;		/* D:9264 */

BYTE scrback(), inpline();
VOID setshow(), tw_puts(), tw_puts_nh(), btx_text(), tw_newline(), msgopen(), msgcolr(), msgclose();
WORD sprintf();
VOID tw_reset_line_count(), Tmouse(), kbwait(), timer_set_deadline(), tw_buf_clear_from(), fillrec();
LONG timer_remaining(), timrd();
WORD min();

VOID tw_printf(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE buf[330];

	sprintf(buf, "%r", fmt, &args);
	tw_puts(buf);
}

VOID tw_printf_nh(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE buf[330];

	sprintf(buf, "%r", fmt, &args);
	tw_puts_nh(buf);
}

VOID tw_printf_sel(flag, fmt, args)
BYTE flag;
BYTE *fmt;
WORD args;
{
	if (flag)
		tw_printf("%r", fmt, &args);
	else {
		tw_reset_line_count();
		tw_printf_nh("%r", fmt, &args);
	}
}

VOID tw_btx(id, n)
WORD id, n;
{
	BYTE buf[300];

	do {
		btx_text(id, n, buf);
		tw_puts(buf + (buf[0] == '&'));
		n++;
	} while (buf[0] == '&');
}

BYTE tw_input(prompt, buf, maxlen)
BYTE *prompt, *buf;
WORD maxlen;
{
	BYTE shown, r;

	shown = scrback();
	setshow(-1);
	tw_printf("%s", prompt);
	if (maxlen >= winw)
		maxlen = winw - 1;
	if (twcol + maxlen >= winw)
		tw_newline(-1);
	msgopen(twrow * 4 + winy, (winx - 0x1f40) / 2);
	msgcolr(-2);
	r = inpline(0L, buf, maxlen, twcol * 2);
	msgclose();
	tw_reset_line_count();
	tw_printf(" %s\n", buf);
	tw_reset_line_count();
	setshow(shown);
	return r;
}

VOID tw_more()
{
	BYTE shown;
	LONG t;

	t = timer_remaining(0);
	shown = scrback();
	setshow(-1);
	twlines = 0;
	if (twcol >= winw - 8) {
		twcol = 0;
		twrow = min(twrow + 1, winh - 1);
	}
	tw_puts("--more--");
	Tmouse(0, 3);
	kbwait();
	timer_set_deadline(0, timrd() + t);
	twcol -= 8;
	tw_buf_clear_from(twrow, twcol);
	fillrec(twrow * 4 + winy, twcol * 4 + winx, (twrow + 1) * 4 + winy, (twcol + 8) * 4 + winx, wincol);
	setshow(shown);
}
