/*
 * o1_pad_draw.c - the bridge notepad: drawing the six visible lines, the cursor rectangles and the cursor movement.
 *
 * Original: O01.OVL hunk 3, O1:0xF51A..0xF6A4 (394 bytes, four functions).
 * The notepad is a 28 x 39 character buffer in the game state (the pointer notepad); six lines (rows 0..5) are on
 * the screen (4 logical units per character cell, origin y AT_MID(26), x AT(4)), the line number of the top row is
 * padline - padrow.  A cursor is an xor rectangle (colour 0x81).
 *
 *   O1:0F51A  paddraw    clear the text area and draw the six lines
 *   O1:0F578  padcursor  if the cursor is shown, xor the old and the new cursor rectangle
 *   O1:0F5FE  padrow_step  row + delta; leaving the six rows scrolls the text area
 *   O1:0F676  padcol_step  column + delta, wrapping 0..37
 */
#include "sf.h"
#include "gfx.h"
#include "snd.h"
#include "txt.h"
#include "bridge.h"
#include "coords.h"
#include "colours.h"
#if SF_USA
#include "gs.h"
#include "sys.h"
#endif

VOID paddraw()
{
	WORD i;

	fillrec(AT_MID(26), AT(4), AT_MID(50), AT(156), CLR_WHITE);
	for (i = 0; i < PAD_ROWS; i++)
		prntat(i * 4 + AT_MID(26), AT(4), TX_INVERSE, notepad[i]);
}

#if SF_USA
/*
 * The USA build only: fileproc callbacks that read and write the notepad as a file of its own.  Nothing calls them (the
 * notepad is part of the saved game); the EOA build dropped them.
 */
BYTE pad_read_cb(fh)
WORD fh;
{
	if (Fread(fh, notepad, LOG_LINES * LOG_LINE) != LOG_LINES * LOG_LINE)
		return 0;
	return -1;
}

BYTE pad_write_cb(fh)
WORD fh;
{
	if (Fwrite(fh, notepad, LOG_LINES * LOG_LINE) != LOG_LINES * LOG_LINE)
		return 0;
	return -1;
}
#endif

VOID padcursor(blink, oldrow, oldcol, row, col)
BYTE blink;
WORD oldrow, oldcol, row, col;
{
	if (blink) {
		fillrec(oldrow * 4 + AT_MID(26), oldcol * 4 + AT(4), oldrow * 4 + AT_MID(30), oldcol * 4 + AT(8), CLR_INVERT);
		fillrec(row * 4 + AT_MID(26), col * 4 + AT(4), row * 4 + AT_MID(30), col * 4 + AT(8), CLR_INVERT);
		timrd();
	}
}

WORD padrow_step(row, d)
WORD row, d;
{
	row += d;
	if (row < 0 || row >= PAD_ROWS) {
		if (row < 0) {
			scrlrec(AT_MID(26), AT(4), AT_MID(50), AT(156), HALVES(-4), 0, CLR_WHITE);
			row = 0;
		} else {
			scrlrec(AT_MID(26), AT(4), AT_MID(50), AT(156), HALVES(4), 0, CLR_WHITE);
			row = PAD_ROWS - 1;
		}
	}
	return row;
}

WORD padcol_step(col, d)
WORD col, d;
{
	col += d;
	if (col < 0)
		col = LOG_COLS - 1;
	else if (col >= LOG_COLS)
		col = 0;
	return col;
}
