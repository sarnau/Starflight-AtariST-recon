/*
 * o1_pad_draw.c - the bridge notepad: drawing the six visible lines, the cursor rectangles and the cursor movement.
 *
 * Original: O01.OVL hunk 3, O1:0xF51A..0xF6A4 (394 bytes, four functions).
 * The notepad is a 28 x 39 character buffer in the game state (a pointer to it in D:A0C6); six lines (rows 0..5) are on
 * the screen (4 logical units per character cell, origin y AT_MID(26), x AT(4)), the line number of the top row is
 * padline - padrow.  A cursor is an xor rectangle (colour 0x81).
 *
 *   O1:0F51A  paddraw    clear the text area and draw the six lines                (Ghidra: bridge_notepad_draw)
 *   O1:0F578  padcursor  if the cursor is shown, xor the old and the new cursor rectangle    (bridge_fn_f578_o1)
 *   O1:0F5FE  padrow_step  row + delta; leaving the six rows scrolls the text area          (bridge_notepad_step_row)
 *   O1:0F676  padcol_step  column + delta, wrapping 0..37                                    (bridge_notepad_step_col)
 */
#include "sf.h"
#include "gfx.h"
#include "snd.h"
#include "txt.h"
#include "bridge.h"
#include "coords.h"
#include "colours.h"

VOID paddraw()
{
	WORD i;

	fillrec(AT_MID(26), AT(4), AT_MID(50), AT(156), CLR_WHITE);
	for (i = 0; i < PAD_ROWS; i++)
		prntat(i * 4 + AT_MID(26), AT(4), TX_INVERSE, notepad[i]);
}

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
		col = NOTE_COLS - 1;
	else if (col >= NOTE_COLS)
		col = 0;
	return col;
}
