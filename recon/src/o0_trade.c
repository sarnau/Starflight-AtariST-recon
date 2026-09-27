/*
 * o0_trade.c - the Trade Depot entry screen of the Starport (O0:0x119E..0x131E, 384 bytes; strings in the data hunk: +s).
 *
 *   O0:119E  trade_starport_screen   Buy / Sell / Scan / Exit buttons; each choice runs the resident trade_depot_screen(mode)
 *                                    with its own title (For Sale, Ship Hold, Artifact Analysis); logs the balance change in
 *                                    the bank (type 4); returns 8 (the concourse) unless the image button was chosen
 *                                                                                      (Ghidra: trade_depot_screen_o0_119e)
 */
#include "sf.h"
#include "dlgitem.h"
#include "w13_gs.h"

VOID screen_title(), dlgnew(), dlgadd(), dlgdraw(), setshow(), palette_reset(), msgclose(), bank_log_transaction();
WORD dlgrun();
LONG game_state_get_long();
BYTE trade_depot_screen();

WORD trade_starport_screen()
{
	LONG credits0;
	BYTE choice;
	BYTE more;

	credits0 = game_state_get_long(GS_CREDITS);
	do {
		screen_title("Trade Depot");
		dlgnew();
		dlgadd(DI_BUTTON, 0x2eea, 0x2ed0, "Exit", DS_CLOSE, DA_KEY, 'e',
		    DI_BUTTON, 0x2ecc, 0x2ed0, "Buy", DS_CLOSE, DA_KEY, 'b',
		    DI_BUTTON, 0x2ed6, 0x2ed0, "Sell", DS_CLOSE, DA_KEY, 's',
		    DI_BUTTON, 0x2ee0, 0x2ed0, "Scan", DS_CLOSE, DA_KEY, 'a',
		    DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE,
		    0);
		dlgdraw(-1);
		setshow(-1);
		palette_reset();
		choice = dlgrun(0L, 0L);
		msgclose();
		if (choice > 0 && choice < 4) {
			switch (choice) {
			case 1:
				screen_title("For Sale");
				break;
			case 2:
				screen_title("Ship Hold");
				break;
			case 3:
				screen_title("Artifact Analysis");
				break;
			}
			more = trade_depot_screen(choice);
			msgclose();
			choice = 4;
		} else
			more = 0;
	} while (more);
	bank_log_transaction(4, game_state_get_long(GS_CREDITS) - credits0);
	return choice == 4 ? 0 : 8;
}
