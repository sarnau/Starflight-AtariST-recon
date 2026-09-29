/*
 * o0_bank.c - the Bank screen of the Starport (O0:0x131E..0x14D0, 434 bytes; strings and the type table are in the data
 * hunk: +s).
 *
 *   O0:131E  bank_screen   apply interest (resident bank_apply_interest), list the last transactions (date, type, signed
 *                          amount; the ring at GS+0x254) and the balance, wait for a click; returns 8   (Ghidra: bank_screen)
 *
 * banktype[] (D:3F90) holds the type names: 1 Personnel, 2 Game Purchase, 3 Ship Configuration, 4 Trade Depot, 5 Interest,
 * 6 Operations (entry 0 is the empty string).
 */
#include "sf.h"
#include "gs.h"
#include "gfx.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"

VOID bank_apply_interest();

BYTE *banktype[] = {
	"", "Personnel..........", "Game Purchase......", "Ship Configuration.",
	"Trade Depot........", "Interest...........", "Operations........."
};

WORD bank_screen()
{
	LONG amt;
	WORD i, off, y, m, d;
	BYTE sign;

	bank_apply_interest();
	screen_title("Bank");
	prntat(AT_MID(-34), AT_MID(-64), TX_INVERSE, "Date");
	fillrec(AT_MID(-30), AT_MID(-64), AT_MID(-29), AT_MID(-48), CLR_BLACK);
	prntat(AT_MID(-34), AT_MID(-24), TX_INVERSE, "Transaction");
	fillrec(AT_MID(-30), AT_MID(-24), AT_MID(-29), AT_MID(20), CLR_BLACK);
	prntat(AT_MID(-34), AT_MID(52), TX_INVERSE, "Amt.");
	fillrec(AT_MID(-30), AT_MID(52), AT_MID(-29), AT_MID(68), CLR_BLACK);
	for (off = 0, i = 0; i < gs_ntrans; i++, off += TR_SIZE) {
		amt = game_state_get_long(off + GS_TRANS + TR_AMOUNT);
		if (amt < 0) {
			sign = '-';
			amt = -amt;
		} else
			sign = '+';
		date_decode(GSW(off + GS_TRANS + TR_DATE), &y, &m, &d);
		prntat(i * 6 + AT_MID(-26), AT_MID(-76), TX_INVERSE, "%02d-%02d-%4d %s%7l%c", d, m, y, banktype[gsdata[off + GS_TRANS]], amt, sign);
	}
	prntat(AT_MID(28), AT_MID(-44), TX_INVERSE, "( Interest Rate: %2d%% )", 12);
	prntat(AT_MID(34), AT_MID(-32), TX_INVERSE, "Account Balance....%7l", game_state_get_long(GS_CREDITS));
	palette_reset();
	msgfront("Click mouse to leave Bank.");
	kbwait();
	msgclose();
	return SP_CONCOURSE;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:40A1 1 bytes */
BYTE bank_pad = 0;
