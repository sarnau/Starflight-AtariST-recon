/*
 * o0_ship_parts.c - Ship Configuration, part 1: the part chooser dialog and the price display.
 *
 * Original: O00.OVL code hunk, O0:0x3452..0x3882 (1072 bytes, two functions; strings and the price table in the data hunk: +s).
 * The chooser (Buy and Sell share it; items SPI_* in port.h): radio group of the parts (SPI_PARTS: 1 Cargo Pods, 2 Engines,
 * 3 Shielding, 4 Armor, 5 Missile Launcher, 6 Laser Cannon), radio group of the classes 1..5 (SPI_CLASSES), an action button
 * (SPI_ACTION, the label passed in) and Done.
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
#include "dlgitem.h"
#include "gs.h"
#include "cargo.h"
#include "gfx.h"
#include "port.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

VOID ship_transaction();

VOID ship_parts_dialog(label)
BYTE *label;
{
	dlgnew();
	dlgadd(DI_BUTTON, AT_FAR(-16), AT_MID(-24), "Done", DA_KEY, 'd', DS_CLOSE,
	    DI_BUTTON, AT_FAR(-16), AT_MID(-72), label, DA_CALL, ship_transaction, DA_KEY, '@',
	    DI_RADIOGRP, 6,
	    DI_RADIO, AT_MID(-26), AT_MID(-74), "Cargo Pods..", DA_CALL, ship_show_prices, DA_KEY, 'c',
	    DI_RADIO, AT_MID(-20), AT_MID(-74), "Engines", DA_H, 2, DA_CALL, ship_show_prices, DA_KEY, 'e',
	    DI_RADIO, AT_MID(-16), AT_MID(-74), "Shielding", DA_CALL, ship_show_prices, DA_KEY, 's',
	    0);
	dlgadd(DI_RADIO, AT_MID(-12), AT_MID(-74), "Armor", DA_H, 6, DA_CALL, ship_show_prices, DA_KEY, 'a',
	    DI_RADIO, AT_MID(-8), AT_MID(-74), "Missile Launcher", DA_CALL, ship_show_prices, DA_KEY, 'm',
	    DI_RADIO, AT_MID(-4), AT_MID(-74), "Laser Cannon", DA_CALL, ship_show_prices, DA_KEY, 'l',
	    0);
	dlgadd(DI_RADIOGRP, 5,
	    DI_RADIO, AT_MID(6), AT_MID(-66), "Class 1...", DA_KEY, '1',
	    DI_RADIO, AT_MID(10), AT_MID(-66), "Class 2...", DA_KEY, '2',
	    DI_RADIO, AT_MID(14), AT_MID(-66), "Class 3...", DA_KEY, '3',
	    DI_RADIO, AT_MID(18), AT_MID(-66), "Class 4...", DA_KEY, '4',
	    DI_RADIO, AT_MID(22), AT_MID(-66), "Class 5...", DA_KEY, '5',
	    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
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

	part = DLGet(SPI_PARTS, DA_W);
	if (part <= 1) {
		if (shipbuying)
			ok = (gs_pods < 16 && game_state_get_long(GS_CREDITS) >= 500) ? 1 : 0;
		else
			ok = (gs_pods && cargo_free_ship_hold() >= 500) ? 1 : 0;
		prntat(AT_MID(-26), AT_MID(-16), TX_INVERSE, ok ? "500" : "   ");
		fillrec(AT_MID(6), AT_MID(-20), AT_MID(26), AT_MID(4), CLR_WHITE);
		DLItem(SPI_CLASSES, DS_DISABLED);
	} else {
		prntat(AT_MID(-26), AT_MID(-16), TX_INVERSE, "   ");
		part -= 2;
		ok = 0;
		for (k = 0; k < 5; k++) {
			if (shipbuying) {
				price = partprice[part][k];
				if (gsdata[part + part + 4] == 0 && game_state_get_long(GS_CREDITS) >= (LONG) price * 100) {
					ok = -1;
					DLItem(k + SPI_CLASS1, DC_DISABLED);
					if (k == 0)
						DLItem(k + SPI_CLASS1, DM_RUN);
				} else
					DLItem(k + SPI_CLASS1, DS_DISABLED);
			} else {
				DLItem(SPI_CLASSES, DS_DISABLED);
				if (gsdata[part + part + 4] == k + 1) {
					price = (LONG) partprice[part][k] * gsdata[part + part + 5] / 105;
					ok = -1;
				} else
					price = 0;
			}
			prntat((k << 2) + AT_MID(6), AT_MID(-20), TX_INVERSE, price ? "%4d00" : "      ", price);
		}
	}
	DLItem(SPI_ACTION, ok ? DC_DISABLED : DS_DISABLED);
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:45D5 1 bytes */
BYTE ship_a_pad = 0;
