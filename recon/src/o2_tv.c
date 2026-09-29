/*
 * o2_tv.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o2_tv_util, o2_tv_ui, o2_tv_cruise, o2_tv_cmds, o2_tv_status, o2_crew_vitality, o2_tv_loop, o2_tv_screen.
 */
#include "sf.h"
#include "bridge.h"
#include "cargo.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"
#include "dlgitem.h"
#include "gfx.h"
#include "creature.h"
#include "planet.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

/*
 * The items of the surface dialog built by tv_handler() (o2_tv_handler.c), in the order they are added.  The pad areas pass
 * their item index to tv_direction_command() (the DM_RUN of an area), and the index + TV_PAD_KEY is the direction key (K_*)
 * for tv_move_step().
 */
#define TVI_OPTIONS	0		/* the Options button ('#') */
#define TVI_EMBARK	1		/* the Embark button ('e'), "Exit Look" / "Exit Scan" / "Exit Weapons" in a targeting mode */
#define TVI_ZOOM_OUT	2		/* the zoom out button ('>') */
#define TVI_ICON_KEY	3		/* the icon key button ('?') */
#define TVI_ZOOM_IN	4		/* the zoom in button ('<') */
#define TVI_PAD_NE	5		/* the direction pad areas: K_KP9 */
#define TVI_PAD_E	6		/* K_RIGHT */
#define TVI_PAD_SE	7		/* K_KP3 */
#define TVI_PAD_S	8		/* K_DOWN */
#define TVI_PAD_SW	9		/* K_KP1 */
#define TVI_PAD_W	10		/* K_LEFT */
#define TVI_PAD_NW	11		/* K_KP7 */
#define TVI_PAD_N	12		/* K_UP */
#define TVI_PAD_CENTRE	13		/* K_KP5: stop (clears the cruise direction) */
#define TVI_PAD_FIRST	5		/* the nine pad areas TVI_PAD_NE .. TVI_PAD_CENTRE */
#define TVI_PAD_LAST	13
#define TVI_LOOK	14		/* the Look button ('l') */
#define TVI_SCAN	15		/* the Scan button ('s') */
#define TVI_CARGO	16		/* the Cargo button ('c') */
#define TVI_WEAPON	17		/* the Weapon button ('w') */
#define TVI_ACTION_FIRST	14		/* the four action buttons TVI_LOOK .. TVI_WEAPON */
#define TVI_ACTION_LAST	17
#define TVI_WEAPONS	18		/* the weapon radio group (tvweapon); its flag messages go to both radio buttons */
#define TVI_LASER	19		/* its radio button "Laser" ('l'), hidden until the Weapon mode */
#define TVI_STUNNER	20		/* its radio button "Stunner" ('s'), hidden until the Weapon mode */
#define TVI_CRUISE	21		/* the cruise control check box (K_TAB) */
#define TVI_PICKUP	22		/* the auto-pickup check box ('a') */
#define TV_PAD_KEY	252		/* pad item index + TV_PAD_KEY = its direction key: TVI_PAD_NE + 252 = K_KP9 .. TVI_PAD_N + 252 = K_UP */

/*
 * o2_tv_util: terrain vehicle (TV) small helpers: date, energy gauge, activation, cargo unload.
 *
 * Original: O02.OVL, O2:0x01E6..0x0446 (608 bytes).  Inline strings (this file is compiled without +Q).
 *
 *   O2:01E6  tv_print_date            print the game date dd-mm-yyyy at (y,x)                    (Ghidra: tv_print_date)
 *   O2:0236  tv_draw_energy_gauge     print NONE / RESERVE / n% of the TV fuel; returns 0 when no fuel  (tv_draw_energy_gauge)
 *   O2:0326  tv_activate              "Activating Terrain Vehicle.": fuel 0x7fff, view mode 0, on-foot flag 0  (tv_activate)
 *   O2:037A  tv_select_default_weapon weapon = TVW_STUNNER                                       (tv_select_default_weapon)
 *   O2:0388  tv_is_targeting_mode     tvmode TVM_WEAPON, TVM_SCAN or TVM_LOOK                     (tv_is_targeting_mode)
 *   O2:03B0  cargo_unload_tv_to_ship  move every item of the TV hold (list 2) into the ship hold (list 0)  (cargo_unload_tv_to_ship)
 */
/*
 * The globals of the terrain vehicle screen (used by all the o2_tv_* modules), defined here in address order.  It is a guess that
 * they belong to this module: the bytes only show that they are defined somewhere in the run o2_tv_util .. o2_tv_handler.
 * Initialised data D:613A..6143, bss D:A136..A142; the cursor cell (D:A144..A14A) is defined in o2_tv_cells.c.
 */
BYTE tviconkey = 0;			/* D:613A  the icon key screen is being shown */
BYTE tvatship = 0;			/* D:613B  the Embark button shows "TV at the ship" */
WORD cruisedir = TV_NODIR;		/* D:613C  cruise direction command, TV_NODIR none */
BYTE cruiseon = 0;			/* D:613E  cruise control engaged */
WORD tvweapon = TVW_STUNNER;		/* D:6140  selected weapon (radio group): TVW_LASER or TVW_STUNNER (default) */
BYTE tvshot = 0;			/* D:6142  a shot was fired, resolve it in the idle callback */
BYTE gaugelow = 0;			/* D:6143  set once the low-fuel warning beeped */
extern BYTE tv_unused_flag;			/* D:A136  cleared when a surface mode is entered */
extern WORD cruisesave;			/* D:A142  saved cruise direction while suspended */

VOID tv_fuel_set(), tv_set_view_mode(), tv_set_marker_hidden();
WORD tv_fuel_get();

VOID tv_print_date(y, x, color)
WORD y, x, color;
{
	WORD yr, mo, day;

	date_decode(-1, &yr, &mo, &day);
	prntat(y, x, color, "%02d-%02d-%04d", day, mo, yr);
}

BYTE tv_draw_energy_gauge(y, x)
WORD y, x;
{
	LONG pct;
	WORD fuel;
	WORD col;

	fuel = tv_fuel_get();
	if (fuel <= 0) {
		prntat(y, x, INK(CLR_RED, CLR_WHITE), "NONE   ");
		return 0;
	}
	pct = fuel - 2000;
	pct = pct * 100 / 0x782f;
	if (pct <= 0)
		prntat(y, x, INK(CLR_RED, CLR_WHITE), "RESERVE");
	else {
		if (pct <= 25)
			col = 18;
		else if (pct <= 50) {
			if (!gaugelow) {
				bonk();
				bonk();
				gaugelow = -1;
			}
			col = 18;
		} else
			col = -2;
		prntat(y, x, col, "%3l%%    ", pct);
	}
	return -1;
}

VOID tv_activate()
{
	tv_fuel_set(0x7fff);
	gaugelow = 0;
	tv_set_view_mode(VM_NEAR);
	tv_set_marker_hidden(0);
	tv_set_on_foot(0);
	tw_printf("Activating Terrain Vehicle.\n");
	timrd();
}

VOID tv_select_default_weapon()
{
	tvweapon = TVW_STUNNER;
}

BYTE tv_is_targeting_mode()
{
	return (tvmode == TVM_WEAPON || tvmode == TVM_SCAN || tvmode == TVM_LOOK);
}

VOID cargo_unload_tv_to_ship()
{
	BYTE cat, sub;
	WORD qty;

	cargo_ui_set_view(0);
	cargo_select(INV_TV);
	while (cargo_has_more()) {
		cat = cargo_cur_type();
		sub = cargo_cur_item();
		qty = cargo_cur_volume();
		if (cat == OBJ_SPECIMEN || cat == OBJ_BIODATA) {
			cargo_move_record(INV_TV, INV_HOLD, cat, sub);
			continue;
		}
		cargo_select(INV_HOLD);
		cargo_add(cat, sub, qty);
		cargo_select(INV_TV);
		cargo_remove_cur();
	}
}

/*
 * o2_tv_ui: terrain vehicle screen: dialog item helpers and the Weapon / Scan / Look mode switches.
 *
 * Original: O02.OVL, O2:0x0446..0x0878 (1074 bytes).  Inline strings (compiled without +Q).  The dialog toolkit calls are
 * DLItem(item, msg, arg) and dlgeach(first, last, msg, arg) of dlglist.c; messages from dlgitem.h.
 *
 *   O2:0446  tv_ui_enable_direction_buttons   the pad areas TVI_PAD_*: back to their own mouse pointers (DA_CURSOR, the
 *                                             arrows AL_ARROW_* and AL_CENTRE; the targeting modes set AL_BLANK)
 *   O2:04E2  tv_draw_weapon_frame             frame rectangle round the weapon panel
 *   O2:0506  tv_ui_hide_direction_pad         hide the pad areas TVI_PAD_FIRST .. TVI_PAD_LAST
 *   O2:0520  tv_ui_show_direction_pad         show them
 *   O2:053A  tv_ui_hide_all_buttons           hide the items TVI_EMBARK .. TVI_STUNNER (unreferenced)
 *   O2:0554  tv_ui_show_all_buttons           show them (unreferenced)
 *   O2:056E  tv_ui_show_action_buttons        show the buttons Look, Scan, Cargo, Weapon (TVI_ACTION_FIRST .. TVI_ACTION_LAST)
 *   O2:0588  tv_ui_hide_action_buttons        hide them
 *   O2:05A2  tv_ui_disable_zoom_buttons        disable the zoom out and zoom in buttons (TVI_ZOOM_OUT, TVI_ZOOM_IN)
 *   O2:05C4  tv_ui_disable_cruise_pickup      disable the Cruise and Auto-Pickup check boxes (TVI_CRUISE, TVI_PICKUP)
 *   O2:05E6  tv_ui_update_cruise_pickup       enable them; set them ON from cruiseon / tv_autopickup_get()
 *   O2:0632  tv_look_mode_enter               Look button: TVM_LOOK, "Select Target With Cursor", TVI_EMBARK = "Exit Look"
 *   O2:06EA  tv_scan_mode_enter               Scan button: TVM_SCAN, "Exit Scan"
 *   O2:07A2  tv_weapon_mode_enter             Weapon button: TVM_WEAPON, "Exit Weapons", the weapon radio group (TVI_WEAPONS:
 *                                             Laser and Stunner) shown
 * (Ghidra names as the function names above.)
 */
VOID tv_cursor_reset();

VOID tv_ui_enable_direction_buttons()
{
	DLItem(TVI_PAD_NE, DA_CURSOR, AL_ARROW_NE);
	DLItem(TVI_PAD_E, DA_CURSOR, AL_ARROW_E);
	DLItem(TVI_PAD_SE, DA_CURSOR, AL_ARROW_SE);
	DLItem(TVI_PAD_S, DA_CURSOR, AL_ARROW_S);
	DLItem(TVI_PAD_SW, DA_CURSOR, AL_ARROW_SW);
	DLItem(TVI_PAD_W, DA_CURSOR, AL_ARROW_W);
	DLItem(TVI_PAD_NW, DA_CURSOR, AL_ARROW_NW);
	DLItem(TVI_PAD_N, DA_CURSOR, AL_ARROW_N);
	DLItem(TVI_PAD_CENTRE, DA_CURSOR, AL_CENTRE);
}

VOID tv_draw_weapon_frame()
{
	fillrec(AT_MID(42), AT(4), AT_MID(50), AT(156), CLR_WHITE);
}

VOID tv_ui_hide_direction_pad()
{
	dlgeach(TVI_PAD_FIRST, TVI_PAD_LAST, DS_HIDDEN);
}

VOID tv_ui_show_direction_pad()
{
	dlgeach(TVI_PAD_FIRST, TVI_PAD_LAST, DC_HIDDEN);
}

VOID tv_ui_hide_all_buttons()
{
	dlgeach(TVI_EMBARK, TVI_STUNNER, DS_HIDDEN);
}

VOID tv_ui_show_all_buttons()
{
	dlgeach(TVI_EMBARK, TVI_STUNNER, DC_HIDDEN);
}

VOID tv_ui_show_action_buttons()
{
	dlgeach(TVI_ACTION_FIRST, TVI_ACTION_LAST, DC_HIDDEN);
}

VOID tv_ui_hide_action_buttons()
{
	dlgeach(TVI_ACTION_FIRST, TVI_ACTION_LAST, DS_HIDDEN);
}

VOID tv_ui_disable_zoom_buttons()
{
	DLItem(TVI_ZOOM_OUT, DS_DISABLED);
	DLItem(TVI_ZOOM_IN, DS_DISABLED);
}

VOID tv_ui_disable_cruise_pickup()
{
	DLItem(TVI_CRUISE, DS_DISABLED);
	DLItem(TVI_PICKUP, DS_DISABLED);
}

VOID tv_ui_update_cruise_pickup()
{
	DLItem(TVI_CRUISE, DC_DISABLED);
	DLItem(TVI_PICKUP, DC_DISABLED);
	if (cruiseon)
		DLItem(TVI_CRUISE, DS_ON);
	if (tv_autopickup_get())
		DLItem(TVI_PICKUP, DS_ON);
}

VOID tv_look_mode_enter()
{
	if (scrback()) {
		setshow(0);
		scrcopy();
	}
	tv_cruise_suspend(0);
	tv_cursor_reset();
	dlgeach(TVI_PAD_FIRST, TVI_PAD_LAST, DA_CURSOR, AL_BLANK);
	tvmode = TVM_LOOK;
	tw_reset_line_count();
	tw_set_rows_nh(6);
	tw_clear_nh();
	tw_printf_sel(0, "Select Target With Cursor\n");
	tv_ui_hide_action_buttons();
	tv_ui_disable_zoom_buttons();
	tv_ui_disable_cruise_pickup();
	DLItem(TVI_EMBARK, DA_TEXT, "Exit Look");
	DLItem(TVI_EMBARK, DC_DISABLED);
	scrflip();
	setshow(-1);
}

VOID tv_scan_mode_enter()
{
	if (scrback()) {
		setshow(0);
		scrcopy();
	}
	tv_cruise_suspend(0);
	tv_cursor_reset();
	dlgeach(TVI_PAD_FIRST, TVI_PAD_LAST, DA_CURSOR, AL_BLANK);
	tvmode = TVM_SCAN;
	tw_reset_line_count();
	tw_set_rows_nh(6);
	tw_clear_nh();
	tw_printf_sel(0, "Select Target With Cursor\n");
	tv_ui_hide_action_buttons();
	tv_ui_disable_zoom_buttons();
	tv_ui_disable_cruise_pickup();
	DLItem(TVI_EMBARK, DA_TEXT, "Exit Scan");
	DLItem(TVI_EMBARK, DC_DISABLED);
	scrflip();
	setshow(-1);
}

VOID tv_weapon_mode_enter()
{
	if (scrback()) {
		setshow(0);
		scrcopy();
	}
	tv_cruise_suspend(0);
	tv_cursor_reset();
	dlgeach(TVI_PAD_FIRST, TVI_PAD_LAST, DA_CURSOR, AL_BLANK);
	tvmode = TVM_WEAPON;
	tw_reset_line_count();
	tv_draw_weapon_frame();
	tw_set_rows_nh(4);
	tw_clear_nh();
	tw_printf_sel(0, "Select Target With Cursor\n");
	tv_ui_hide_action_buttons();
	tv_ui_disable_zoom_buttons();
	tv_ui_disable_cruise_pickup();
	DLItem(TVI_WEAPONS, DC_HIDDEN);
	DLItem(TVI_LASER, DC_HIDDEN);
	DLItem(TVI_EMBARK, DA_TEXT, "Exit Weapons");
	DLItem(TVI_EMBARK, DC_DISABLED);
	scrflip();
	setshow(-1);
}

/*
 * o2_tv_cruise: terrain vehicle: out of fuel, cruise control, icon key button, zoom buttons, embark.
 *
 * Original: O02.OVL, O2:0x0878..0x0E94 (1564 bytes).  Inline strings (compiled without +Q).
 *
 *   O2:0878  tv_out_of_fuel            the TV ran dry: "walk back to your ship" (abandon the cargo on the cell) or, at the
 *                                      ship, embark                                                    (Ghidra: tv_out_of_fuel)
 *   O2:0AAE  tv_cruise_suspend         save the cruise direction, "Cruise Suspended"                   (tv_cruise_suspend)
 *   O2:0AF6  tv_cruise_resume          restore it, "Cruise Resumed"                                    (tv_cruise_resume)
 *   O2:0B30  tv_cruise_toggle          cruise control button                                           (tv_cruise_toggle)
 *   O2:0BC2  tv_cruise_clear_direction cruise direction = TV_NODIR                                     (tv_cruise_clear_direction)
 *   O2:0BD0  tv_is_busy                cruise on, targeting or moving; polled by the resident code     (tv_is_busy)
 *   O2:0BF4  tv_icon_key_button        ICON KEY button callback                                        (tv_icon_key_button)
 *   O2:0C70  tv_zoom_out                                                                                (tv_zoom_out)
 *   O2:0CE8  tv_zoom_in                                                                               (tv_zoom_in)
 *   O2:0D62  tv_check_cargo_overload   hold mass against 500 * (D:A1DA + 1); message                   (tv_check_cargo_overload)
 *   O2:0E08  tv_embark_button          embark: overload check, refuel, unload all cargo, exit code 5   (tv_embark_button)
 *   O2:0E86  tv_request_options_menu   exit code -3                                                    (tv_request_options_menu)
 */

BYTE tv_change_zoom();
VOID tv_abandon_cargo_at_cell(), tv_show_icon_key_screen();
VOID cargo_unload_tv_to_ship();

VOID tv_out_of_fuel()
{
	WORD ay;
	WORD ax;
	WORD by;
	WORD bx;
	WORD cy;
	WORD cx;
	WORD cell;

	tvrepeat = 0;
	abtwait();
	if (tv_is_targeting_mode())
		DLItem(TVI_EMBARK, DM_RUN);
	tv_get_pos(&ay, &ax);
	ship_get_map_pos(&by, &bx);
	tvmode = TVM_WALK;
	tv_set_on_foot(-1);
	if (ay != by || ax != bx) {
		if (ay >= 1152)
			cy = 1152;
		else if (ay < 0)
			cy = 1;
		else
			cy = ay;
		cx = ax;
		creature_box_from_xy(cy, cx, &cell);
		tw_reset_line_count();
		tw_printf("Your Terrain Vehicle has run out of\n");
		tw_printf("fuel, Captain %s. You must walk back to your ship!\n",
		    game_state_ptr(post_slot[POST_CAPTAIN] + CREW_NAME));
		kbtime(15);
		if (cruiseon)
			DLItem(TVI_CRUISE, DM_RUN);
		if (tv_autopickup_get())
			DLItem(TVI_PICKUP, DM_RUN);
		tv_change_zoom(VM_NEAR);
		prntat(AT(24), AT_MID(40), TX_INVERSE, "%3d%% full", 0);
		tv_abandon_cargo_at_cell(cell, cy, cx);
		planet_set_scan_msg_flag(0);
	} else {
		tw_printf("Your Terrain Vehicle has run out of\n");
		tw_printf("fuel, you must embark.\n");
		tv_embark_button();
		kbtime(20);
	}
	tv_ui_hide_direction_pad();
	dlgeach(TVI_ACTION_FIRST, TVI_ACTION_LAST, DS_DISABLED);
	tv_ui_disable_zoom_buttons();
	DLItem(TVI_ICON_KEY, DS_DISABLED);
	DLItem(TVI_CRUISE, DS_DISABLED);
	DLItem(TVI_PICKUP, DS_DISABLED);
}

VOID tv_cruise_suspend(quiet)
BYTE quiet;
{
	if (cruiseon) {
		cruisesave = cruisedir;
		cruisedir = TV_NODIR;
		tw_reset_line_count();
		tw_printf_sel(quiet, "Cruise Suspended\n");
	} else
		cruisesave = 0;
}

VOID tv_cruise_resume(quiet)
BYTE quiet;
{
	if (cruisesave) {
		cruisedir = cruisesave;
		tw_reset_line_count();
		tw_printf_sel(quiet, "Cruise Resumed\n");
	}
}

VOID tv_cruise_toggle()
{
	tw_reset_line_count();
	if (!cruiseon) {
		cruiseon = -1;
		cruisedir = TV_NODIR;
		tw_set_rows(4);
		tw_printf("Cruise Control Engaged\nUse Mouse to Select Direction\n");
	} else {
		cruiseon = 0;
		tw_printf("Cruise Control Disengaged\n");
	}
}

VOID tv_cruise_clear_direction()
{
	cruisedir = TV_NODIR;
}

WORD tv_is_busy()
{
	if (cruiseon || tv_is_targeting_mode() || tvmode == TVM_WALK)
		return -1;
	return 0;
}

VOID tv_icon_key_button()
{
	tviconkey = -1;
	Tmouse(TG_ALWAYS, AL_BLANK);
	tv_show_icon_key_screen();
	tw_init(AT_MID(26), AT(4), 4, 38, 1, -1);
	setshow(0);
	tv_redraw_screen(2);
	if (scrback()) {
		scrcopy();
		setshow(0);
	}
	dlgdraw(-1);
	scrflip();
	scrcopy();
	setshow(-1);
	tviconkey = 0;
}

VOID tv_zoom_out()
{
	tw_reset_line_count();
	tv_change_zoom(VM_ZOOM_OUT);
	if (tv_get_view_mode() == VM_FAR) {
		DLItem(TVI_ZOOM_OUT, DS_DISABLED);
		DLItem(TVI_WEAPON, DS_DISABLED);
		DLItem(TVI_SCAN, DS_DISABLED);
		DLItem(TVI_LOOK, DS_DISABLED);
		tv_ui_hide_direction_pad();
		if (cruiseon)
			tv_cruise_suspend(-1);
	} else
		DLItem(TVI_ZOOM_IN, DC_DISABLED);
}

VOID tv_zoom_in()
{
	tw_reset_line_count();
	tv_change_zoom(VM_ZOOM_IN);
	if (!tv_get_view_mode())
		DLItem(TVI_ZOOM_IN, DS_DISABLED);
	else {
		DLItem(TVI_ZOOM_OUT, DC_DISABLED);
		DLItem(TVI_WEAPON, DC_DISABLED);
		DLItem(TVI_SCAN, DC_DISABLED);
		DLItem(TVI_LOOK, DC_DISABLED);
		tv_ui_show_direction_pad();
		if (cruiseon)
			tv_cruise_resume(-1);
		tv_ui_enable_direction_buttons();
	}
}

BYTE tv_check_cargo_overload()
{
	WORD mass;
	WORD room;

	mass = cargo_used_volume(INV_TV);
	room = gs_pods * 500 + 500 - cargo_used_volume(INV_HOLD);
	if (mass > room) {
		tw_printf("Terrain vehicle overloaded.\nDrop %d.%dm3 to embark\n",
		    (mass - room) / 10, (mass - room) % 10);
		return -1;
	}
	return 0;
}

VOID tv_embark_button()
{
	tw_reset_line_count();
	if (tvmode == TVM_DRIVE || tvmode == TVM_WALK) {
		if (tv_check_cargo_overload())
			return;
		tvexit = GM_BRIDGE_EMBARK;
		dlgeach(TVI_OPTIONS, TVI_STUNNER, DS_HIDDEN);
		tw_printf("Refueling TV and transferring all cargo.\n");
		cargo_unload_tv_to_ship();
	} else
		tv_update_buttons(-1);
}

VOID tv_request_options_menu()
{
	tvexit = TV_OPTIONS;
}

/*
 * o2_tv_cmds: terrain vehicle: Embark button state, direction / cursor commands, Cargo button.
 *
 * Original: O02.OVL, O2:0x0E94..0x1066 (466 bytes).  No strings.
 *
 *   O2:0E94  tv_update_embark_button   TVI_EMBARK enabled while the TV is at the ship (tv_at_ship), else disabled   (Ghidra: tv_update_embark_button)
 *   O2:0ED2  tv_direction_command      dispatch on tvmode: TVM_DRIVE -> move / cruise direction; TVM_WEAPON -> fire at the
 *                                      mouse cell; TVM_SCAN / TVM_LOOK -> describe the cell                             (tv_direction_command)
 *   O2:0FCE  tv_cargo_button           Cargo: pick up what lies on the 3 x 3 cells around the TV               (tv_cargo_button)
 */
VOID tv_cruise_clear_direction(), tv_ui_hide_action_buttons(), tv_ui_disable_cruise_pickup();
VOID tv_fire_weapon_beam(), tv_look_scan_at_cell(), tv_pickup_objects_at_cell();

VOID tv_update_embark_button()
{
	if (tv_at_ship()) {
		tvatship = -1;
		DLItem(TVI_EMBARK, DC_DISABLED);
	} else if (tvatship) {
		DLItem(TVI_EMBARK, DS_DISABLED);
		tvatship = 0;
	}
}

VOID tv_direction_command(cmd, arg)
WORD cmd, arg;
{
	WORD y, x;

	tw_reset_line_count();
	switch (tvmode) {
	case TVM_DRIVE:
		if (cmd == TVI_PAD_CENTRE)
			tv_cruise_clear_direction();
		else if (cruiseon)
			cruisedir = cmd;
		else {
			tv_move_step(cmd + TV_PAD_KEY);
			if (arg >= 0) {
				tvrepeat = -1;
				tvdir = cmd;
			} else {
				while (kbd_stat())
					keyget();
			}
			tv_update_embark_button();
		}
		break;
	case TVM_WEAPON:
		moupos(&y, &x);
		tvshot = -1;
		tv_fire_weapon_beam(tvweapon == TVW_STUNNER, y, x);
		break;
	case TVM_LOOK:
		moupos(&y, &x);
		tv_look_scan_at_cell(-1, y, x);
		break;
	case TVM_SCAN:
		moupos(&y, &x);
		tv_look_scan_at_cell(0, y, x);
		break;
	}
}

VOID tv_cargo_button()
{
	WORD y, x;
	WORD d;

	tw_reset_line_count();
	tv_ui_hide_action_buttons();
	tv_ui_disable_zoom_buttons();
	tv_ui_disable_cruise_pickup();
	DLItem(TVI_ICON_KEY, DS_DISABLED);
	tv_get_pos(&y, &x);
	for (d = -1; d < 2; d++) {
		tv_pickup_objects_at_cell(y + d, x - 1);
		tv_pickup_objects_at_cell(y + d, x);
		tv_pickup_objects_at_cell(y + d, x + 1);
	}
	dlgdraw(-1);
	tvexit = TV_CARGO;
}

/*
 * o2_tv_status: terrain vehicle: STATUS panel (date, energy, efficiency, cargo, ship distance) and the palette call.
 *
 * Original: O02.OVL, O2:0x1066..0x11C8 (354 bytes).  Inline strings.
 *
 *   O2:1066  tv_cursor_update        while targeting: follow the mouse with the cursor box
 *   O2:107A  tv_draw_status_values   refresh the values (flag: also the ship distance); returns -1 while there is fuel
 *   O2:10D0  tv_draw_status_panel    labels "Date  :" ... "Ship  :" then the values
 *   O2:118E  tv_planet_palette       TPallette(1, planet class + 3, 0, -1)   (unreferenced; Ghidra tv_fn_118e_o2)
 */
VOID tv_cursor_track(), tv_print_date();
VOID tv_draw_efficiency(), tv_draw_ship_distance();

VOID tv_cursor_update()
{
	if (tv_is_targeting_mode())
		tv_cursor_track();
}

BYTE tv_draw_status_values(ship)
BYTE ship;
{
	tv_print_date(AT(12), AT_MID(36), TX_INVERSE);
	tv_draw_efficiency(AT(20), AT_MID(40));
	if (ship)
		cargo_tv_print_percent_full();
	tv_draw_ship_distance(AT(28), AT_MID(40));
	if (tv_draw_energy_gauge(AT(16), AT_MID(40)))
		return -1;
	return 0;
}

VOID tv_draw_status_panel()
{
	prntat(AT(5), AT_MID(24), TX_INVERSE, "STATUS");
	prntat(AT(12), AT_MID(4), TX_INVERSE, "Date  :");
	prntat(AT(16), AT_MID(4), TX_INVERSE, "Energy:");
	prntat(AT(20), AT_MID(4), TX_INVERSE, "Effic.:");
	prntat(AT(24), AT_MID(4), TX_INVERSE, "Cargo :");
	prntat(AT(28), AT_MID(4), TX_INVERSE, "Ship  :");
	tv_draw_status_values(-1);
}

VOID tv_planet_palette()
{
	WORD c;

	c = planet_get_class();
	if (c <= CLASS_CRYSTAL)
		c = 1;
	else
		c--;
	TPallette(TG_SCREEN, c + SHIP_PALETTE, 0, -1);
}

/*
 * o2_crew_vitality: the CREW VITALITY panel of the surface screen.
 *
 * Original: O02.OVL, O2:0x11C8..0x1388 (448 bytes; includes the empty function at 0x1380).  Inline strings.
 * crew slot i: the ship record (D:A1CC) holds at 0x248 + 2*i the offset of the crew member's record; +0x22 is the name,
 * +0x36 the vitality (0..100).
 *
 *   O2:11C8  crew_draw_vitality_value  print 100% / .NN% / ..N% / Dead at row y; returns 0 for a dead crew member   (Ghidra: crew_draw_vitality_value)
 *   O2:1276  crew_get_vitality_slot                                                                                  (crew_get_vitality_slot)
 *   O2:12A8  crew_get_name_slot                                                                                      (crew_get_name_slot)
 *   O2:12D8  crew_draw_vitality_panel  ENTRY: name and vitality of the six crew members                              (crew_draw_vitality_panel)
 *   O2:1380  tv_idle_nop               empty                                                                         (tv_fn_1380_o2)
 * crew_get_name_slot -> crew_draw_vitality_panel is a bsr.b: one source file.
 */
WORD crew_draw_vitality_value(y, v)
WORD y, v;
{
	if (v >= 100)
		prntat(y, AT_MID(60), TX_INVERSE, "100%%");
	else if (v >= 10)
		prntat(y, AT_MID(60), TX_INVERSE, ".%2d%%", v);
	else if (v >= 1)
		prntat(y, AT_MID(60), TX_INVERSE, "..%1d%%", v);
	else {
		prntat(y, AT_MID(60), TX_INVERSE, "Dead");
		return 0;
	}
	return -1;
}

WORD crew_get_vitality_slot(i)
WORD i;
{
	i *= 2;
	return gsdata[POST_CREW_AT(i) + CREW_VITALITY];
}

BYTE *crew_get_name_slot(i)
WORD i;
{
	i *= 2;
	return game_state_ptr(POST_CREW_AT(i) + CREW_NAME);
}

VOID crew_draw_vitality_panel()
{
	WORD i;
	WORD y;

	prntat(AT(41), AT_MID(8), TX_INVERSE, "  CREW VITALITY  ");
	y = AT(48);
	for (i = 0; i <= POST_DOCTOR; i++) {
		prntat(y, AT_MID(4), TX_INVERSE, "..............");
		prntat(y, AT_MID(4), TX_INVERSE, "%s", crew_get_name_slot(i));
		crew_draw_vitality_value(y, crew_get_vitality_slot(i));
		y += 4;
	}
}

VOID tv_idle_nop()
{
}

/*
 * o2_tv_loop: terrain vehicle: click direction, creature tick and the per-frame idle callback of the surface dialog.
 *
 * Original: O02.OVL, O2:0x1388..0x16A2 (794 bytes).  Inline string "  Embark".  bsr.b tv_idle_callback -> tv_creature_tick
 * shows tv_creature_tick and the idle callback are one file.
 *
 *   O2:1388  tv_walk_step_to_ship   out of fuel, on foot: one step from the TV towards the ship (K_KP* command)          (Ghidra: tv_walk_step_to_ship)
 *   O2:147C  tv_creature_tick        creature pass, then recompute the neighbouring acres                       (tv_creature_tick)
 *   O2:1490  tv_tick_delay_elapsed   TRUE and restamp when more than n ticks have passed (static stamp D:0C92)  (tv_tick_delay_elapsed)
 *   O2:14B8  tv_idle_callback        per frame: game events, creatures, marker blink, weather, walking / cruise / click
 *                                    movement, cursor, status panel, out of fuel; returns 0 to leave the loop   (tv_idle_callback)
 */
WORD creature_ai_tick_neighbourhood();
VOID tv_resolve_shot_at_target(), tv_flash_item_markers();
BYTE tv_draw_status_values();
VOID tv_cursor_update(), tv_idle_nop(), weather_tick();

VOID tv_walk_step_to_ship()
{
	WORD sy;
	WORD sx;
	WORD y1;
	WORD x1;
	WORD y2;
	WORD x2;
	WORD cmd;

	tv_get_pos(&y1, &x1);
	ship_get_map_pos(&y2, &x2);
	planet_dir_vector(x1, y1, x2, y2, &sx, &sy);
	cmd = 0;
	switch (sx) {
	case -1:
		switch (sy) {
		case -1:
			cmd = K_KP7;
			break;
		case 0:
			cmd = K_LEFT;
			break;
		case 1:
			cmd = K_KP1;
			break;
		}
		break;
	case 0:
		switch (sy) {
		case -1:
			cmd = K_UP;
			break;
		case 1:
			cmd = K_DOWN;
			break;
		}
		break;
	case 1:
		switch (sy) {
		case -1:
			cmd = K_KP9;
			break;
		case 0:
			cmd = K_RIGHT;
			break;
		case 1:
			cmd = K_KP3;
			break;
		}
		break;
	}
	tv_move_step(cmd);
}

VOID tv_creature_tick()
{
	if ((BYTE) creature_ai_tick_neighbourhood())
		planet_calc_neighbour_acres();
}

BYTE tv_tick_delay_elapsed(n)
WORD n;
{
	if (timrd() > (LONG) n + tmr0c92) {
		tmr0c92 = timrd();
		return -1;
	}
	return 0;
}

WORD tv_idle_callback()
{
	WORD y, x;

	tw_reset_line_count();
	do {
		setshow(-1);
		if (!(BYTE) clock_tick(-1)) {
			sys_star_flare_kills_ship();
			tvexit = GM_OPTIONS;
			return 0;
		}
		if (timer_poll(-1))
			tv_creature_tick();
		if (tvshot) {
			tv_resolve_shot_at_target();
			tvshot = 0;
		}
		if (!cruiseon && !tv_is_targeting_mode() && tv_tick_delay_elapsed(180))
			tv_flash_item_markers();
		if ((BYTE) hour_changed())
			weather_tick();
		if (tvmode == TVM_WALK) {
			if (!tv_at_ship())
				tv_walk_step_to_ship();
			else {
				tvmode = TVM_DRIVE;
				DLItem(TVI_EMBARK, DA_TEXT, "  Embark");
				DLItem(TVI_EMBARK, DC_DISABLED);
				tvexit = GM_BRIDGE_EMBARK;
				dlgeach(TVI_OPTIONS, TVI_STUNNER, DS_HIDDEN);
				return 0;
			}
		} else if (cruiseon) {
			if (cruisedir > 0 && tv_move_step(cruisedir + TV_PAD_KEY)) {
				dlghit();
				if (tv_at_ship()) {
					tvatship = -1;
					DLItem(TVI_EMBARK, DC_DISABLED);
				} else if (tvatship) {
					DLItem(TVI_EMBARK, DS_DISABLED);
					tvatship = 0;
				}
			}
		} else if (tvrepeat && (BYTE) moubutn() && !mouclik(&y, &x)) {
			y = dlghit();
			if (y >= TVI_PAD_NE && y <= TVI_PAD_N)
				tvdir = y;
			else if (y == TVI_PAD_CENTRE)
				tvdir = TV_NODIR;
			if (tvdir >= 0) {
				tv_move_step(tvdir + TV_PAD_KEY);
				tv_update_embark_button();
			}
		} else
			tvrepeat = 0;
		tv_cursor_update();
		if (!tv_draw_status_values(0) && tvmode != TVM_WALK)
			tv_out_of_fuel();
		if (over_get()) {
			tvexit = GM_OPTIONS;
			return 0;
		}
		tv_idle_nop();
	} while (tvrepeat && tvexit == GM_STAY);
	return -1;
}

/*
 * o2_tv_screen: terrain vehicle: button states for every TV mode, screen redraw, mode entry, specimen transfer.
 *
 * Original: O02.OVL, O2:0x16A2..0x1AEE (1100 bytes).  Inline strings; the two switches have jump tables after the case bodies.
 *
 *   O2:16A2  tv_zoom_button_states       TVI_ZOOM_OUT / TVI_ZOOM_IN from the zoom level (tv_get_view_mode)                        (Ghidra: tv_zoom_button_states)
 *   O2:1706  tv_update_buttons           refresh every button for tvmode (TVM_*), back to TVM_DRIVE (flag: erase the cursor)  (tv_update_buttons)
 *   O2:1924  tv_redraw_screen            tiles, crew and status panels, terrain, cursor, buttons            (tv_redraw_screen)
 *   O2:19AC  tv_enter_mode               set the surface state up for an entry mode (GM_BRIDGE / GM_BRIDGE_EMBARK: landed, TV_OPTIONS, TV_CARGO)  (tv_enter_mode)
 *   O2:1A6A  cargo_take_egg_and_device_to_tv    landing: the Black Egg and the Flat Device go from the ship's hold to the TV's(cargo_take_egg_and_device_to_tv)
 */

VOID tv_autopickup_clear(), crew_calc_heal_rate(), tv_set_view_mode_clamped();
VOID tv_ui_update_cruise_pickup(), tv_cursor_erase();
VOID tv_ui_show_action_buttons();
VOID tv_draw_status_panel(), weather_init();
VOID tv_zoom_button_states();

VOID tv_zoom_button_states()
{
	switch (tv_get_view_mode()) {
	case VM_NEAR:
		DLItem(TVI_ZOOM_OUT, DC_DISABLED);
		DLItem(TVI_ZOOM_IN, DS_DISABLED);
		break;
	case VM_MID:
		DLItem(TVI_ZOOM_OUT, DC_DISABLED);
		DLItem(TVI_ZOOM_IN, DC_DISABLED);
		break;
	case VM_FAR:
		DLItem(TVI_ZOOM_IN, DC_DISABLED);
		break;
	}
}

VOID tv_update_buttons(erase)
BYTE erase;
{
	if (!tviconkey) {
		tw_set_rows_nh(4);
		DLItem(TVI_EMBARK, DA_TEXT, "   Embark   ");
		if (!tv_at_ship())
			DLItem(TVI_EMBARK, DS_DISABLED);
		tv_ui_update_cruise_pickup();
		DLItem(TVI_ICON_KEY, DC_DISABLED);
		if (tvmode == TVM_LOOK || tvmode == TVM_SCAN || tvmode == TVM_WEAPON) {
			if (cruiseon)
				tv_cruise_resume(0);
			if (erase)
				tv_cursor_erase();
			tv_ui_enable_direction_buttons();
			if (tvmode == TVM_WEAPON) {
				dlgeach(TVI_WEAPONS, TVI_LASER, DS_HIDDEN);
				fillrec(AT_MID(42), AT(4), AT_MID(50), AT(156), CLR_WHITE);
			}
		} else if (tvmode == TVM_NOPAD)
			tv_ui_show_direction_pad();
		if (tvmode != TVM_WALK)
			tvmode = TVM_DRIVE;
		if (tv_get_view_mode() == VM_FAR) {
			DLItem(TVI_ZOOM_OUT, DS_DISABLED);
			DLItem(TVI_WEAPON, DS_DISABLED);
			DLItem(TVI_SCAN, DS_DISABLED);
			DLItem(TVI_LOOK, DS_DISABLED);
			tv_ui_hide_direction_pad();
			if (cruiseon)
				tv_cruise_suspend(0);
		} else {
			tv_ui_show_action_buttons();
			tv_zoom_button_states();
		}
	} else {
		switch (tvmode) {
		case TVM_DRIVE:
			tw_set_rows_nh(4);
			tv_zoom_button_states();
			break;
		case TVM_WEAPON:
			tw_set_rows_nh(6);
			dlgeach(TVI_WEAPONS, TVI_LASER, DC_HIDDEN);
			tv_ui_disable_zoom_buttons();
			DLItem(TVI_WEAPON, DM_RUN);
			break;
		case TVM_LOOK:
			tw_set_rows_nh(6);
			tv_ui_disable_zoom_buttons();
			DLItem(TVI_LOOK, DM_RUN);
			break;
		case TVM_SCAN:
			tw_set_rows_nh(6);
			tv_ui_disable_zoom_buttons();
			DLItem(TVI_SCAN, DM_RUN);
			break;
		case TVM_WALK:
			tw_set_rows_nh(4);
			DLItem(TVI_CRUISE, DS_DISABLED);
			break;
		default:
			Error("undef p_mode %d", tvmode);
		}
	}
}

VOID tv_redraw_screen(mode)
WORD mode;
{
	WORD y, x;

	Tdraw(AT(0), AT(0), TG_SCREEN, SHIP_SCREEN);
	Tdraw(AT(2), AT_MID(0), TG_SCREEN, SHIP_WINDOW);
	Tdraw(AT(38), AT_MID(0), TG_SCREEN, SHIP_WINDOW);
	crew_draw_vitality_panel();
	tv_draw_status_panel();
	tv_get_pos(&y, &x);
	tv_draw_coordinates(y, x);
	planet_redraw_view();
	tv_draw_center_marker();
	setshow(0);
	tv_update_buttons(mode != -3);
}

VOID tv_enter_mode(mode)
WORD mode;
{
	abtwait();
	abort_enable(-1);
	switch (mode) {
	case GM_BRIDGE:
	case GM_BRIDGE_EMBARK:
		tv_autopickup_clear();
		cruiseon = 0;
		crew_calc_heal_rate();
		weather_init();
		tv_set_view_mode_clamped(VM_NEAR);
		planet_calc_neighbour_acres();
		tv_unused_flag = 0;
		tvatship = 0;
		planet_set_scan_msg_flag(0);
		tv_redraw_screen(mode);
		break;
	case TV_OPTIONS:
		cruiseon = 0;
		tv_autopickup_clear();
		tv_redraw_screen(mode);
		if (tvmode != TVM_WALK)
			tvmode = TVM_DRIVE;
		break;
	case TV_CARGO:
		tv_update_buttons(-1);
		break;
	default:
		Error("ptinit %d", mode);
	}
	moudef(NULL);
	tvexit = GM_STAY;
}

VOID cargo_take_egg_and_device_to_tv()
{
	WORD n;

	cargo_select(INV_HOLD);
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_BLACK_EGG)) {
		n = cargo_cur_volume();
		cargo_remove_cur();
		cargo_select(INV_TV);
		cargo_add(OBJ_ARTIFACT, ART_BLACK_EGG, n);
	}
	cargo_select(INV_HOLD);
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_FLAT_DEVICE)) {
		n = cargo_cur_volume();
		cargo_remove_cur();
		cargo_select(INV_TV);
		cargo_add(OBJ_ARTIFACT, ART_FLAT_DEVICE, n);
	}
}
