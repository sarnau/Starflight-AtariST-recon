/*
 * bridge_menu.c - the Bridge command menus: station title, menu selection, enabling of menu items, filling the six menu buttons.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xBDCA..0xC3F0 (1574 bytes).
 *
 *   C:0BDCA  bridge_set_station_title  clear the name/title strip and set text items 6 (name) and 7 (title)  (Ghidra: bridge_set_station_title)
 *   C:0BE18  bridge_set_menu           bridge_menu_select(id, redraw both)                                    (bridge_set_menu)
 *   C:0BE32  bridge_menu_item_enable   menu->rec[idx].state = flag ? 0 : 2                                   (bridge_menu_item_enable)
 *   C:0BE5C  bridge_menu_item_pair     show item i (flag) or its alternative j (hidden)                       (bridge_menu_item_pair)
 *   C:0BEA8  bridge_menu_draw          copy the visible records into dialog items 0..5, blank the rest        (bridge_menu_draw)
 *   C:0BFA2  bridge_menu_select        select menu 0..11 (0 crew list, 1 Captain, 2 Science, 3 Navigator, 4 Comm, 5 Doctor,
 *                                      6 Engineer, 7 Landing, 8 Statement/Question, 9 Posture, 10 Topics, 11 Yes/No), enable
 *                                      its items from ship mode and flags, redraw                              (bridge_menu_select)
 */
#include "sf.h"
#include "w11_bridge.h"

/* data moved here from the data-only modules of the relink */
struct rec_1a90 { BYTE *s0; LONG v1; VOID (*f2)(); };
extern VOID bridge_station_captain();
extern VOID bridge_station_comm();
extern VOID bridge_station_doctor();
extern VOID bridge_station_engineer();
extern VOID bridge_station_navigator();
extern VOID bridge_station_science();

/* D:1A90 137 bytes */
struct rec_1a90 data_1a90[] = {
	{ "Captain", 1660944384L, bridge_station_captain },
	{ "Science Officer", 1929379840L, bridge_station_science },
	{ "Navigator", 1845493760L, bridge_station_navigator },
	{ "Engineer", 1694498816L, bridge_station_engineer },
	{ "Communications", 1862270976L, bridge_station_comm },
	{ "Doctor", 1677721600L, bridge_station_doctor }
};

/* D:1B19 1 bytes */
BYTE data_1b19 = 0;

extern struct menu menu_crew, menu_captain, menu_science, menu_navigator, menu_comm, menu_doctor, menu_engineer;
extern struct menu menu_landing, menu_talk, menu_posture, menu_topics, menu_yesno;
extern UBYTE ship_mode;			/* D:A1CD */
extern BYTE side_panel;			/* D:1066 */

extern BYTE flag_ad36, flag_ad21, flag_ad20, flag_a1d3, flag_a1d2, flag_a1d8, flag_a1d6;
extern BYTE flag_bc31, flag_bc30, flag_bc2f, flag_bc2e, flag_bc31;
extern WORD talk_c362, talk_c364;

extern VOID fillrec(), DLItem(), dlgdraw(), bridge_set_menu_id();
extern WORD game_033b4();
extern BYTE ov1_02cfc(), ov1_02d52();
extern VOID bridge_menu_item_enable(), bridge_menu_item_pair(), bridge_menu_draw(), bridge_menu_select();

VOID bridge_set_station_title(name, title)
BYTE *name;
BYTE *title;
{
	WORD item;

	item = 6;
	fillrec(0x2ef1, 0x1f54, 0x2ef9, 0x1f8c, 6);
	DLItem(item, 0x27, name);
	DLItem(item + 1, 0x27, title);
}

VOID bridge_set_menu(id)
WORD id;
{
	bridge_menu_select(-1, -1, id);
}

VOID bridge_menu_item_enable(menu, idx, flag)
struct menu *menu;
WORD idx;
WORD flag;
{
	menu->mn_rec[idx].mr_state = flag ? 0 : 2;
}

VOID bridge_menu_item_pair(menu, i, j, flag)
struct menu *menu;
WORD i;
WORD j;
BYTE flag;
{
	WORD v;

	v = flag ? 0 : -1;
	menu->mn_rec[i].mr_state = v;
	menu->mn_rec[j].mr_state = -1 - v;
}

VOID bridge_menu_draw(menu)
struct menu *menu;
{
	struct menurec *rec;
	WORD n;
	WORD i;
	WORD j;

	n = menu->mn_count;
	rec = menu->mn_rec;
	for (i = 0, j = 0; i < n && j < 6; rec++, i++) {
		if (rec->mr_state >= 0) {
			DLItem(j, 0x20, rec->mr_key);
			DLItem(j, 0x22, rec->mr_call);
			DLItem(j, 0x27, rec->mr_text);
			DLItem(j, rec->mr_state ? 0x10 : 0x18);
			j++;
		}
	}
	while (j < 6) {
		DLItem(j, 0x10);
		DLItem(j, 0x20, 0);
		DLItem(j, 0x22, 0L);
		DLItem(j, 0x27, 0L);
		j++;
	}
}

VOID bridge_menu_select(redraw_items, redraw_dlg, id)
BYTE redraw_items;
BYTE redraw_dlg;
WORD id;
{
	struct menu *menu;

	bridge_set_menu_id(id);
	switch (id) {
	case 1:
		menu = &menu_captain;
		bridge_menu_item_pair(menu, 0, 1, ship_mode == 5 || ship_mode == 10);
		if (ship_mode != 5 && ship_mode != 4 && ship_mode != 10)
			bridge_menu_item_enable(menu, 1, 0);
		bridge_menu_item_enable(menu, 2, ship_mode == 5 || ship_mode == 10);
		bridge_menu_item_enable(menu, 4, ship_mode == 5 || ship_mode == 4);
		break;
	case 2:
		menu = &menu_science;
		bridge_menu_item_enable(menu, 0, (ship_mode == 4 || ship_mode == 6 || ship_mode == 5) && !flag_bc31);
		bridge_menu_item_enable(menu, 1, (ship_mode == 4 || ship_mode == 6 || ship_mode == 5) && !flag_bc31);
		bridge_menu_item_enable(menu, 2, side_panel != 0);
		break;
	case 3:
		menu = &menu_navigator;
		bridge_menu_item_enable(menu, 0, ship_mode == 9 || ship_mode == 4);
		bridge_menu_item_enable(menu, 1, ship_mode != 5);
		if (flag_ad36 || !game_033b4(1, 6)) {
			bridge_menu_item_pair(menu, 2, 3, -1);
			bridge_menu_item_enable(menu, 2, 0);
		} else {
			bridge_menu_item_pair(menu, 2, 3, -1);
			bridge_menu_item_enable(menu, 2, -1);
			bridge_menu_item_pair(menu, 2, 3, !flag_ad21);
			if (!flag_ad21)
				bridge_menu_item_enable(menu, 2, flag_a1d3 && flag_a1d2);
		}
		bridge_menu_item_pair(menu, 4, 5, !flag_ad20);
		if (!flag_ad20)
			bridge_menu_item_enable(menu, 4, (flag_a1d8 && !flag_bc2f) || (flag_a1d6 && !flag_bc2e));
		bridge_menu_item_enable(menu, 6, (ship_mode == 6 || ship_mode == 7) && flag_ad20);
		break;
	case 4:
		menu = &menu_comm;
		bridge_menu_item_pair(menu, 0, 1, !((talk_c362 || talk_c364) && (ship_mode == 6 || ship_mode == 7)));
		if (talk_c362 || talk_c364)
			bridge_menu_item_enable(menu, 1, ship_mode == 6 || ship_mode == 7);
		else
			bridge_menu_item_enable(menu, 0, ship_mode == 6 || ship_mode == 7);
		break;
	case 8:
		menu = &menu_talk;
		break;
	case 5:
		menu = &menu_doctor;
		bridge_menu_item_enable(menu, 3, ov1_02cfc());
		break;
	case 6:
		menu = &menu_engineer;
		bridge_menu_item_enable(menu, 3, ov1_02d52());
		break;
	case 7:
		menu = &menu_landing;
		break;
	case 9:
		menu = &menu_posture;
		break;
	case 10:
		menu = &menu_topics;
		break;
	case 11:
		menu = &menu_yesno;
		break;
	case 0:
	default:
		menu = &menu_crew;
		bridge_menu_item_enable(menu, 4, !flag_bc30);
		break;
	}
	if (redraw_items)
		bridge_menu_draw(menu);
	if (redraw_dlg)
		dlgdraw(0);
}
