/*
 * txtwin3.c - the message window's line buffer: rules, redrawing, printing a piece of a line, paging, scrolling, word wrap.
 *
 * Original: STARFLT.AGO hunk 0, C:0x2142..0x262E (the last 90 bytes are the string constants of racename).  Ghidra names in brackets.  Window globals: see txtwin1.c.
 * linebuf (D:917A) holds 6 rows of 39 bytes (38 columns + terminator) - the text of the window; a row whose first byte
 * is 1 is a rule (drawn as a one-pixel line instead of text).
 *
 *   C:02142  tw_reset_line_count   twlines = 0                                              (txt_reset_line_count)
 *   C:0214E  tw_rule          draw a rule line under the cursor row (mark the row in the buffer), then newline  (txt_mark_line)
 *   C:021E6  tw_buf_clear_from blank one buffer row from a column on                        (txt_buf_clear_from)
 *   C:02238  tw_redraw_line   redraw one row from the buffer (a rule row as line, else text)  (txt_redraw_line)
 *   C:0233C  tw_print_chars   print n characters at the cursor (clipped to the width) into window and buffer  (txt_print_chars)
 *   C:023D0  tw_check_more    at the bottom row with a full page: --more--                    (txt_check_more)
 *   C:023FE  tw_newline       next row; at the bottom scroll the window up in four ticks (buffer too)   (txt_newline)
 *   C:024D6  tw_wrap_scan     length of the next piece of text: -1 at a line end code (10, 13, '\\'), 0 at the string end,
 *                             2 at a wrap position after a space                             (txt_wrap_scan)
 *   C:02590  tw_redraw_all    redraw every row from the buffer                               (txt_redraw_all)
 *   C:025D4  racename[5][2]   race names {name, type} of Human Velox Thrynn Elowan Android (D:0CAE); only the strings are code
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:0CAA 4 bytes - tick of the last scroll step in tw_newline */
LONG lasttick = 0;

extern WORD twrow, twcol;	/* D:9164, D:9166 */
extern WORD winy, winx;		/* D:916C, D:916E */
extern WORD winh, winw;		/* D:9170, D:9172 */
extern WORD wincol, twclr;	/* D:9174, D:9176 */
extern BYTE twbuf;		/* D:9178 */
extern BYTE linebuf[];		/* D:917A 6 x 39 */
extern WORD twlines;		/* D:9264 */
extern LONG lasttick;		/* D:0CAA */

BYTE scrback();
VOID setshow(), fillrec(), prntat(), memset(), memmove_src2dest(), tw_more(), tw_newline(), tw_check_more();
VOID tw_redraw_line(), tw_buf_clear_from(), scrlrec(), idle_tick();
LONG timrd();
WORD min();

VOID tw_reset_line_count()
{
	twlines = 0;
}

VOID tw_rule()
{
	WORD y;
	BYTE shown;

	shown = scrback();
	setshow(-1);
	if (twcol)
		tw_newline(-1);
	tw_check_more();
	y = twrow * 4 + winy + 1;
	if (twbuf)
		linebuf[(LONG) twrow * 39] = 1;
	fillrec(y, winx, y + 1, winw * 4 + winx, wincol ^ 1);
	tw_newline(-1);
	setshow(shown);
}

VOID tw_buf_clear_from(row, col)
WORD row, col;
{
	if (twbuf) {
		memset(&linebuf[(LONG) row * 39 + col], winw - col, ' ');
		linebuf[(LONG) row * 39 + winw] = 0;
	}
}

VOID tw_redraw_line(row)
WORD row;
{
	WORD y;

	if (linebuf[(LONG) row * 39] == 1) {
		y = row * 4 + winy + 1;
		fillrec(row * 4 + winy, winx, (row + 1) * 4 + winy, winw * 4 + winx, wincol);
		fillrec(y, winx, y + 1, winw * 4 + winx, 0);
	} else {
		linebuf[(LONG) row * 39 + winw] = 0;
		fillrec(row * 4 + winy, winx, (row + 1) * 4 + winy, winw * 4 + winx, wincol);
		prntat(row * 4 + winy, winx, twclr, "%s", &linebuf[(LONG) row * 39]);
	}
}

VOID tw_print_chars(s, n)
BYTE *s;
WORD n;
{
	if (n < 0)
		return;
	n = min(n, winw - twcol);
	if (twbuf)
		memmove_src2dest(s, &linebuf[(LONG) twrow * 39 + twcol], n);
	s[n] = 0;
	prntat(twrow * 4 + winy, twcol * 4 + winx, twclr, "%s", s);
}

VOID tw_check_more()
{
	if (!twcol && twrow >= winh - 1 && twlines >= winh - 1)
		tw_more();
}

VOID tw_newline(hide)
BYTE hide;
{
	WORD i;
	BYTE shown;

	twcol = 0;
	twlines++;
	twrow++;
	if (twrow < winh)
		return;
	if (hide) {
		shown = scrback();
		setshow(-1);
	}
	if (twbuf) {
		memmove_src2dest(&linebuf[39], &linebuf[0], 195);
		tw_buf_clear_from(winh - 1, 0);
	}
	i = 0;
	do {
		while (timrd() < lasttick + 3)
			idle_tick();
		lasttick = timrd();
		scrlrec(winy, winx, winh * 4 + winy, winw * 4 + winx, 0xfa1, 0, wincol);
	} while (++i < 4);
	twrow--;
	if (hide)
		setshow(shown);
}

WORD tw_wrap_scan(s, plen)
BYTE *s;
WORD *plen;
{
	WORD col, lastspace;

	col = twcol;
	lastspace = twcol - 1;
	for (;;) {
		switch (*s++) {
		case 10:
		case 13:
		case 92:
			s[-1] = 0;
			*plen = col - twcol;
			return -1;
		case 0:
			*plen = col - twcol;
			return 0;
		case 32:
			lastspace = col;
			break;
		}
		col++;
		if (col > winw) {
			if (!twcol && lastspace == -1) {
				*plen = winw;
				return 0;
			}
			*plen = lastspace - twcol;
			return 2;
		}
	}
}

VOID tw_redraw_all(mode)
WORD mode;
{
	WORD saved, i;

	saved = scrback();
	setshow(mode);
	for (i = 0; i < winh; i++)
		tw_redraw_line(i);
	setshow(saved);
}

char *racename[5][2] = {
	{ "Human  ", "Mammalian" },
	{ "Velox  ", "Insectoid" },
	{ "Thrynn ", "Reptilian" },
	{ "Elowan ", "Plant    " },
	{ "Android", "Synthetic" }
};
