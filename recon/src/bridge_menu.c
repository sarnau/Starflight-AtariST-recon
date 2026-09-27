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
extern VOID bridge_cmd_bridge();
extern VOID bridge_cmd_cargo();
extern VOID bridge_cmd_disembark();
extern VOID bridge_cmd_land();
extern VOID bridge_cmd_launch();
extern VOID bridge_cmd_log_planet();
extern VOID bridge_cmd_ships_log();
extern VOID bridge_cmd_analysis();
extern VOID bridge_cmd_sensors();
extern VOID bridge_cmd_status();
extern VOID bridge_cmd_arm_weapon();
extern VOID bridge_cmd_disarm_weapon();
extern VOID bridge_cmd_fire_weapon();
extern VOID bridge_cmd_leave_orbit();
extern VOID bridge_cmd_lower_shield();
extern VOID bridge_cmd_raise_shield();
extern VOID bridge_cmd_starmap();
extern VOID ship_repair_begin();
extern VOID ship_repair_click_select();
extern VOID ship_repair_select_next();
extern VOID ship_repair_select_prev();
extern VOID comm_cmd_distress();
extern VOID comm_cmd_hail();
extern VOID comm_cmd_respond();
extern VOID comm_cmd_posture();
extern VOID comm_cmd_question();
extern VOID comm_cmd_statement();
extern VOID comm_cmd_terminate();
extern VOID ship_heal_begin();
extern VOID ship_heal_click_select();
extern VOID ship_heal_select_next();
extern VOID ship_heal_select_prev();
extern VOID bridge_cmd_abort_landing();
extern VOID bridge_cmd_descend();
extern VOID bridge_cmd_select_site();
extern VOID comm_topic_ancients();
extern VOID comm_topic_general_info();
extern VOID comm_topic_old_empire();
extern VOID comm_topic_other_races();
extern VOID comm_topic_themselves();
extern VOID comm_posture_friendly();
extern VOID comm_posture_hostile();
extern VOID comm_posture_obsequious();
extern VOID comm_answer_no();
extern VOID comm_answer_terminate();
extern VOID comm_answer_yes();

/* D:1A90 137 bytes */
struct rec_1a90 data_1a90[] = {
	{ "Captain", 1660944384L, bridge_station_captain },
	{ "Science Officer", 1929379840L, bridge_station_science },
	{ "Navigator", 1845493760L, bridge_station_navigator },
	{ "Engineer", 1694498816L, bridge_station_engineer },
	{ "Communications", 1862270976L, bridge_station_comm },
	{ "Doctor", 1677721600L, bridge_station_doctor }
};

/* D:1B1A 2 bytes */
struct menu menu_crew = { 6, 0, (struct menurec *) data_1a90 };

/* D:1B20 141 bytes */
struct rec_1a90 data_1b20[] = {
	{ "Launch", 1811939328L, bridge_cmd_launch },
	{ "Land", 1812004863L, bridge_cmd_land },
	{ "Disembark", 1677721600L, bridge_cmd_disembark },
	{ "Cargo", 1660944384L, bridge_cmd_cargo },
	{ "Log Planet", 1879048192L, bridge_cmd_log_planet },
	{ "Ship's Log", 1929379840L, bridge_cmd_ships_log },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1BAE 2 bytes */
struct menu menu_captain = { 7, 0, (struct menurec *) data_1b20 };

/* D:1BB4 79 bytes */
struct rec_1a90 data_1bb4[] = {
	{ "Sensors", 1845493760L, bridge_cmd_sensors },
	{ "Analysis", 1627389952L, bridge_cmd_analysis },
	{ "Status", 1929379840L, bridge_cmd_status },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1C04 2 bytes */
struct menu menu_science = { 4, 0, (struct menurec *) data_1bb4 };

/* D:1C0A 186 bytes */
struct rec_1a90 data_1c0a[] = {
	{ "Leave Orbit", 1862270976L, bridge_cmd_leave_orbit },
	{ "StarMap", 1929379840L, bridge_cmd_starmap },
	{ "Raise Shield", 1912602624L, bridge_cmd_raise_shield },
	{ "Lower Shield", 1812004863L, bridge_cmd_lower_shield },
	{ "Arm Weapon", 1627389952L, bridge_cmd_arm_weapon },
	{ "Disarm Weapon", 1677787135L, bridge_cmd_disarm_weapon },
	{ "Fire Weapon", 536870912L, bridge_cmd_fire_weapon },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1CC4 2 bytes */
struct menu menu_navigator = { 8, 0, (struct menurec *) data_1c0a };

/* D:1CCA 89 bytes */
struct rec_1a90 data_1cca[] = {
	{ "Up", 1962934272L, ship_repair_select_prev },
	{ "Down", 1677721600L, ship_repair_select_next },
	{ "Select", 1929379840L, ship_repair_click_select },
	{ "Repair", 1912602624L, ship_repair_begin },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1D24 2 bytes */
struct menu menu_engineer = { 5, 0, (struct menurec *) data_1cca };

/* D:1D2A 77 bytes */
struct rec_1a90 data_1d2a[] = {
	{ "Hail", 1744895999L, comm_cmd_hail },
	{ "Respond", 1912602624L, comm_cmd_respond },
	{ "Distress", 1677721600L, comm_cmd_distress },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1D78 2 bytes - argument block of game_0be5c */
struct menu menu_comm = { 4, 0, (struct menurec *) data_1d2a };

/* D:1D7E 85 bytes */
struct rec_1a90 data_1d7e[] = {
	{ "Statement", 1929379840L, comm_cmd_statement },
	{ "Question", 1895825408L, comm_cmd_question },
	{ "Posture", 1879048192L, comm_cmd_posture },
	{ "Terminate", 1946157056L, comm_cmd_terminate }
};

/* D:1DD4 2 bytes */
struct menu menu_talk = { 4, 0, (struct menurec *) data_1d7e };

/* D:1DDA 88 bytes */
struct rec_1a90 data_1dda[] = {
	{ "Up", 1962934272L, ship_heal_select_prev },
	{ "Down", 1677721600L, ship_heal_select_next },
	{ "Select", 1929379840L, ship_heal_click_select },
	{ "Treat", 1946157056L, ship_heal_begin },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1E32 2 bytes */
struct menu menu_doctor = { 5, 0, (struct menurec *) data_1dda };

/* D:1E38 62 bytes */
struct rec_1a90 data_1e38[] = {
	{ "Select Site", 1929379840L, bridge_cmd_select_site },
	{ "Descend", 1677721600L, bridge_cmd_descend },
	{ "Abort", 1627389952L, bridge_cmd_abort_landing }
};

/* D:1E76 2 bytes */
struct menu menu_landing = { 3, 0, (struct menurec *) data_1e38 };

/* D:1E7C 120 bytes */
struct rec_1a90 data_1e7c[] = {
	{ "Themselves", 1946157056L, comm_topic_themselves },
	{ "Other Races", 1912602624L, comm_topic_other_races },
	{ "Old Empire", 1694498816L, comm_topic_old_empire },
	{ "The Ancients", 1627389952L, comm_topic_ancients },
	{ "General Info", 1728053248L, comm_topic_general_info }
};

/* D:1EF4 2 bytes */
struct menu menu_topics = { 5, 0, (struct menurec *) data_1e7c };

/* D:1EFA 64 bytes */
struct rec_1a90 data_1efa[] = {
	{ "Friendly", 1711276032L, comm_posture_friendly },
	{ "Hostile", 1744830464L, comm_posture_hostile },
	{ "Obsequious", 1862270976L, comm_posture_obsequious }
};

/* D:1F3A 2 bytes */
struct menu menu_posture = { 3, 0, (struct menurec *) data_1efa };

/* D:1F40 53 bytes */
struct rec_1a90 data_1f40[] = {
	{ "Yes", 2030043136L, comm_answer_yes },
	{ "No", 1845493760L, comm_answer_no },
	{ "Terminate", 1946157056L, comm_answer_terminate }
};

/* D:1F76 2 bytes */
struct menu menu_yesno = { 3, 0, (struct menurec *) data_1f40 };

/* D:1F7C 4 bytes */
BYTE comm_handler[4] = { 0, 0, 0, 0 };

extern struct menu menu_crew, menu_captain, menu_science, menu_navigator, menu_comm, menu_doctor, menu_engineer;
extern struct menu menu_landing, menu_talk, menu_posture, menu_topics, menu_yesno;
extern UBYTE gs_sub;			/* D:A1CD */
extern BYTE panel_kind;			/* D:1066 */

extern BYTE in_nebula, shields_up, weapons_armed, gs_shield_cond, gs_shield, laser_class, gs_missile;
extern BYTE sens_off, comm_off, laser_off, miss_off, sens_off;
extern WORD comm_c362, comm_c364;

extern VOID fillrec(), DLItem(), dlgdraw(), bridge_set_menu_id();
extern WORD cargo_hold_amount();
extern BYTE ship_any_crew_injured(), ship_any_component_damaged();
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
		bridge_menu_item_pair(menu, 0, 1, gs_sub == 5 || gs_sub == 10);
		if (gs_sub != 5 && gs_sub != 4 && gs_sub != 10)
			bridge_menu_item_enable(menu, 1, 0);
		bridge_menu_item_enable(menu, 2, gs_sub == 5 || gs_sub == 10);
		bridge_menu_item_enable(menu, 4, gs_sub == 5 || gs_sub == 4);
		break;
	case 2:
		menu = &menu_science;
		bridge_menu_item_enable(menu, 0, (gs_sub == 4 || gs_sub == 6 || gs_sub == 5) && !sens_off);
		bridge_menu_item_enable(menu, 1, (gs_sub == 4 || gs_sub == 6 || gs_sub == 5) && !sens_off);
		bridge_menu_item_enable(menu, 2, panel_kind != 0);
		break;
	case 3:
		menu = &menu_navigator;
		bridge_menu_item_enable(menu, 0, gs_sub == 9 || gs_sub == 4);
		bridge_menu_item_enable(menu, 1, gs_sub != 5);
		if (in_nebula || !cargo_hold_amount(1, 6)) {
			bridge_menu_item_pair(menu, 2, 3, -1);
			bridge_menu_item_enable(menu, 2, 0);
		} else {
			bridge_menu_item_pair(menu, 2, 3, -1);
			bridge_menu_item_enable(menu, 2, -1);
			bridge_menu_item_pair(menu, 2, 3, !shields_up);
			if (!shields_up)
				bridge_menu_item_enable(menu, 2, gs_shield_cond && gs_shield);
		}
		bridge_menu_item_pair(menu, 4, 5, !weapons_armed);
		if (!weapons_armed)
			bridge_menu_item_enable(menu, 4, (laser_class && !laser_off) || (gs_missile && !miss_off));
		bridge_menu_item_enable(menu, 6, (gs_sub == 6 || gs_sub == 7) && weapons_armed);
		break;
	case 4:
		menu = &menu_comm;
		bridge_menu_item_pair(menu, 0, 1, !((comm_c362 || comm_c364) && (gs_sub == 6 || gs_sub == 7)));
		if (comm_c362 || comm_c364)
			bridge_menu_item_enable(menu, 1, gs_sub == 6 || gs_sub == 7);
		else
			bridge_menu_item_enable(menu, 0, gs_sub == 6 || gs_sub == 7);
		break;
	case 8:
		menu = &menu_talk;
		break;
	case 5:
		menu = &menu_doctor;
		bridge_menu_item_enable(menu, 3, ship_any_crew_injured());
		break;
	case 6:
		menu = &menu_engineer;
		bridge_menu_item_enable(menu, 3, ship_any_component_damaged());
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
		bridge_menu_item_enable(menu, 4, !comm_off);
		break;
	}
	if (redraw_items)
		bridge_menu_draw(menu);
	if (redraw_dlg)
		dlgdraw(0);
}
