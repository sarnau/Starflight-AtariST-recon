/*
 * txtwin.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: yesno, txtwin1, txtwin2, txtwin3.
 */
#include "sf.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "gs.h"
#include "snd.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/*
 * yesno: the modal Yes/No question of the message window.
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
/* data moved here from the data-only modules of the relink */
/* D:0CA8 2 bytes - current answer of the Yes/No toggle (0 no / -1 yes) */
BYTE yesno = 0;

/* D:0CA9 1 bytes */
BYTE yesno_pad = 0;

extern WORD prompty, promptx;	/* D:9266, D:9268 */
extern BYTE yesno;		/* D:0CA8 last answer */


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
	BYTE in_top, in_left, on_line;	/* the mouse on a 14-pixel checkerboard of 7-pixel squares: Yes and No alternate */
	WORD y, x, rx, ry;
	BYTE done;

	setshow(-1);
	abtwait();
	done = 0;
	on_line = -1;
	in_top = -1;
	in_left = -1;
	for (;;) {
		Tmouse(TG_ALWAYS, yesno ? AL_YES : AL_NO);
		if (kbd_stat()) {
			key = keyget();
			key = tolower(key);
			if (key == K_ESC || key == 'n') {
				yesno = 0;
				done = -1;
			} else if (key == 'y') {
				yesno = -1;
				done = -1;
			} else if (key == K_RETURN)
				done = -1;
			else
				bonk();
		}
		if (!done) {
			done = (BYTE) mouschk(7, &y, &x);
			unscale(AT(0), AT(0), y, x, &y, &x);
			rx = x % 14;
			ry = y % 14;
			if (rx == 0 || rx == 7)
				on_line = -1;
			else if (ry == 0 || ry == 7)
				on_line = -1;
			else {
				in_left = rx < 7;
				in_top = ry > 0 && ry < 7;
				on_line = 0;
			}
			if (!on_line) {
				if ((in_left && in_top) || (!in_left && !in_top))
					yesno = -1;
				else
					yesno = 0;
			}
		}
		if (yesno)
			prntat(prompty, promptx, INK(CLR_DKBLUE, CLR_WHITE), " Yes");
		else
			prntat(prompty, promptx, INK(CLR_RED, CLR_WHITE), " No ");
		if (done)
			break;
	}
	Tmouse(TG_ALWAYS, AL_BUSY);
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
		prntat(y, x, TX_INVERSE, "%s", s);
	prompt_pos(y, strlen(s) * 4 + x);
	r = yesno_input(0L);
	setshow(shown);
	return r;
}

/*
 * txtwin1: the message window (a text window with a line buffer) - set-up, clearing, resizing and string output.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A8A..0x1EBC.  Ghidra names in brackets.  The window is described by globals:
 *   twrow / twcol  cursor (D:9164 / D:9166)      twlines  lines printed since the last --more-- (D:9264)
 *   winy, winx     origin in screen units (D:916C / D:916E)      winh, winw  rows and columns (D:9170 / D:9172)
 *   wincol         background colour (D:9174)    twclr  pen colour (D:9176)   twbuf  window keeps a line buffer (D:9178)
 *   winh0 (D:9168) rows at set-up, twmark (D:916A) = -1.  One row = 4 screen units, one column = 4 units.
 * The "nohide" variants are copies of the same code that call tw_newline(0) (scroll on the page being drawn) instead of tw_newline(-1)
 * (switch drawing to the shown page for the scroll).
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
extern WORD winh0, twmark;	/* D:9168, D:916A */

VOID tw_redraw_all();
VOID tw_print_chars();
WORD tw_wrap_scan();

VOID tw_init(y0, x0, rows, cols, colour, buffered)
WORD y0, x0, rows, cols, colour;
BYTE buffered;
{
	twrow = 0;
	twcol = 0;
	twlines = 0;
	twclr = TX_INVERSE;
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
	twclr = TX_INVERSE;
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

/*
 * txtwin2: formatted output to the message window, BTX paragraphs, line input, the --more-- prompt.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1EBC..0x2142.  Ghidra names in brackets.  Window globals: see txtwin.c.
 *
 *   C:01EBC  tw_printf     sprintf(buf, "%r", fmt, &args) into a 330-byte buffer, then tw_puts      (txt_printf)
 *   C:01EE8  tw_printf_nh  the same through tw_puts_nh                                              (txt_printf_nohide)
 *   C:01F14  tw_printf_sel flag: tw_printf, or reset the line count and tw_printf_nh                (txt_printf_sel)
 *   C:01F52  tw_btx        print BTX text id: lines are fetched one after the other while they start with '&'  (txt_print_btx)
 *   C:01F96  tw_input      print the prompt, read a line with inpline in a message-strip level, echo it  (txt_input_line)
 *   C:02062  tw_more       draw "--more--", wait for a key, step back 8 columns and erase it         (txt_more_prompt)
 *
 * tw_printf_sel calls tw_printf and tw_printf_nh with bsr.b (same file).
 */
VOID tw_puts_nh();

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

VOID tw_btx(group, id)
WORD group, id;
{
	BYTE buf[300];

	do {
		btx_text(group, id, buf);
		tw_puts(buf + (buf[0] == '&'));
		id++;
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
	msgopen(twrow * 4 + winy, (winx - CO_HALF) / 2);
	msgcolr(-2);
	r = inpline(NULL, buf, maxlen, twcol * 2);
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
	Tmouse(TG_ALWAYS, AL_BUSY);
	kbwait();
	timer_set_deadline(0, timrd() + t);
	twcol -= 8;
	tw_buf_clear_from(twrow, twcol);
	fillrec(twrow * 4 + winy, twcol * 4 + winx, (twrow + 1) * 4 + winy, (twcol + 8) * 4 + winx, wincol);
	setshow(shown);
}

/*
 * txtwin3: the message window's line buffer: rules, redrawing, printing a piece of a line, paging, scrolling, word wrap.
 *
 * Original: STARFLT.AGO hunk 0, C:0x2142..0x262E (the last 90 bytes are the string constants of racename).  Ghidra names in brackets.  Window globals: see txtwin.c.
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
/* data moved here from the data-only modules of the relink */
/* D:0CAA 4 bytes - tick of the last scroll step in tw_newline */
LONG lasttick = 0;

extern BYTE linebuf[];		/* D:917A 6 x 39 */
extern LONG lasttick;		/* D:0CAA */

VOID tw_redraw_line();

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
		fillrec(y, winx, y + 1, winw * 4 + winx, CLR_BLACK);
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

VOID tw_newline(onshown)
BYTE onshown;
{
	WORD i;
	BYTE shown;

	twcol = 0;
	twlines++;
	twrow++;
	if (twrow < winh)
		return;
	if (onshown) {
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
		scrlrec(winy, winx, winh * 4 + winy, winw * 4 + winx, HALVES(1), 0, wincol);
	} while (++i < 4);
	twrow--;
	if (onshown)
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
