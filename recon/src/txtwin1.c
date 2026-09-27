/*
 * txtwin1.c - the message window (a text window with a line buffer) - set-up, clearing, resizing and string output.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A8A..0x1EBC.  Ghidra names in brackets.  The window is described by globals:
 *   twrow / twcol  cursor (D:9164 / D:9166)      twlines  lines printed since the last --more-- (D:9264)
 *   winy, winx     origin in screen units (D:916C / D:916E)      winh, winw  rows and columns (D:9170 / D:9172)
 *   wincol         background colour (D:9174)    twclr  pen colour (D:9176)   twbuf  window keeps a line buffer (D:9178)
 *   winh0 (D:9168) rows at set-up, twmark (D:916A) = -1.  One row = 4 screen units, one column = 4 units.
 * The "nohide" variants are copies of the same code that call tw_newline(0) (no cursor hide) instead of tw_newline(-1).
 *
 *   C:01A8A  tw_init          set up the window, then clear it                              (txt_window_init)
 *   C:01AD8  tw_setup         set up without clearing                                       (txt_window_setup_noclear)
 *   C:01B22  tw_noop          empty                                                         (ui_noop)
 *   C:01B2A  tw_color         set the pen colour                                            (txt_set_color)
 *   C:01B38  tw_redraw_buffer redraw all rows if the window is buffered                     (txt_redraw_buffer)
 *   C:01B4E  tw_set_rows      change the number of rows: grow = fill the new area, shrink = scroll text up    (txt_window_set_rows)
 *   C:01BFE  tw_set_rows_nh   the same for the nohide variant                                (txt_window_set_rows_nohide)
 *   C:01CAC  tw_clear         fill with the background colour, clear the line buffer, home the cursor  (txt_window_clear)
 *   C:01D30  tw_clear_nh      the same without touching the page shown                       (txt_window_clear_nohide)
 *   C:01D96  tw_puts          print a string with word wrap                                  (txt_puts)
 *   C:01E2E  tw_puts_nh       the same, nohide                                               (txt_puts_nohide)
 */
#include "sf.h"

extern WORD twrow, twcol;	/* D:9164, D:9166 */
extern WORD winh0, twmark;	/* D:9168, D:916A */
extern WORD winy, winx;		/* D:916C, D:916E */
extern WORD winh, winw;		/* D:9170, D:9172 */
extern WORD wincol, twclr;	/* D:9174, D:9176 */
extern BYTE twbuf;		/* D:9178 */
extern WORD twlines;		/* D:9264 */

BYTE scrback();
VOID setshow(), fillrec(), tw_buf_clear_from(), tw_redraw_all(), tw_newline(), tw_check_more(), tw_reset_line_count();
VOID tw_print_chars(), tw_clear();
WORD tw_wrap_scan();
WORD strlen();

VOID tw_init(y0, x0, rows, cols, colour, buffered)
WORD y0, x0, rows, cols, colour;
BYTE buffered;
{
	twrow = 0;
	twcol = 0;
	twlines = 0;
	twclr = -2;
	winy = y0;
	winx = x0;
	winh = rows;
	winh0 = rows;
	winw = cols;
	twmark = -1;
	wincol = colour;
	twbuf = buffered;
	tw_clear();
}

VOID tw_setup(y0, x0, rows, cols, colour, buffered)
WORD y0, x0, rows, cols, colour;
BYTE buffered;
{
	twrow = 0;
	twcol = 0;
	twlines = 0;
	twclr = -2;
	winy = y0;
	winx = x0;
	winh = rows;
	winh0 = rows;
	winw = cols;
	twmark = -1;
	wincol = colour;
	twbuf = buffered;
}

VOID tw_noop()
{
}

VOID tw_color(c)
WORD c;
{
	twclr = c;
}

VOID tw_redraw_buffer()
{
	if (twbuf)
		tw_redraw_all(0);
}

VOID tw_set_rows(n)
WORD n;
{
	WORD i, saved;

	if (n > winh)
		fillrec(winh * 4 + winy, winx, n * 4 + winy, winw * 4 + winx, wincol);
	else {
		if (twcol)
			tw_newline(-1);
		saved = twrow;
		i = twrow - n + 1;
		while (twrow < winh - 1)
			tw_newline(-1);
		while (--i >= 0) {
			tw_check_more();
			tw_newline(-1);
			saved--;
		}
		twrow = saved;
	}
	winh = n;
}

VOID tw_set_rows_nh(n)
WORD n;
{
	WORD i, saved;

	if (n > winh)
		fillrec(winh * 4 + winy, winx, n * 4 + winy, winw * 4 + winx, wincol);
	else {
		tw_reset_line_count();
		if (twcol)
			tw_newline(0);
		saved = twrow;
		i = twrow - n + 1;
		while (twrow < winh - 1)
			tw_newline(0);
		while (--i >= 0) {
			tw_check_more();
			tw_newline(0);
			saved--;
		}
		twrow = saved;
	}
	winh = n;
}

VOID tw_clear()
{
	WORD i;
	BYTE shown;

	shown = scrback();
	setshow(-1);
	fillrec(winy, winx, winh * 4 + winy, winw * 4 + winx, wincol);
	if (twbuf)
		for (i = 0; i < winh; i++)
			tw_buf_clear_from(i, 0);
	twlines = 0;
	twcol = 0;
	twrow = 0;
	setshow(shown);
}

VOID tw_clear_nh()
{
	WORD i;

	fillrec(winy, winx, winh * 4 + winy, winw * 4 + winx, wincol);
	if (twbuf)
		for (i = 0; i < winh; i++)
			tw_buf_clear_from(i, 0);
	twlines = 0;
	twcol = 0;
	twrow = 0;
}

VOID tw_puts(s)
BYTE *s;
{
	WORD n, len, brk;

	n = strlen(s);
	setshow(-1);
	while (n > 0) {
		tw_check_more();
		brk = (BYTE) tw_wrap_scan(s, &len);
		tw_print_chars(s, len);
		if (brk) {
			tw_newline(-1);
			len++;
		} else
			twcol += len;
		s += len;
		n -= len;
		while (brk == 2 && *s == ' ') {
			s++;
			n--;
		}
	}
}

VOID tw_puts_nh(s)
BYTE *s;
{
	WORD n, len, brk;

	n = strlen(s);
	while (n > 0) {
		tw_check_more();
		brk = (BYTE) tw_wrap_scan(s, &len);
		tw_print_chars(s, len);
		if (brk) {
			tw_newline(0);
			len++;
		} else
			twcol += len;
		s += len;
		n -= len;
		while (brk == 2 && *s == ' ') {
			s++;
			n--;
		}
	}
}
