/*
 * o1_pad_draw.c - the bridge notepad: drawing the six visible lines, the cursor rectangles and the cursor movement.
 *
 * Original: O01.OVL hunk 3, O1:0xF51A..0xF6A4 (394 bytes, four functions).  Worker w17.
 * The notepad is a 28 x 39 character buffer in the game state (a pointer to it in D:A0C6); six lines (rows 0..5) are on
 * the screen (4 logical units per character cell, origin y 0x2efa, x 0x1f44), the line number of the top row is
 * padline - padrow.  A cursor is an xor rectangle (colour 0x81).
 *
 *   O1:0F51A  paddraw    clear the text area and draw the six lines                (Ghidra: bridge_notepad_draw)
 *   O1:0F578  padcursor  if the cursor is shown, xor the old and the new cursor rectangle    (bridge_fn_f578_o1)
 *   O1:0F5FE  padrow_step  row + delta; leaving the six rows scrolls the text area          (bridge_notepad_step_row)
 *   O1:0F676  padcol_step  column + delta, wrapping 0..0x25                                  (bridge_notepad_step_col)
 */
#include "sf.h"

extern BYTE (*notepad)[39];	/* D:A0C6 */

extern VOID fillrec(), prntat(), scrscroll();
extern LONG timrd();

VOID paddraw()
{
	WORD i;

	fillrec(0x2efa, 0x1f44, 0x2f12, 0x1fdc, 1);
	for (i = 0; i < 6; i++)
		prntat(i * 4 + 0x2efa, 0x1f44, -2, notepad[i]);
}

VOID padcursor(blink, oldrow, oldcol, row, col)
BYTE blink;
WORD oldrow, oldcol, row, col;
{
	if (blink) {
		fillrec(oldrow * 4 + 0x2efa, oldcol * 4 + 0x1f44, oldrow * 4 + 0x2efe, oldcol * 4 + 0x1f48, 0x81);
		fillrec(row * 4 + 0x2efa, col * 4 + 0x1f44, row * 4 + 0x2efe, col * 4 + 0x1f48, 0x81);
		timrd();
	}
}

WORD padrow_step(row, d)
WORD row, d;
{
	row += d;
	if (row < 0 || row >= 6) {
		if (row < 0) {
			scrscroll(0x2efa, 0x1f44, 0x2f12, 0x1fdc, 0xf9c, 0, 1);
			row = 0;
		} else {
			scrscroll(0x2efa, 0x1f44, 0x2f12, 0x1fdc, 0xfa4, 0, 1);
			row = 5;
		}
	}
	return row;
}

WORD padcol_step(col, d)
WORD col, d;
{
	col += d;
	if (col < 0)
		col = 0x25;
	else if (col >= 0x26)
		col = 0;
	return col;
}
