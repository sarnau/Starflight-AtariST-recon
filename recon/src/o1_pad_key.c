/*
 * o1_pad_key.c - the bridge notepad: buffer setup, opening the screen and the editor (keys and mouse clicks).
 *
 * Original: O01.OVL hunk 3, O1:0xE8F0..0xF01E (1838 bytes, four functions, inline strings).  Worker w17.
 *
 *   O1:0E8F0  padinit   get the buffer from the game state (resource 0x1612: 28 lines of 39 characters; a fresh buffer
 *                       is filled with blanks and the 28 line flag bytes (offset 0x26) are cleared)    (Ghidra: bridge_notepad_init_buf)
 *   O1:0E942  padnop    empty                                                                            (bridge_notepad_nop)
 *   O1:0E94A  padopen   reset cursor and line, draw the text, show the cursor                             (bridge_notepad_open)
 *   O1:0E9A8  padkey    padkey(key, y, x): blink the cursor every 18 ticks, then handle one key (0 = mouse click at y,x;
 *                       < 0 = nothing): arrows 0x102 right 0x104 down 0x106 left 0x108 up, 8 backspace, 13 return, else a
 *                       character                                                                          (bridge_notepad_key)
 *
 * Cursor state: padrow (0..5, screen row), padcol (0..0x25), padline (0..0x1b, line in the buffer), padblink (cursor shown),
 * padtime (tick of the last blink); oldrow/oldcol are the position before the key.
 */
#include "sf.h"
#include "gfx.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"
#include "coords.h"
#include "colours.h"

/* data moved here from the data-only modules of the relink */
/* D:5E54 4 bytes */
LONG padtime = 0;

extern WORD padrow;		/* D:A0CA */
extern WORD padcol;		/* D:A0CC */
extern WORD padline;		/* D:A0CE */
extern BYTE padblink;		/* D:A0D0 */
extern LONG padtime;		/* D:5E54 */
extern WORD oldrow, oldcol;	/* D:D428, D:D42A */

extern VOID paddraw(), padcursor();
extern WORD padrow_step(), padcol_step();

VOID padinit()
{
	WORD i;

	notepad = (BYTE (*)[39]) game_state_ptr(GS_NOTEPAD);
	if (!notepad[0][0]) {
		memset(notepad, 0x444, 0x20);
		for (i = 0; i < 28; i++)
			notepad[i][0x26] = 0;
	}
}

VOID padnop()
{
}

VOID padopen()
{
	BYTE old;

	old = scrback();
	setshow(-1);
	padtime = timrd();
	padline = 0;
	padcol = 0;
	padrow = 0;
	paddraw();
	fillrec(AT_MID(26), AT(4), AT_MID(30), AT(8), CLR_INVERT);
	padblink = -1;
	setshow(old);
}

VOID padkey(key, y, x)
WORD key, y, x;
{
	BYTE old;

	old = scrback();
	setshow(-1);
	if (timrd() >= padtime + 0x12) {
		fillrec(padrow * 4 + AT_MID(26), padcol * 4 + AT(4), padrow * 4 + AT_MID(30), padcol * 4 + AT(8), CLR_INVERT);
		padblink = !padblink;
		padtime = timrd();
	}
	if (key < 0) {
		setshow(old);
		return;
	}
	oldrow = padrow;
	oldcol = padcol;
	if (key) {
		switch (key) {
		case K_UP:
			if (padline == 0) {
				bonk();
				break;
			}
			padline--;
			padrow = padrow_step(padrow, -1);
			if (oldrow == 0) {
				prntat(AT_MID(26), AT(4), TX_INVERSE, notepad[padline]);
				padcursor(padblink, oldrow + 1, oldcol, padrow, padcol);
			} else
				padcursor(padblink, oldrow, oldcol, padrow, padcol);
			break;
		case K_DOWN:
			if (padline >= 0x1b) {
				bonk();
				break;
			}
			padline++;
			padrow = padrow_step(padrow, 1);
			if (oldrow == 5) {
				prntat(oldrow * 4 + AT_MID(26), AT(4), TX_INVERSE, notepad[padline]);
				padcursor(padblink, oldrow - 1, oldcol, padrow, padcol);
			} else
				padcursor(padblink, oldrow, oldcol, padrow, padcol);
			break;
		case 8:
		case K_LEFT:
			if (padcol == 0 && padline == 0) {
				bonk();
				break;
			}
			padcol = padcol_step(padcol, -1);
			if (oldcol == 0) {
				padrow = padrow_step(padrow, -1);
				padline--;
				if (oldrow == 0) {
					prntat(AT_MID(26), AT(4), TX_INVERSE, notepad[padline]);
					padcursor(padblink, oldrow + 1, oldcol, padrow, padcol);
					break;
				} else
					padcursor(padblink, oldrow, oldcol, padrow, padcol);
			} else
				padcursor(padblink, oldrow, oldcol, padrow, padcol);
			if (key == 8) {
				fillrec(padrow * 4 + AT_MID(26), padcol * 4 + AT(4), padrow * 4 + AT_MID(30), padcol * 4 + AT(8), CLR_WHITE);
				padblink = 0;
				prntat(padrow * 4 + AT_MID(26), padcol * 4 + AT(4), TX_INVERSE, " ");
				notepad[padline][padcol] = 0x20;
				padtime = timrd();
			}
			break;
		case K_RIGHT:
			if (padcol == 0x25 && padline == 0x1b) {
				bonk();
				break;
			}
			padcol = padcol_step(padcol, 1);
			if (oldcol == 0x25) {
				padrow = padrow_step(padrow, 1);
				padline++;
				if (oldrow == 5) {
					prntat(oldrow * 4 + AT_MID(26), AT(4), TX_INVERSE, notepad[padline]);
					padcursor(padblink, oldrow - 1, oldcol, padrow, padcol);
				} else
					padcursor(padblink, oldrow, oldcol, padrow, padcol);
			} else
				padcursor(padblink, oldrow, oldcol, padrow, padcol);
			break;
		case 13:
			padcol = 0;
			if (padline < 0x1b) {
				padrow = padrow_step(padrow, 1);
				padline++;
				if (oldrow == 5) {
					prntat(oldrow * 4 + AT_MID(26), AT(4), TX_INVERSE, notepad[padline]);
					padcursor(padblink, oldrow - 1, oldcol, padrow, padcol);
				} else
					padcursor(padblink, oldrow, oldcol, padrow, padcol);
			} else
				padcursor(padblink, oldrow, oldcol, padrow, padcol);
			break;
		default:
			prntat(oldrow * 4 + AT_MID(26), oldcol * 4 + AT(4), TX_INVERSE, "%c", key);
			notepad[padline][oldcol] = key;
			if (oldcol != 0x25 || padline != 0x1b) {
				padcol = padcol_step(padcol, 1);
				if (padcol < oldcol) {
					padrow = padrow_step(padrow, 1);
					padline++;
					if (oldrow == 5)
						prntat(oldrow * 4 + AT_MID(26), AT(4), TX_INVERSE, notepad[padline]);
				}
			}
			if (padblink)
				fillrec(padrow * 4 + AT_MID(26), padcol * 4 + AT(4), padrow * 4 + AT_MID(30), padcol * 4 + AT(8), CLR_INVERT);
			break;
		}
		padtime = timrd();
	} else {
		padrow = y >> 2;
		padcol = x >> 2;
		padcursor(padblink, oldrow, oldcol, padrow, padcol);
		padline += padrow - oldrow;
	}
	setshow(old);
}
