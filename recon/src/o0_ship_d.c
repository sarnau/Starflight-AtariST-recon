/*
 * o0_ship_d.c - the Ship Configuration screen of the Starport.
 *
 * Original: O00.OVL code hunk, O0:0x3FA6..0x4462 (1212 bytes, one function; strings in the data hunk: +s).
 *
 *   O0:3FA6  shipcfg_screen   Buy, Sell (part chooser), Repair (all parts to 100 %), Name (ISS name), Exit; logs the change of the
 *                             balance as a Ship Configuration transaction (bank type 3); returns 8 after Exit
 *                                                                                          (Ghidra: shipcfg_screen)
 * Dialog results: 0 Buy, 1 Sell, 2 Repair, 3 Name, 4 Exit, 5 the image button (leave).  shipbuying (D:9DE8) is the chooser mode.
 */
#include "sf.h"
#include "w13_ui.h"
#include "w13_gs.h"

BYTE shipbuying;		/* D:9DE8 the part chooser is in Buy mode (-1) or Sell mode (0) */

BYTE inpline();
WORD dlgrun(), ui_confirm_at();
LONG game_state_get_long(), ship_repair_cost();
VOID screen_title(), fillrec(), prntat(), ship_draw_stats(), dlgnew(), dlgadd(), DLItem(), dlgdraw(), TPallette(), setshow();
VOID ship_parts_dialog(), ship_show_prices(), ship_show_repairs(), msgfront(), kbwait(), msg(), game_state_set_long();
VOID game_state_set_word(), ship_show_balance(), game_state_set_string(), scrcopy(), scrflip(), msgclose(), bank_log_transaction();

WORD shipcfg_screen()
{
	LONG credits0, cost;
	WORD choice, k;
	BYTE name[14];

	credits0 = game_state_get_long(GS_CREDITS);
	screen_title("Ship Construction");
	fillrec(0x2707, 0x1f44, 0x2708, 0x270c, 7);
	fillrec(0x1f4e, 0x2ee5, 0x2706, 0x2ee6, 7);
	prntat(0x2ebe, 0x2ee8, -2, "ISS");
	prntat(0x2ec4, 0x2ee8, -2, "Cargo Pods:");
	prntat(0x2eca, 0x2ee8, -2, "Engines:");
	prntat(0x2ece, 0x2ee8, -2, "Shields:");
	prntat(0x2ed2, 0x2ee8, -2, "Armor:");
	prntat(0x2ed6, 0x2ee8, -2, "Missiles:");
	prntat(0x2eda, 0x2ee8, -2, "Lasers:");
	prntat(0x2efa, 0x2ee8, -2, "Mass:     Tons");
	prntat(0x2efe, 0x2ee8, -2, "Acceleration:   G");
	prntat(0x2f04, 0x2ee8, -2, "Endurium:      M");
	prntat(0x2f02, 0x2f28, -2, "3");
	ship_draw_stats();
	do {
		fillrec(0x2ebc, 0x2e92, 0x2f08, 0x2ee4, 1);
		prntat(0x2ec0, 0x2e98, -2, "Select Transaction");
		dlgnew();
		dlgadd(DI_BUTTON, 0x2ece, 0x2eb0, "Buy", DA_KEY, 'b', DS_CLOSE,
		    DI_BUTTON, 0x2ed6, 0x2eb0, "Sell", DA_KEY, 's', DS_CLOSE,
		    DI_BUTTON, 0x2ede, 0x2eb0, "Repair", DA_KEY, 'r', DS_CLOSE,
		    DI_BUTTON, 0x2ee6, 0x2eb0, "Name", DA_KEY, 'n', DS_CLOSE,
		    DI_BUTTON, 0x2eee, 0x2eb0, "Exit", DA_KEY, 'e', DS_CLOSE,
		    DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE,
		    0);
		if (!(cost = ship_repair_cost()))
			DLItem(2, 0x10);
		dlgdraw(-1);
		TPallette(1, 6, -1, 0);
		setshow(-1);
		choice = dlgrun(0L, 0L);
		if (choice < 4)
			fillrec(0x2ebc, 0x2e92, 0x2f08, 0x2ee4, 1);
		switch (choice) {
		case 0:
			ship_parts_dialog("Buy");
			prntat(0x2ebe, 0x2e9e, -2, "Select Purchase");
			shipbuying = -1;
			ship_show_prices();
			if (dlgrun(0L, 0L))
				choice = 5;
			break;
		case 1:
			ship_parts_dialog("Sell");
			prntat(0x2ebe, 0x2e9e, -2, "Select Sale Item");
			shipbuying = 0;
			ship_show_prices();
			if (dlgrun(0L, 0L))
				choice = 5;
			break;
		case 2:
			ship_show_repairs(cost);
			if (cost > game_state_get_long(GS_CREDITS)) {
				msgfront("You can't afford it!");
				kbwait();
			} else {
				msg("");
				if (ui_confirm_at(0x2709, 0x1f44, "Repair the entire ship?")) {
					game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - cost);
					for (k = 4; k <= 12; k += 2)
						gsdata[k + 1] = 100;
					for (k = 0x1a60; k <= 0x1a65; k++)
						gsdata[k] = 0;
					gs_sensors = 100;
					gs_commcond = 100;
					if (gs_armor)
						game_state_set_word(GS_ARMORPTS, gs_armor * 300);
					if (gs_shield)
						game_state_set_word(GS_SHIELDEN, gs_shield * gs_shield * 500);
				}
			}
			ship_show_balance();
			break;
		case 3:
			if (inpline("Name: ISS", name, 13))
				game_state_set_string(GS_SHIPNAME, 14, name);
			scrcopy();
			setshow(0);
			ship_draw_stats();
			scrflip();
			setshow(-1);
			break;
		}
		if (choice < 4) {
			scrcopy();
			setshow(0);
		}
	} while (choice < 4);
	msgclose();
	bank_log_transaction(3, game_state_get_long(GS_CREDITS) - credits0);
	return choice == 4 ? 8 : 0;
}
