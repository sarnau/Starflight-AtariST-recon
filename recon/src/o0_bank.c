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
#include "w13_gs.h"

VOID bank_apply_interest(), screen_title(), prntat(), fillrec(), date_decode(), palette_reset(), msgfront(), kbwait(), msgclose();
LONG game_state_get_long();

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
	prntat(0x2ebe, 0x2ea0, -2, "Date");
	fillrec(0x2ec2, 0x2ea0, 0x2ec3, 0x2eb0, 0);
	prntat(0x2ebe, 0x2ec8, -2, "Transaction");
	fillrec(0x2ec2, 0x2ec8, 0x2ec3, 0x2ef4, 0);
	prntat(0x2ebe, 0x2f14, -2, "Amt.");
	fillrec(0x2ec2, 0x2f14, 0x2ec3, 0x2f24, 0);
	for (off = 0, i = 0; i < gs_ntrans; i++, off += 8) {
		amt = game_state_get_long(off + GS_TRANS + 4);
		if (amt < 0) {
			sign = '-';
			amt = -amt;
		} else
			sign = '+';
		date_decode(*(WORD *) &gsdata[off + GS_TRANS + 2], &y, &m, &d);
		prntat(i * 6 + 0x2ec6, 0x2e94, -2, "%02d-%02d-%4d %s%7l%c", d, m, y, banktype[gsdata[off + GS_TRANS]], amt, sign);
	}
	prntat(0x2efc, 0x2eb4, -2, "( Interest Rate: %2d%% )", 12);
	prntat(0x2f02, 0x2ec0, -2, "Account Balance....%7l", game_state_get_long(GS_CREDITS));
	palette_reset();
	msgfront("Click mouse to leave Bank.");
	kbwait();
	msgclose();
	return 8;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:40A1 1 bytes */
BYTE data_40a1 = 0;
