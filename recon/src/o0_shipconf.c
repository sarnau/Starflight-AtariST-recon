/*
 * o0_shipconf.c - the Ship Configuration screen of the Starport.
 *
 * Original: O00.OVL code hunk, O0:0x3FA6..0x4462 (1212 bytes, one function; strings in the data hunk: +s).
 *
 *   O0:3FA6  shipcfg_screen   Buy, Sell (part chooser), Repair (all parts to 100 %), Name (ISS name), Exit; logs the change of the
 *                             balance as a Ship Configuration transaction (bank type 3); returns 8 after Exit
 *                                                                                          (Ghidra: shipcfg_screen)
 * Dialog items / results SCF_*: Buy, Sell, Repair, Name, Exit, the image button (leave).  shipbuying (D:9DE8) is the chooser mode.
 */
#include "sf.h"
#include "dlgitem.h"
#include "gs.h"
#include "gfx.h"
#include "port.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/* the items of the Ship Configuration dialog */
#define SCF_BUY		0	/* Buy button */
#define SCF_SELL	1	/* Sell button */
#define SCF_REPAIR	2	/* Repair button */
#define SCF_NAME	3	/* Name button */
#define SCF_EXIT	4	/* Exit button */
#define SCF_OPTIONS	5	/* the image button (leave) */

WORD dlgrun();
LONG ship_repair_cost();
VOID ship_parts_dialog(), ship_show_repairs();

WORD shipcfg_screen()
{
	LONG credits0, cost;
	WORD choice, k;
	BYTE name[14];

	credits0 = game_state_get_long(GS_CREDITS);
	screen_title("Ship Construction");
	fillrec(AT_FAR(-9), AT(4), AT_FAR(-8), AT_FAR(-4), CLR_DKBLUE);
	fillrec(AT(14), AT_MID(5), AT_FAR(-10), AT_MID(6), CLR_DKBLUE);
	prntat(AT_MID(-34), AT_MID(8), TX_INVERSE, "ISS");
	prntat(AT_MID(-28), AT_MID(8), TX_INVERSE, "Cargo Pods:");
	prntat(AT_MID(-22), AT_MID(8), TX_INVERSE, "Engines:");
	prntat(AT_MID(-18), AT_MID(8), TX_INVERSE, "Shields:");
	prntat(AT_MID(-14), AT_MID(8), TX_INVERSE, "Armor:");
	prntat(AT_MID(-10), AT_MID(8), TX_INVERSE, "Missiles:");
	prntat(AT_MID(-6), AT_MID(8), TX_INVERSE, "Lasers:");
	prntat(AT_MID(26), AT_MID(8), TX_INVERSE, "Mass:     Tons");
	prntat(AT_MID(30), AT_MID(8), TX_INVERSE, "Acceleration:   G");
	prntat(AT_MID(36), AT_MID(8), TX_INVERSE, "Endurium:      M");
	prntat(AT_MID(34), AT_MID(72), TX_INVERSE, "3");
	ship_draw_stats();
	do {
		fillrec(AT_MID(-36), AT_MID(-78), AT_MID(40), AT_MID(4), CLR_WHITE);
		prntat(AT_MID(-32), AT_MID(-72), TX_INVERSE, "Select Transaction");
		dlgnew();
		dlgadd(DI_BUTTON, AT_MID(-18), AT_MID(-48), "Buy", DA_KEY, 'b', DS_CLOSE,
		    DI_BUTTON, AT_MID(-10), AT_MID(-48), "Sell", DA_KEY, 's', DS_CLOSE,
		    DI_BUTTON, AT_MID(-2), AT_MID(-48), "Repair", DA_KEY, 'r', DS_CLOSE,
		    DI_BUTTON, AT_MID(6), AT_MID(-48), "Name", DA_KEY, 'n', DS_CLOSE,
		    DI_BUTTON, AT_MID(14), AT_MID(-48), "Exit", DA_KEY, 'e', DS_CLOSE,
		    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
		    0);
		if (!(cost = ship_repair_cost()))
			DLItem(SCF_REPAIR, DS_DISABLED);
		dlgdraw(-1);
		TPallette(TG_SCREEN, PORT_SHIP_PALETTE, -1, 0);
		setshow(-1);
		choice = dlgrun(0L, NULL);
		if (choice < SCF_EXIT)
			fillrec(AT_MID(-36), AT_MID(-78), AT_MID(40), AT_MID(4), CLR_WHITE);
		switch (choice) {
		case SCF_BUY:
			ship_parts_dialog("Buy");
			prntat(AT_MID(-34), AT_MID(-66), TX_INVERSE, "Select Purchase");
			shipbuying = -1;
			ship_show_prices();
			if (dlgrun(0L, NULL))
				choice = SCF_OPTIONS;
			break;
		case SCF_SELL:
			ship_parts_dialog("Sell");
			prntat(AT_MID(-34), AT_MID(-66), TX_INVERSE, "Select Sale Item");
			shipbuying = 0;
			ship_show_prices();
			if (dlgrun(0L, NULL))
				choice = SCF_OPTIONS;
			break;
		case SCF_REPAIR:
			ship_show_repairs(cost);
			if (cost > game_state_get_long(GS_CREDITS)) {
				msgfront("You can't afford it!");
				kbwait();
			} else {
				msg("");
				if (confirm_at(AT_FAR(-7), AT(4), "Repair the entire ship?")) {
					game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - cost);
					for (k = GS_ENGINE; k <= GS_ENGINE + 8; k += 2)
						gsdata[k + 1] = 100;
					for (k = GS_OFFLINE; k <= GS_OFFLINE + NOFFLINE - 1; k++)
						gsdata[k] = 0;
					gs_sensor_cond = 100;
					comm_hp = 100;
					if (gs_armor)
						game_state_set_word(GS_ARMORPTS, gs_armor * 300);
					if (gs_shield)
						game_state_set_word(GS_SHIELDEN, gs_shield * gs_shield * 500);
				}
			}
			ship_show_balance();
			break;
		case SCF_NAME:
			if (inpline("Name: ISS", name, 13))
				game_state_set_string(GS_SHIPNAME, 14, name);
			scrcopy();
			setshow(0);
			ship_draw_stats();
			scrflip();
			setshow(-1);
			break;
		}
		if (choice < SCF_EXIT) {
			scrcopy();
			setshow(0);
		}
	} while (choice < SCF_EXIT);
	msgclose();
	bank_log_transaction(3, game_state_get_long(GS_CREDITS) - credits0);
	return choice == SCF_EXIT ? 8 : 0;
}
