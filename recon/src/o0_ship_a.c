/*
 * o0_ship_a.c - Ship Configuration, part 1: the part chooser dialog and the price display.
 *
 * Original: O00.OVL code hunk, O0:0x3452..0x3882 (1072 bytes, two functions; strings and the price table in the data hunk: +s).
 * The chooser (Buy and Sell share it): radio group of the parts (item 2: 1 Cargo Pods, 2 Engines, 3 Shielding, 4 Armor,
 * 5 Missile Launcher, 6 Laser Cannon), radio group of the classes 1..5 (item 9), an action button (the label passed in) and Done.
 * shipbuying (D:9DE8) says whether the chooser is in Buy mode (-1) or Sell mode (0).
 *
 *   O0:3452  ship_parts_dialog   build the dialog; the action button calls ship_transaction    (Ghidra: shipcfg_build_parts_dialog)
 *   O0:3632  ship_show_prices    the prices of the five classes of the selected part (or the 500 Mu pod price), the
 *                                affordable / owned class buttons enabled, the action button enabled if something can be done
 *                                                                                    (shipcfg_show_prices)
 *
 * partprice[part][class-1] (D:458A) is the price in hundreds of Mu: rows engines, shields, armor, missiles, lasers.
 * Selling pays price * condition / 105 (condition in percent).
 */
#include "sf.h"
#include "w13_ui.h"
#include "w13_gs.h"

extern BYTE shipbuying;		/* D:9DE8 */

WORD dlgget(), cargo_free_ship_hold();
LONG game_state_get_long();
VOID dlgnew(), dlgadd(), prntat(), fillrec(), DLItem();
VOID ship_show_prices(), ship_transaction();

VOID ship_parts_dialog(label)
BYTE *label;
{
	dlgnew();
	dlgadd(DI_BUTTON, 0x2700, 0x2ec8, "Done", DA_KEY, 'd', DS_CLOSE,
	    DI_BUTTON, 0x2700, 0x2e98, label, DA_CALL, ship_transaction, DA_KEY, '@',
	    DI_RADIOGRP, 6,
	    DI_RADIO, 0x2ec6, 0x2e96, "Cargo Pods..", DA_CALL, ship_show_prices, DA_KEY, 'c',
	    DI_RADIO, 0x2ecc, 0x2e96, "Engines", DA_H, 2, DA_CALL, ship_show_prices, DA_KEY, 'e',
	    DI_RADIO, 0x2ed0, 0x2e96, "Shielding", DA_CALL, ship_show_prices, DA_KEY, 's',
	    0);
	dlgadd(DI_RADIO, 0x2ed4, 0x2e96, "Armor", DA_H, 6, DA_CALL, ship_show_prices, DA_KEY, 'a',
	    DI_RADIO, 0x2ed8, 0x2e96, "Missile Launcher", DA_CALL, ship_show_prices, DA_KEY, 'm',
	    DI_RADIO, 0x2edc, 0x2e96, "Laser Cannon", DA_CALL, ship_show_prices, DA_KEY, 'l',
	    0);
	dlgadd(DI_RADIOGRP, 5,
	    DI_RADIO, 0x2ee6, 0x2e9e, "Class 1...", DA_KEY, '1',
	    DI_RADIO, 0x2eea, 0x2e9e, "Class 2...", DA_KEY, '2',
	    DI_RADIO, 0x2eee, 0x2e9e, "Class 3...", DA_KEY, '3',
	    DI_RADIO, 0x2ef2, 0x2e9e, "Class 4...", DA_KEY, '4',
	    DI_RADIO, 0x2ef6, 0x2e9e, "Class 5...", DA_KEY, '5',
	    DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE,
	    0);
}

WORD partprice[5][5] = {
	{ 10, 80, 200, 400, 1000 },
	{ 40, 120, 320, 700, 1250 },
	{ 15, 31, 62, 125, 250 },
	{ 120, 280, 600, 1200, 2000 },
	{ 80, 200, 540, 900, 1500 }
};

VOID ship_show_prices(item)
WORD item;
{
	WORD part, k, price;
	BYTE ok;

	part = dlgget(2, 0x24);
	if (part <= 1) {
		if (shipbuying)
			ok = (gs_pods < 16 && game_state_get_long(GS_CREDITS) >= 500) ? 1 : 0;
		else
			ok = (gs_pods && cargo_free_ship_hold() >= 500) ? 1 : 0;
		prntat(0x2ec6, 0x2ed0, -2, ok ? "500" : "   ");
		fillrec(0x2ee6, 0x2ecc, 0x2efa, 0x2ee4, 1);
		DLItem(9, 0x10);
	} else {
		prntat(0x2ec6, 0x2ed0, -2, "   ");
		part -= 2;
		ok = 0;
		for (k = 0; k < 5; k++) {
			if (shipbuying) {
				price = partprice[part][k];
				if (gsdata[part + part + 4] == 0 && game_state_get_long(GS_CREDITS) >= (LONG) price * 100) {
					ok = -1;
					DLItem(k + 10, 0x18);
					if (k == 0)
						DLItem(k + 10, 4);
				} else
					DLItem(k + 10, 0x10);
			} else {
				DLItem(9, 0x10);
				if (gsdata[part + part + 4] == k + 1) {
					price = (LONG) partprice[part][k] * gsdata[part + part + 5] / 105;
					ok = -1;
				} else
					price = 0;
			}
			prntat((k << 2) + 0x2ee6, 0x2ecc, -2, price ? "%4d00" : "      ", price);
		}
	}
	DLItem(1, ok ? 0x18 : 0x10);
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:45D5 1 bytes */
BYTE data_45d5 = 0;
