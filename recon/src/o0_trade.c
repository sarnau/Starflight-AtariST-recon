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
#include "gs.h"
#include "gfx.h"
#include "txt.h"
#include "coords.h"
#include "tiles.h"

/* the items of the Trade Depot dialog; Buy / Sell / Scan are also the modes of trade_depot_screen */
#define TRD_EXIT	0	/* Exit button */
#define TRD_BUY		1	/* Buy button (For Sale) */
#define TRD_SELL	2	/* Sell button (Ship Hold) */
#define TRD_SCAN	3	/* Scan button (Artifact Analysis) */
#define TRD_OPTIONS	4	/* the image button (leave) */

WORD dlgrun();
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
		dlgadd(DI_BUTTON, AT_MID(10), AT_MID(-16), "Exit", DS_CLOSE, DA_KEY, 'e',
		    DI_BUTTON, AT_MID(-20), AT_MID(-16), "Buy", DS_CLOSE, DA_KEY, 'b',
		    DI_BUTTON, AT_MID(-10), AT_MID(-16), "Sell", DS_CLOSE, DA_KEY, 's',
		    DI_BUTTON, AT_MID(0), AT_MID(-16), "Scan", DS_CLOSE, DA_KEY, 'a',
		    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
		    0);
		dlgdraw(-1);
		setshow(-1);
		palette_reset();
		choice = dlgrun(0L, NULL);
		msgclose();
		if (choice > TRD_EXIT && choice < TRD_OPTIONS) {
			switch (choice) {
			case TRD_BUY:
				screen_title("For Sale");
				break;
			case TRD_SELL:
				screen_title("Ship Hold");
				break;
			case TRD_SCAN:
				screen_title("Artifact Analysis");
				break;
			}
			more = trade_depot_screen(choice);
			msgclose();
			choice = TRD_OPTIONS;
		} else
			more = 0;
	} while (more);
	bank_log_transaction(4, game_state_get_long(GS_CREDITS) - credits0);
	return choice == TRD_OPTIONS ? 0 : 8;
}
