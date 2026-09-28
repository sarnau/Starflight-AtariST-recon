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
#include "bridge.h"
#include "cargo.h"
#include "dlgitem.h"
#include "gfx.h"
#include "comm.h"

/* data moved here from the data-only modules of the relink */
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
struct menurec menu_crew_items[] = {
	{ "Captain", 'c', 0, 0, bridge_station_captain },
	{ "Science Officer", 's', 0, 0, bridge_station_science },
	{ "Navigator", 'n', 0, 0, bridge_station_navigator },
	{ "Engineer", 'e', 0, 0, bridge_station_engineer },
	{ "Communications", 'o', 0, 0, bridge_station_comm },
	{ "Doctor", 'd', 0, 0, bridge_station_doctor }
};

/* D:1B1A 2 bytes */
struct menu menu_crew = { 6, 0, menu_crew_items };

/* D:1B20 141 bytes */
struct menurec menu_captain_items[] = {
	{ "Launch", 'l', 0, 0, bridge_cmd_launch },
	{ "Land", 'l', 0, -1, bridge_cmd_land },
	{ "Disembark", 'd', 0, 0, bridge_cmd_disembark },
	{ "Cargo", 'c', 0, 0, bridge_cmd_cargo },
	{ "Log Planet", 'p', 0, 0, bridge_cmd_log_planet },
	{ "Ship's Log", 's', 0, 0, bridge_cmd_ships_log },
	{ "Bridge", 'b', 0, 0, bridge_cmd_bridge }
};

/* D:1BAE 2 bytes */
struct menu menu_captain = { 7, 0, menu_captain_items };

/* D:1BB4 79 bytes */
struct menurec menu_science_items[] = {
	{ "Sensors", 'n', 0, 0, bridge_cmd_sensors },
	{ "Analysis", 'a', 0, 0, bridge_cmd_analysis },
	{ "Status", 's', 0, 0, bridge_cmd_status },
	{ "Bridge", 'b', 0, 0, bridge_cmd_bridge }
};

/* D:1C04 2 bytes */
struct menu menu_science = { 4, 0, menu_science_items };

/* D:1C0A 186 bytes */
struct menurec menu_navigator_items[] = {
	{ "Leave Orbit", 'o', 0, 0, bridge_cmd_leave_orbit },
	{ "StarMap", 's', 0, 0, bridge_cmd_starmap },
	{ "Raise Shield", 'r', 0, 0, bridge_cmd_raise_shield },
	{ "Lower Shield", 'l', 0, -1, bridge_cmd_lower_shield },
	{ "Arm Weapon", 'a', 0, 0, bridge_cmd_arm_weapon },
	{ "Disarm Weapon", 'd', 0, -1, bridge_cmd_disarm_weapon },
	{ "Fire Weapon", 32, 0, 0, bridge_cmd_fire_weapon },
	{ "Bridge", 'b', 0, 0, bridge_cmd_bridge }
};

/* D:1CC4 2 bytes */
struct menu menu_navigator = { 8, 0, menu_navigator_items };

/* D:1CCA 89 bytes */
struct menurec menu_engineer_items[] = {
	{ "Up", 'u', 0, 0, ship_repair_select_prev },
	{ "Down", 'd', 0, 0, ship_repair_select_next },
	{ "Select", 's', 0, 0, ship_repair_click_select },
	{ "Repair", 'r', 0, 0, ship_repair_begin },
	{ "Bridge", 'b', 0, 0, bridge_cmd_bridge }
};

/* D:1D24 2 bytes */
struct menu menu_engineer = { 5, 0, menu_engineer_items };

/* D:1D2A 77 bytes */
struct menurec menu_comm_items[] = {
	{ "Hail", 'h', 0, -1, comm_cmd_hail },
	{ "Respond", 'r', 0, 0, comm_cmd_respond },
	{ "Distress", 'd', 0, 0, comm_cmd_distress },
	{ "Bridge", 'b', 0, 0, bridge_cmd_bridge }
};

/* D:1D78 2 bytes - argument block of game_0be5c */
struct menu menu_comm = { 4, 0, menu_comm_items };

/* D:1D7E 85 bytes */
struct menurec menu_talk_items[] = {
	{ "Statement", 's', 0, 0, comm_cmd_statement },
	{ "Question", 'q', 0, 0, comm_cmd_question },
	{ "Posture", 'p', 0, 0, comm_cmd_posture },
	{ "Terminate", 't', 0, 0, comm_cmd_terminate }
};

/* D:1DD4 2 bytes */
struct menu menu_talk = { 4, 0, menu_talk_items };

/* D:1DDA 88 bytes */
struct menurec menu_doctor_items[] = {
	{ "Up", 'u', 0, 0, ship_heal_select_prev },
	{ "Down", 'd', 0, 0, ship_heal_select_next },
	{ "Select", 's', 0, 0, ship_heal_click_select },
	{ "Treat", 't', 0, 0, ship_heal_begin },
	{ "Bridge", 'b', 0, 0, bridge_cmd_bridge }
};

/* D:1E32 2 bytes */
struct menu menu_doctor = { 5, 0, menu_doctor_items };

/* D:1E38 62 bytes */
struct menurec menu_landing_items[] = {
	{ "Select Site", 's', 0, 0, bridge_cmd_select_site },
	{ "Descend", 'd', 0, 0, bridge_cmd_descend },
	{ "Abort", 'a', 0, 0, bridge_cmd_abort_landing }
};

/* D:1E76 2 bytes */
struct menu menu_landing = { 3, 0, menu_landing_items };

/* D:1E7C 120 bytes */
struct menurec menu_topics_items[] = {
	{ "Themselves", 't', 0, 0, comm_topic_themselves },
	{ "Other Races", 'r', 0, 0, comm_topic_other_races },
	{ "Old Empire", 'e', 0, 0, comm_topic_old_empire },
	{ "The Ancients", 'a', 0, 0, comm_topic_ancients },
	{ "General Info", 'g', 0, 0, comm_topic_general_info }
};

/* D:1EF4 2 bytes */
struct menu menu_topics = { 5, 0, menu_topics_items };

/* D:1EFA 64 bytes */
struct menurec menu_posture_items[] = {
	{ "Friendly", 'f', 0, 0, comm_posture_friendly },
	{ "Hostile", 'h', 0, 0, comm_posture_hostile },
	{ "Obsequious", 'o', 0, 0, comm_posture_obsequious }
};

/* D:1F3A 2 bytes */
struct menu menu_posture = { 3, 0, menu_posture_items };

/* D:1F40 53 bytes */
struct menurec menu_yesno_items[] = {
	{ "Yes", 'y', 0, 0, comm_answer_yes },
	{ "No", 'n', 0, 0, comm_answer_no },
	{ "Terminate", 't', 0, 0, comm_answer_terminate }
};

/* D:1F76 2 bytes */
struct menu menu_yesno = { 3, 0, menu_yesno_items };

/* D:1F7C 4 bytes */
WORD (*comm_handler)() = 0;

extern struct menu menu_crew, menu_captain, menu_science, menu_navigator, menu_doctor, menu_engineer;
extern struct menu menu_landing, menu_talk, menu_posture, menu_topics, menu_yesno;


extern VOID bridge_set_menu_id();
extern VOID bridge_menu_item_enable(), bridge_menu_draw();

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
		bridge_menu_item_pair(menu, 0, 1, !((comm_alien_lines || comm_unanswered_calls) && (gs_sub == 6 || gs_sub == 7)));
		if (comm_alien_lines || comm_unanswered_calls)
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
