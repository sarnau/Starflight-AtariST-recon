/*
 * bridge.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: game_vars, bridge_land, bridge_sci, bridge_nav, bridge_stat, bridge_panel, bridge_enc, bridge_enter, bridge_idle, bridge_init, bridge_main, bridge_menu.
 */
#include "sf.h"
#include "bridge.h"
#include "cargo.h"
#include "dlgitem.h"
#include "gs.h"
#include "planet.h"
#include "sys.h"
#include "txt.h"
#include "gfx.h"
#include "tv.h"
#include "enc.h"
#include "artifact.h"
#include "creature.h"
#include "snd.h"
#include "comm.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "race.h"
#include "items.h"

/*
 * The items of the Bridge dialog (built in bridge_main), in the order they are added.  Only bridge.c refers to them.
 * The six command buttons show the current command menu (bridge_menu_draw); they are created with the crew stations.
 */
#define BRI_CMD0	0		/* command button 1 (created as "Captain") */
#define BRI_CMD1	1		/* command button 2 ("Science Officer") */
#define BRI_CMD2	2		/* command button 3 ("Navigator") */
#define BRI_CMD3	3		/* command button 4 ("Engineer") */
#define BRI_CMD4	4		/* command button 5 ("Communications"; in the Navigator menu "Fire Weapon") */
#define BRI_CMD5	5		/* command button 6 ("Doctor") */
#define BRI_CMD_COUNT	6		/* the number of command buttons */
#define BRI_STATION_TXT	6		/* text: the station ("Captain", ...) or "ISS" (bridge_set_station_title) */
#define BRI_CREW_TXT	7		/* text: the crew member of that station or the ship name */
#define BRI_OPTIONS	8		/* button '#': the Options (bridge_request_options); run to leave the dialog */
#define BRI_PAD_NE	9		/* direction pad area, key 9 (heading 1); item - 8 = heading */
#define BRI_PAD_E	10		/* direction pad area, key Right (heading 2) */
#define BRI_PAD_SE	11		/* direction pad area, key 3 (heading 3) */
#define BRI_PAD_S	12		/* direction pad area, key Down (heading 4) */
#define BRI_PAD_SW	13		/* direction pad area, key 1 (heading 5) */
#define BRI_PAD_W	14		/* direction pad area, key Left (heading 6) */
#define BRI_PAD_NW	15		/* direction pad area, key 7 (heading 7) */
#define BRI_PAD_N	16		/* direction pad area, key Up (heading 8) */
#define BRI_PAD_STOP	17		/* direction pad centre, key 5 (bridge_pad_center): stop */
#define BRI_PAD_FIRST	BRI_PAD_NE	/* the eight direction areas BRI_PAD_FIRST..BRI_PAD_LAST, */
#define BRI_PAD_LAST	BRI_PAD_N	/* the whole pad BRI_PAD_FIRST..BRI_PAD_STOP */
#define BRI_CRUISE	18		/* check box, key Tab: Cruise Control (bridge_cmd_cruise_toggle) */
#define BRI_LOG_EXIT	19		/* button "Exit Log", key '#' (bridge_log_exit); shown in the Ship's Log */
#define BRI_LOG_KEY	20		/* key handler of the Ship's Log (bridge_log_key) */
#define BRI_LOG_AREA	21		/* area of the Ship's Log notepad (bridge_log_click) */

/*
 * game_vars: small game-state variables and accessors, the terrain vehicle's cargo buffers, the crew station buttons of the
 * bridge and the planet-destroyed event.  Compiled with +S: the string constants live in the DATA hunk (D:106F..D:1190).
 *
 * Original: STARFLT.AGO hunk 0, C:0x871C..0x8B30 (1044 bytes, 36 functions).  Starflight game code.  Whether all of these
 * belong to one source file is not provable (the first function that uses a string constant is cargo_tv_init).
 *
 *   C:0871C  ship_heat_reset / C:0872C bridge_panel_is_status / C:087CC bridge_set_panel_kind / C:087DA bridge_get_panel_kind
 *   C:08742  bridge_set_from_surface / bridge_get_from_surface, C:0885E enc_set/get_alien_present, C:0887A bridge_set/get_menu_id
 *   C:0875E  cargo_tv_inited / C:0876C cargo_tv_init (1000 and 200 byte buffers from the arena) / C:087B2 cargo_tv_free
 *   C:087E8  ui_set_list_sel / ui_get_list_sel / C:08802 bridge_get_panel_list_kind
 *   C:0880E  bridge_crew_name(slot)     name of the crew member of a station (state block word 0x248 + 2 * slot, + 0x22)
 *   C:08834  bridge_ship_name           the ship name (state block +0x10) or " --- "
 *   C:08896  lib_copy_string(dst, src, terminate)   memmove of strlen bytes; optionally NUL; returns the length
 *   C:088D4  bridge_hide_pad / C:088EE bridge_show_pad   the direction pad (items BRI_PAD_FIRST..BRI_PAD_STOP, 9..17) hidden / shown
 *   C:08908..08A1A  bridge_station_captain / science / navigator / engineer / comm / doctor    (station button handlers)
 *   C:08A70  bridge_planet_destroyed_event   tremor / communications-ceased message, record the destroyed planet at 0xB6C
 */
/* data moved here from the data-only modules of the relink */
/* D:1060 1 bytes - artifact flash phase toggled by planet_artifact_flash (0/1) */
BYTE flash_state = 0;

/* D:1061 1 bytes - Cargo requested from the Bridge */
BYTE want_cargo = 0;

/* D:1062 1 bytes - Ship's Log mode active */
BYTE log_active = 0;

/* D:1063 1 bytes - Options requested */
BYTE want_options = 0;

/* D:1064 1 bytes - hull heat escalation 0..4 (ship_hull_heat_damage); non-zero = "computer overheated" (Select Site / Descend refuse) */
BYTE heat_level = 0;

/* D:1065 1 bytes - counts 0..3 between the heat messages */
BYTE heat_wait = 0;

/* D:1066 1 byte - the side panel shown (PANEL_*) */
BYTE panel_kind = PANEL_STATUS;

/* D:1067 1 byte - alignment, never referenced */
BYTE panel_kind_pad = 0;

/* D:1068 2 bytes - the menu of the last conversation command (MENU_*) */
WORD comm_kind = -1;

/* D:106A 2 bytes - menu to select next in bridge_idle_cb / -1 none (set to -1 by bridge_end_comm and after use) */
WORD comm_pending = -1;

/* D:106C 2 bytes - its entry (CMD_*; of MENU_CREW the crew post) */
WORD comm_arg = -1;

/* D:106E 1 bytes - terrain vehicle cargo buffers allocated (cargo_tv_init/cargo_tv_free) */
BYTE cargo_tv_ready = 0;

extern BYTE alien_present;	/* D:9310 */
extern BYTE bridge_from_surface;		/* D:9311 */
extern WORD panel_list_kind;	/* D:92F6 */
extern WORD list_sel;		/* D:92F8 */
extern WORD list_sel2;		/* D:92FA */
extern UBYTE *tv_buf1;		/* D:9312 */
extern UBYTE *tv_buf2;		/* D:9316 */

extern VOID enc_clear_race();

VOID ship_heat_reset()
{
	heat_level = 0;
	heat_wait = 0;
}

BYTE bridge_panel_is_status()
{
	return panel_kind == PANEL_STATUS;
}

VOID bridge_set_from_surface(v)
BYTE v;
{
	bridge_from_surface = v;
}

BYTE bridge_get_from_surface()
{
	return bridge_from_surface;
}

BYTE cargo_tv_inited()
{
	return cargo_tv_ready;
}

VOID cargo_tv_init()
{
	tv_buf1 = arena_alloc(1000, "inittvinven1");
	tv_buf2 = arena_alloc(200, "initTVinven2");
	cargo_init_buffers(tv_buf1, 1000, tv_buf2, 200);
	cargo_tv_ready = -1;
}

VOID cargo_tv_free()
{
	arena_reset(tv_buf1, "finitvinven");
	cargo_tv_ready = 0;
}

VOID bridge_set_panel_kind(v)
BYTE v;
{
	panel_kind = v;
}

BYTE bridge_get_panel_kind()
{
	return panel_kind;
}

VOID ui_set_list_sel(v)
WORD v;
{
	list_sel = v;
}

WORD ui_get_list_sel()
{
	return list_sel;
}

WORD bridge_get_panel_list_kind()
{
	return panel_list_kind;
}

BYTE *bridge_crew_name(slot)
WORD slot;
{
	return game_state_ptr(POST_CREW(slot) + CREW_NAME);
}

BYTE *bridge_ship_name()
{
	BYTE *p;

	p = game_state_ptr(GS_SHIPNAME);
	if (!*p)
		return " --- ";
	return p;
}

VOID enc_set_alien_present(v)
BYTE v;
{
	alien_present = v;
}

BYTE enc_get_alien_present()
{
	return alien_present;
}

VOID bridge_set_menu_id(v)
BYTE v;
{
	cur_menu = v;
}

BYTE bridge_get_menu_id()
{
	return cur_menu;
}

WORD lib_copy_string(dst, src, term)
BYTE *dst, *src;
BYTE term;
{
	WORD n;

	n = strlen(src);
	memmove_src2dest(src, dst, n);
	if (term)
		dst[n] = 0;
	return n;
}

VOID bridge_hide_pad()
{
	dlgeach(BRI_PAD_FIRST, BRI_PAD_STOP, DS_HIDDEN);
}

VOID bridge_show_pad()
{
	dlgeach(BRI_PAD_FIRST, BRI_PAD_STOP, DC_HIDDEN);
}

VOID bridge_station_captain()
{
	bridge_set_station_title("Captain", bridge_crew_name(POST_CAPTAIN));
	bridge_set_menu(MENU_CAPTAIN);
}

VOID bridge_station_science()
{
	bridge_set_station_title("Scientist", bridge_crew_name(POST_SCIENCE));
	bridge_set_menu(MENU_SCIENCE);
}

VOID bridge_station_navigator()
{
	bridge_set_station_title("Navigator", bridge_crew_name(POST_NAVIGATOR));
	bridge_set_menu(MENU_NAVIGATOR);
}

VOID bridge_station_engineer()
{
	bridge_set_station_title("Engineer", bridge_crew_name(POST_ENGINEER));
	bridge_set_menu(MENU_ENGINEER);
	panel_refresh = panel_kind == PANEL_STATUS;
	panel_kind = PANEL_ENGINEER;
	ship_repair_screen();
	panel_list_kind = 0;
	list_sel = -1;
	ship_repair_select_next();
	list_sel2 = -1;
}

VOID bridge_station_comm()
{
	bridge_set_station_title("Communications", bridge_crew_name(POST_COMM));
	comm_kind = MENU_CREW;
	comm_arg = POST_COMM;
	if ((BYTE) comm_bridge_link_active())
		bridge_set_menu(MENU_TALK);
	else
		bridge_set_menu(MENU_COMM);
}

VOID bridge_station_doctor()
{
	bridge_set_station_title("Doctor", bridge_crew_name(POST_DOCTOR));
	bridge_set_menu(MENU_DOCTOR);
	panel_refresh = panel_kind == PANEL_STATUS;
	panel_kind = PANEL_DOCTOR;
	ship_heal_screen();
	panel_list_kind = 1;
	list_sel = 0;
	ship_heal_select_next();
	list_sel2 = -1;
}

VOID bridge_planet_destroyed_event()
{
	WORD n;

	enc_clear_race(sys_get_planet_num());
	tw_reset_line_count();
	switch (sys_get_planet_num()) {
	case PLANET_SPHEXI:
		break;
	case PLANET_ELAN:
		tw_printf("Captain, I felt a tremor as if millions of voices ");
		tw_printf("cried out and were suddenly silenced.\n");
		break;
	case PLANET_UHLEK_BRAIN:
		tw_printf("Captain, all alien communications in the vicinity have ceased.\n");
		break;
	}
	n = 0;
	while (GSW(n * 2 + GS_OBLITERATED))
		n++;
	game_state_set_word(n * 2 + GS_OBLITERATED, (gal_y << 8) + gal_x);
	gsdata[n + GS_OBLIT_ORBIT] = planet_orbit;
	sysenter(SYS_AT_SAVED);
	tw_printf("The planet has been obliterated...\n");
	kbtime(5);
}

/*
 * bridge_land: Bridge: the Black Egg blast, going down to / leaving a planet surface, and the Captain's Launch, Land, Disembark,
 * Cargo, Log Planet and Bridge commands.
 *
 * Original: STARFLT.AGO hunk 0, C:0x8B30..0x8F44 (1044 bytes, 11 functions).  Starflight game code (nothing to port).
 * Strings are in the DATA hunk (compiled with +S); the module defines flash_shown (D:124C, initialised 0, between the strings of
 * land_draw_latlong and bridge_cmd_disembark).
 *
 *   C:08B30  bridge_black_egg_blast      after launch with the Black Egg armed: planet destroyed, or "not destroyed"  (Ghidra: bridge_black_egg_blast)
 *   C:08BC2  land_enter_surface_data     free the galaxy map, allocate the acre cache, creature db, TV inventory   (land_enter_surface_data)
 *   C:08BDA  land_leave_surface_data     the reverse                                                               (land_leave_surface_data)
 *   C:08BF2  bridge_cmd_launch           Captain: Launch (landed: "Open Viewport?", "Confirm Launch?"; in a docked pad: launch)  (bridge_cmd_launch)
 *   C:08D64  land_draw_latlong           the "Lat. Long." readout                                                  (land_draw_latlong)
 *   C:08E08  bridge_cmd_land             Captain: Land                                                             (bridge_cmd_land)
 *   C:08E62  bridge_cmd_disembark        Captain: Disembark                                                        (bridge_cmd_disembark)
 *   C:08ED4  bridge_cmd_cargo / 08EE2 bridge_cmd_log_planet / 08EEE bridge_cmd_bridge
 *
 * How the call arguments were read: arguments are pushed right to left, so the LAST push before a call is the first argument;
 * a no-argument getter (planet_get_gravity_raw, planet_get_map_seed) called between the pushes belongs to the outer call.
 */
VOID bridge_black_egg_blast()
{
	if (game_black_egg_sequence()) {
		bridge_planet_destroyed_event();
		scrcopy();
		setshow(0);
		panel_kind = PANEL_SHIP;
		sysdraw(-1, 0);
		gs_sub = BM_SYSTEM;
		bridge_draw_status_panel(0);
		systick(-1, 0);
		TPallette(TG_ALWAYS, AL_PALETTE, -1, 0);
		setshow(-1);
	} else {
		mainview_fill(in_nebula ? CLR_LTGREEN : CLR_BLACK);
		land_starfield(rand());
		tw_printf("Crystal Planet damaged, but not destroyed.\n");
	}
	artifact_set_egg_prompt(0);
	scrcopy();
}

VOID land_enter_surface_data()
{
	hyper_gm_fini();
	acresinit();
	creature_db_init();
	cargo_tv_init();
}

VOID land_leave_surface_data()
{
	cargo_tv_free();
	creature_db_fini();
	acresfini();
	hyper_gm_init();
}

VOID bridge_cmd_launch()
{
	BYTE viewport;

	if (gs_sub == BM_LANDED) {
		viewport = confirm("Open Viewport?");
		if (!confirm("Confirm Launch?")) {
			tw_printf("Launch Cancelled.\n");
			return;
		}
		pad_repeat = 0;
		DLItem(BRI_OPTIONS, DS_DISABLED);
		setmap(elevmap, planet_get_gravity_raw(), 0, 0);
		if (viewport)
			leavesurf();
		else {
			scrcopy();
			setshow(0);
			mainview_fill(in_nebula ? CLR_LTGREEN : CLR_BLACK);
			land_starfield(rand());
			scrflip();
			setshow(-1);
		}
		gs_sub = BM_ORBIT;
		land_leave_surface_data();
		abort_enable(0);
		rotstep(-1);
		abort_enable(-1);
		abtwait();
		DLItem(BRI_OPTIONS, DC_DISABLED);
		bridge_set_menu(MENU_CAPTAIN);
		tw_clear();
		tw_printf("Launch completed, Captain.\n");
		if (artifact_get_egg_prompt())
			bridge_black_egg_blast();
		abtwait();
		if (bridge_get_from_surface()) {
			scrcopy();
			bridge_ret = GM_BRIDGE;
		}
	} else {
		if (!confirm("Confirm Launch?")) {
			tw_printf("Launch Cancelled.\n");
			return;
		}
		dlgeach(BRI_CMD1, BRI_CMD5, DS_DISABLED);
		DLItem(BRI_OPTIONS, DS_DISABLED);
		dock_launch();
		DLItem(BRI_OPTIONS, DC_DISABLED);
		gs_mode = GM_BRIDGE;
		gs_sub = BM_HOME_ORBIT;
		hidecoords(0);
		bridge_set_menu(MENU_CAPTAIN);
	}
}

VOID land_draw_latlong()
{
	WORD lon, lat, lat_n, lon_w;

	bridge_set_panel_kind(PANEL_PLANET_MAP);
	panelfill(CLR_WHITE);
	drawlegend();
	drawmap();
	lat = site_lat;
	lon = site_lon;
	latlong(&lat, &lon, &lat_n, &lon_w);
	prntat(AT(29), AT_MID(12), TX_INVERSE, "Lat.   Long.");
	prntat(AT(33), AT_MID(12), TX_INVERSE, "%2d%c x %3d%c", lat,
	    lat == 0 ? ' ' : (lat_n ? 'N' : 'S'), lon,
	    lon == 0 ? ' ' : (lon_w ? 'W' : 'E'));
}

BYTE flash_shown = 0;		/* D:124C: "artifact flash message shown" (see bridge_panel) */

VOID bridge_cmd_land()
{
	WORD y, x;

	ship_get_map_pos(&y, &x);
	tv_set_pos(y, x);
	if (panel_kind != PANEL_PLANET_MAP) {
		scrcopy();
		setshow(0);
		land_draw_latlong();
		scrflip();
		setshow(-1);
	}
	flash_shown = 0;
	bridge_set_menu(MENU_LANDING);
	abtwait();
}

VOID bridge_cmd_disembark()
{
	WORD y, x;

	if (gs_sub == BM_LANDED && gs_tv_lost) {
		tw_printf("Your Ship is no longer equipped with a\n");
		tw_printf("terrain vehicle.\n");
	} else
		switch (gs_sub) {
		case BM_LANDED:
			ship_get_map_pos(&y, &x);
			tv_set_pos(y, x);
			bridge_ret = bridge_get_from_surface() ? GM_SURFACE_RETURN : GM_SURFACE;
			break;
		case BM_DOCKED:
			bridge_ret = GM_STARPORT;
			break;
		}
}

VOID bridge_cmd_cargo()
{
	want_cargo = -1;
}

VOID bridge_cmd_log_planet()
{
	planet_log_colonization();
}

VOID bridge_cmd_bridge()
{
	if (gs_sub == BM_SYSTEM) {
		if (panel_kind != PANEL_SHIP) {
			sysdraw(-1, -1);
			panel_kind = PANEL_SHIP;
		}
	} else if (panel_kind)
		bridge_draw_status_panel(-1);
	bridge_set_station_title("ISS", bridge_ship_name());
	bridge_set_menu(MENU_CREW);
}

/*
 * bridge_sci: Bridge: the sensor target, the Science officer's commands (Sensors, Analysis, Status), Navigator's Leave Orbit and
 * StarMap, and the Ship's Log mode.
 *
 * Original: STARFLT.AGO hunk 0, C:0x8F44..0x9376 (1074 bytes, 15 functions).  Starflight game code.
 *
 *   C:08F44  bridge_get_sensor_target / 08F52 bridge_set_sensor_target
 *   C:08F60  crew_sci_skill_high (science skill > 150) / 08F86 crew_sci_skill_roll (skill > rnd(200))   [skill = gsdata[POST_CREW(POST_SCIENCE) + CREW_SCIENCE]]
 *   C:08FBA  bridge_cmd_sensors / 0902A bridge_cmd_analysis / 09060 bridge_cmd_status (a switch whose cases are all empty)
 *   C:090C6  bridge_cmd_leave_orbit / 09102 bridge_cmd_starmap / 09110 bridge_show_starmap
 *   C:0914A  bridge_log_clear_panel, 09184 bridge_cmd_ships_log (bsr.b to the former: same module), 091FE bridge_log_exit,
 *            092C8 bridge_log_click, 0932E bridge_log_key
 */
BYTE bridge_get_sensor_target()
{
	return sensor_target;
}

VOID bridge_set_sensor_target(t)
BYTE t;
{
	sensor_target = t;
}

WORD crew_sci_skill_high()
{
	return gsdata[post_slot[POST_SCIENCE] + CREW_SCIENCE] > 150;
}

BYTE crew_sci_skill_roll()
{
	return gsdata[post_slot[POST_SCIENCE] + CREW_SCIENCE] > rand(200);
}

VOID bridge_cmd_sensors()
{
	WORD m;

	m = gs_sub;
	if (m != BM_ORBIT && m != BM_LANDED && m != BM_ENCOUNTER) {
		tw_printf("There's nothing to scan\n");
		scan_set_reading_valid(0);
	} else {
		scan_set_reading_valid(-1);
		if (m == BM_ORBIT || m == BM_LANDED)
			scan_planet();
		else
			scan_select_target();
		panel_kind = PANEL_SENSORS;
		bridge_set_menu(MENU_SCIENCE);
	}
}

VOID bridge_cmd_analysis()
{
	if (scan_get_reading_valid()) {
		if (gs_sub == BM_ORBIT || gs_sub == BM_LANDED)
			scan_planet_analysis();
		else
			scan_encounter_analysis();
	} else
		tw_printf("I need a current sensor reading.\n");
}

VOID bridge_cmd_status()
{
	if (panel_kind) {
		panel_refresh = -1;
		bridge_draw_status_panel(-1);
		bridge_menu_select(-1, -1, MENU_SCIENCE);
	} else
		switch (gs_sub) {
		case BM_HYPER:
		case BM_ENCOUNTER:
		case BM_COMM:
		case BM_HOME_ORBIT:
		case BM_DOCKED:
			break;
		case BM_LANDED:
			break;
		case BM_SYSTEM:
		case BM_ORBIT:
			break;
		default:
			break;
		}
}

VOID bridge_cmd_leave_orbit()
{
	switch (gs_sub) {
	case BM_ORBIT:
		tw_printf("Leaving Orbit...\n");
		break;
	case BM_HOME_ORBIT:
		break;
	}
	gs_sub = BM_SYSTEM;
	bridge_set_menu(MENU_NAVIGATOR);
	scan_set_reading_valid(0);
}

VOID bridge_cmd_starmap()
{
	want_starmap = -1;
}

VOID bridge_show_starmap()
{
	if (!hidecoordsf)
		hyper_show_map(gal_y, gal_x, -1);
	else
		tw_printf("I can't get a fix on our position.\n");
	last_mode = PREV_REDRAW;
}

VOID bridge_log_clear_panel()
{
	scrcopy();
	setshow(0);
	fillrec(AT(67), AT(20), AT(75), AT_MID(-4), CLR_BLUE);
	scrflip();
	setshow(-1);
}

VOID bridge_cmd_ships_log()
{
	log_active = -1;
	abtwait();
	bridge_log_clear_panel();
	dlgeach(BRI_CMD0, BRI_OPTIONS, DS_DISABLED);
	dlgeach(BRI_PAD_FIRST, BRI_PAD_STOP, DS_HIDDEN);
	DLItem(BRI_LOG_EXIT, DC_HIDDEN);
	DLItem(BRI_LOG_KEY, DC_HIDDEN);
	DLItem(BRI_LOG_AREA, DC_HIDDEN);
	DLItem(BRI_STATION_TXT, DS_HIDDEN);
	DLItem(BRI_CREW_TXT, DS_HIDDEN);
	padinit();
	padopen();
}

VOID bridge_log_exit()
{
	log_active = 0;
	padnop();
	ataraxia();
	scrcopy();
	setshow(0);
	fillrec(AT_MID(17), AT(20), AT_MID(25), AT(76), CLR_BLUE);
	scrflip();
	setshow(-1);
	dlgeach(BRI_CMD0, BRI_OPTIONS, DC_DISABLED);
	if (gs_sub == BM_SYSTEM || gs_sub == BM_HYPER || gs_sub == BM_ENCOUNTER)
		dlgeach(BRI_PAD_FIRST, BRI_PAD_STOP, DC_HIDDEN);
	DLItem(BRI_LOG_EXIT, DS_HIDDEN);
	DLItem(BRI_LOG_KEY, DS_HIDDEN);
	DLItem(BRI_LOG_AREA, DS_HIDDEN);
	DLItem(BRI_STATION_TXT, DC_HIDDEN);
	DLItem(BRI_CREW_TXT, DC_HIDDEN);
	bridge_set_menu(MENU_CAPTAIN);
	tw_clear();
}

VOID bridge_log_click()
{
	WORD y, x;

	moupos(&y, &x);
	unscale(AT_MID(26), AT(4), y, x, &y, &x);
	if (y >= 0 && y < 24 && x >= 0 && x < 152)
		padkey(0, y, x);
	else
		bonk();
}

WORD bridge_log_key(item, key)
WORD item, key;
{
	if (DLGet(BRI_LOG_KEY, DS_HIDDEN))
		return 0;
	if (key == K_ESC) {
		DLItem(BRI_LOG_EXIT, DM_RUN);
		return -1;
	}
	padkey(key, 0, 0);
	return -1;
}

/*
 * bridge_nav: Bridge: Navigator's shield and weapon commands, the communication menu entries, Landing menu (Select Site,
 * Descend, Abort), Cruise Control toggle and the hotkey helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x9376..0x9970 (1530 bytes, 32 functions).  Starflight game code.
 *
 *   C:09376  bridge_cmd_raise_shield / lower_shield / refresh_nav_menu / shields_drop_magnetic / refresh_nav_menu2 (identical twin)
 *   C:09478  bridge_cmd_arm_weapon / disarm_weapon / fire_weapon
 *   C:09566  comm_cmd_hail, respond (same code), distress
 *   C:095BC  land_store_site, 095DE bridge_cmd_select_site (bsr.b to the former: same module), 09670 bridge_cmd_descend, 097A6 abort
 *   C:097C0  the conversation menu entries: each stores (comm_kind, comm_arg) - 8 statement/question/posture/terminate,
 *            10 topics, 9 postures, 11 yes/no
 *   C:098E4  bridge_pad_center, 098F2 bridge_cmd_cruise_toggle, 0992A bridge_mode_is_flight, 0994A bridge_request_options
 */
VOID bridge_cmd_raise_shield()
{
	if (in_nebula) {
		tw_printf("Captain, we can't raise the shields in a nebula.\n");
		return;
	}
	if (gs_shield) {
		shields_up = 1;
		tw_printf("Shields raised.\n");
		bridge_menu_select(-1, -1, MENU_NAVIGATOR);
	} else if (gs_shield_cond)
		tw_printf("Shields destroyed.\n");
	else
		tw_printf("Ship doesn't have shields.\n");
}

VOID bridge_cmd_lower_shield()
{
	shields_up = 0;
	tw_printf("Shields lowered.\n");
	bridge_menu_select(-1, -1, MENU_NAVIGATOR);
}

VOID bridge_nav_menu_nebula_left()
{
	if (bridge_get_menu_id() == MENU_NAVIGATOR)
		bridge_menu_select(-1, -1, MENU_NAVIGATOR);
}

VOID bridge_shields_drop_magnetic()
{
	shields_up = 0;
	tw_printf("Shields have gone down due to magnetic disturbance.\n");
	if (bridge_get_menu_id() == MENU_NAVIGATOR)
		bridge_menu_select(-1, -1, MENU_NAVIGATOR);
}

VOID bridge_nav_menu_shields_down()
{
	if (bridge_get_menu_id() == MENU_NAVIGATOR)
		bridge_menu_select(-1, -1, MENU_NAVIGATOR);
}

VOID bridge_cmd_arm_weapon()
{
	if (!laser_off || !miss_off) {
		weapons_armed = 1;
		tw_printf("Weapons armed.\n");
		if (cargo_hold_amount(OBJ_ARTIFACT, ART_SHIMMERING_BALL) && gs_sub == BM_ENCOUNTER) {
			ship_set_cloak(-1);
			tw_printf("Cloaking device now active.\n");
		}
		bridge_menu_select(-1, -1, MENU_NAVIGATOR);
	} else if (gs_laser_cond || gs_missile_cond)
		tw_printf("Weapons destroyed.\n");
	else
		tw_printf("Captain, we have no weapons!\n");
}

VOID bridge_cmd_disarm_weapon()
{
	weapons_armed = 0;
	tw_printf("Weapons disarmed.\n");
	if ((BYTE) ship_get_cloak()) {
		tw_printf("Cloaking device now inactive.\n");
		ship_set_cloak(0);
	}
	bridge_menu_select(-1, -1, MENU_NAVIGATOR);
}

VOID bridge_cmd_fire_weapon()
{
	if (!cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM))
		tw_printf("You are Out of Fuel!\n");
	else
		combat_player_fire();
}

VOID comm_cmd_hail()
{
	comm_kind = MENU_COMM;
	comm_arg = CMD_HAIL;
}

VOID comm_cmd_respond()
{
	comm_kind = MENU_COMM;
	comm_arg = CMD_HAIL;
}

VOID comm_cmd_distress()
{
	if ((gs_sub == BM_ENCOUNTER || gs_sub == BM_COMM) && enc_any_alien_alive()) {
		comm_kind = MENU_COMM;
		comm_arg = CMD_DISTRESS;
	} else
		comm_distress_call();
}

VOID land_store_site(a, b)
WORD a, b;
{
	game_state_set_word(GS_SITE_LAT, a);
	game_state_set_word(GS_SITE_LON, b);
}

VOID bridge_cmd_select_site()
{
	WORD y, x;

	if (heat_level)
		tw_printf("Captain, the computer seems to be overheated; I can't select a landing site.\n");
	else {
		DLItem(BRI_CMD1, DS_DISABLED);
		DLItem(BRI_CMD2, DS_DISABLED);
		DLItem(BRI_OPTIONS, DS_DISABLED);
		Tmouse(TG_ALWAYS, AL_BLANK);
		sitechoose(&y, &x);
		land_store_site(y, x);
		ship_set_map_pos(y, x);
		DLItem(BRI_OPTIONS, DC_DISABLED);
		DLItem(BRI_CMD1, DC_DISABLED);
		DLItem(BRI_CMD2, DC_DISABLED);
	}
}

VOID bridge_cmd_descend()
{
	WORD lat, lon;

	if (heat_level)
		tw_printf("Captain, the computer seems to be overheated; we can't land.\n");
	else {
		DLItem(BRI_CMD0, DS_DISABLED);
		DLItem(BRI_CMD1, DS_DISABLED);
		DLItem(BRI_CMD2, DS_DISABLED);
		DLItem(BRI_OPTIONS, DS_DISABLED);
		dlgdraw();
		land_enter_surface_data();
		bridge_disable_cruise_btn();
		tw_clear();
		pad_repeat = 0;
		lat = site_lat;
		lon = site_lon;
		loadblock(planet_get_map_seed(), lat, lon, 0);
		if (confirm("Open Viewport?")) {
			if ((BYTE) landsurf(0))
				gs_sub = BM_LANDED;
			else {
				DLItem(BRI_OPTIONS, DC_DISABLED);
				if (over_get())
					DLItem(BRI_OPTIONS, DM_RUN);
				else
					DLItem(BRI_CMD2, DC_DISABLED);
				land_leave_surface_data();
			}
		} else {
			if ((BYTE) landsurf(-1)) {
				gs_sub = BM_LANDED;
				Tmouse(TG_ALWAYS, AL_BUSY);
			} else {
				DLItem(BRI_OPTIONS, DC_DISABLED);
				if (over_get())
					DLItem(BRI_OPTIONS, DM_RUN);
				else
					DLItem(BRI_CMD2, DC_DISABLED);
				land_leave_surface_data();
			}
		}
	}
}

VOID bridge_cmd_abort_landing()
{
	bridge_draw_status_panel(-1);
	bridge_set_menu(MENU_CAPTAIN);
}

VOID comm_cmd_statement()
{
	comm_kind = MENU_TALK;
	comm_arg = CMD_STATEMENT;
}

VOID comm_cmd_question()
{
	comm_kind = MENU_TALK;
	comm_arg = CMD_QUESTION;
}

VOID comm_cmd_posture()
{
	comm_kind = MENU_TALK;
	comm_arg = CMD_POSTURE;
}

VOID comm_cmd_terminate()
{
	comm_kind = MENU_TALK;
	comm_arg = CMD_TERMINATE;
}

VOID comm_topic_themselves()
{
	comm_kind = MENU_TOPICS;
	comm_arg = CMD_THEMSELVES;
}

VOID comm_topic_other_races()
{
	comm_kind = MENU_TOPICS;
	comm_arg = CMD_OTHER_RACES;
}

VOID comm_topic_old_empire()
{
	comm_kind = MENU_TOPICS;
	comm_arg = CMD_OLD_EMPIRE;
}

VOID comm_topic_ancients()
{
	comm_kind = MENU_TOPICS;
	comm_arg = CMD_ANCIENTS;
}

VOID comm_topic_general_info()
{
	comm_kind = MENU_TOPICS;
	comm_arg = CMD_GENERAL_INFO;
}

VOID comm_posture_friendly()
{
	comm_kind = MENU_POSTURE;
	comm_arg = CMD_FRIENDLY;
}

VOID comm_posture_hostile()
{
	comm_kind = MENU_POSTURE;
	comm_arg = CMD_HOSTILE;
}

VOID comm_posture_obsequious()
{
	comm_kind = MENU_POSTURE;
	comm_arg = CMD_OBSEQUIOUS;
}

VOID comm_answer_yes()
{
	comm_kind = MENU_YESNO;
	comm_arg = CMD_YES;
}

VOID comm_answer_no()
{
	comm_kind = MENU_YESNO;
	comm_arg = CMD_NO;
}

VOID comm_answer_terminate()
{
	comm_kind = MENU_YESNO;
	comm_arg = CMD_ANSWER_TERMINATE;
}

VOID bridge_pad_center()
{
	cruise_dir = -1;
}

VOID bridge_cmd_cruise_toggle()
{
	if (!cruise_on) {
		cruise_on = -1;
		cruise_dir = -1;
		tw_reset_line_count();
		tw_printf("Cruise Control Engaged\nUse Mouse to Select Direction\n");
	} else {
		cruise_on = 0;
		tw_printf("Cruise Control Disengaged\n");
	}
}

BYTE bridge_mode_is_flight(m)
WORD m;
{
	return (m == BM_SYSTEM || m == BM_HYPER);
}

VOID bridge_request_options()
{
	if (bridge_get_menu_id() == MENU_DOCTOR || bridge_get_menu_id() == MENU_ENGINEER)
		bridge_cmd_bridge();
	want_options = -1;
}

/*
 * bridge_stat: ship condition percentages and the STATUS side panel of the Bridge (damage %, cargo %, shield and power bars,
 * ENERGY line with the fuel warnings, DATE/DAMAGE/CARGO/ENERGY/SHIELDS/WEAP panel).
 *
 * Original: STARFLT.AGO hunk 0, C:0x9970..0x9F08 (1432 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:09970  ship_damage_percent            100 - mean condition of armor, engines, sensors, communications and the installed shield / missile / laser
 *   C:099F0  cargo_used_percent             used cargo of the hold in percent of the pod capacity
 *   C:09A18  bridge_draw_shield_bar         14-step bar of the shield energy (0 when down, in a nebula or without shields)
 *   C:09AAC  bridge_draw_armor_bar          14-step bar of armor condition and armor points
 *   C:09B24  bridge_shields_up              getter (shields_up)
 *   C:09B32  bridge_weapons_armed           getter (weapons_armed)
 *   C:09B40  bridge_draw_energy_line        ENERGY: fuel amount (%3d.%1d) or NONE; "Fuel Supply Low!/Critical!/You are Out of Fuel!" once each
 *   C:09C92  bridge_draw_status_values      the values of the STATUS panel (date, damage, cargo, energy, shields, weapons, bars)
 *   C:09E10  bridge_draw_status_panel       the STATUS panel labels; sets panel_kind = PANEL_STATUS
 *
 * The module defines fuel_low_warned / fuel_crit_warned (D:1549 / D:154A, initialised 0, between the strings of bridge_cmd_cruise_toggle
 * and those of bridge_draw_energy_line).  The date decoder (date_decode) fills three words; the print order is day.hour-month-year.
 */
extern WORD cargo_used_volume_cur();			/* C:2FE6 used cargo (inventory 0) */

WORD ship_damage_percent()
{
	WORD sum, count;

	sum = gs_hull_cond + eng_hp + gs_sensor_cond + comm_hp;
	count = 4;
	if (gs_shield) {
		sum += gs_shield_cond;
		count++;
	}
	if (gs_missile) {
		sum += gs_missile_cond;
		count++;
	}
	if (laser_class) {
		sum += gs_laser_cond;
		count++;
	}
	sum = sum / count;
	return 100 - sum;
}

WORD cargo_used_percent()
{
	cargo_select(INV_HOLD);
	return (UWORD) cargo_used_volume_cur() / (gs_pods * 5 + 5);
}

VOID bridge_draw_shield_bar()
{
	LONG t;
	WORD n;

	if (!in_nebula && bridge_shields_up() && gs_shield) {
		t = (LONG) shield_energy * 14;
		t = t / 12500;
		n = t;
		n = min(n, 14);
	} else
		n = 0;
	fillrec(AT(17), AT_MID(9), AT(31), AT_MID(11), CLR_WHITE);
	fillrec(AT(29) - n + 2, AT_MID(9), AT(31), AT_MID(11), CLR_RED);
}

VOID bridge_draw_armor_bar()
{
	WORD n;

	n = (gs_hull_cond * 2 * 14 + armor * 14) / 0x6a4;
	n = min(n, 14);
	fillrec(AT(17), AT_MID(20), AT(31), AT_MID(22), CLR_WHITE);
	fillrec(AT(29) - n + 2, AT_MID(20), AT(31), AT_MID(22), CLR_RED);
}

BYTE bridge_shields_up()
{
	return shields_up;
}

BYTE bridge_weapons_armed()
{
	return weapons_armed;
}

BYTE fuel_low_warned = 0;		/* D:1549 */
BYTE fuel_crit_warned = 0;		/* D:154A */

VOID bridge_draw_energy_line(y, x)
WORD y, x;
{
	WORD fuel2, fuel, colour, cap;

	cap = ship_get_fuel_burn();
	cargo_select(INV_HOLD);
	fuel = cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM);
	if (fuel < cap / 9)
		colour = INK(CLR_RED, CLR_WHITE);
	else
		colour = TX_INVERSE;
	if (fuel) {
		fuel_out = 0;
		prntat(y, x, colour, "%3d.%1d", fuel / 10, fuel % 10);
		fuel2 = cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM);
		if (!fuel_low_warned && fuel2 < cap * 19) {
			bonk();
			fuel_low_warned = -1;
			tw_printf("Fuel Supply Low!\n");
			tw_redraw_buffer();
		} else if (!fuel_crit_warned && fuel2 < cap * 9) {
			bonk();
			fuel_crit_warned = -1;
			tw_printf("Fuel Supply Critical!\n");
			tw_redraw_buffer();
		} else {
			if (fuel2 > cap * 19)
				fuel_low_warned = 0;
			if (fuel2 > cap * 9)
				fuel_crit_warned = 0;
		}
	} else {
		prntat(y, x, colour, "NONE ");
		if (!fuel_out) {
			tw_printf("You are Out of Fuel!\n");
			tw_redraw_buffer();
			fuel_out = -1;
		}
	}
}

VOID bridge_draw_status_values(flip)
BYTE flip;
{
	WORD year, month, day;

	if (flip) {
		scrcopy();
		setshow(0);
	}
	date_decode(-1, &year, &month, &day);
	prntat(AT(10), AT_MID(24), TX_INVERSE, "%02d.%02d-%02d-%04d", day, clock_hour, month, year);
	prntat(AT(16), AT_MID(56), TX_INVERSE, "%3d%%", ship_damage_percent());
	prntat(AT(20), AT_MID(56), TX_INVERSE, "%3d%%", cargo_used_percent());
	bridge_draw_energy_line(AT(24), AT_MID(56));
	if (gs_shield) {
		if (bridge_shields_up())
			prntat(AT(28), AT_MID(60), TX_INVERSE, "UP  ");
		else
			prntat(AT(28), AT_MID(60), TX_INVERSE, "DOWN");
	} else
		prntat(AT(28), AT_MID(60), TX_INVERSE, "NONE");
	if ((laser_class && !laser_off) || (gs_missile && !miss_off)) {
		if (bridge_weapons_armed())
			prntat(AT(32), AT_MID(48), TX_INVERSE, "ARMED  ");
		else
			prntat(AT(32), AT_MID(48), TX_INVERSE, "UNARMED");
	} else
		prntat(AT(32), AT_MID(48), TX_INVERSE, "NONE");
	bridge_draw_shield_bar();
	bridge_draw_armor_bar();
	if (flip) {
		scrflip();
		setshow(-1);
	}
}

VOID bridge_draw_status_panel(flip)
BYTE flip;
{
	if (flip) {
		scrcopy();
		setshow(0);
	}
	fillrec(AT(3), AT_MID(4), AT(37), AT_MID(76), CLR_WHITE);
	Tdraw(AT(2), AT_MID(2), TG_SCREEN, SHIP_GAUGE);
	prntat(AT(4), AT_MID(28), TX_INVERSE, "STATUS");
	prntat(AT(10), AT_MID(4), TX_INVERSE, "DATE:");
	prntat(AT(16), AT_MID(28), TX_INVERSE, "DAMAGE:");
	prntat(AT(20), AT_MID(28), TX_INVERSE, "CARGO:");
	prntat(AT(24), AT_MID(28), TX_INVERSE, "ENERGY:");
	prntat(AT(28), AT_MID(28), TX_INVERSE, "SHIELDS:");
	prntat(AT(32), AT_MID(28), TX_INVERSE, "WEAP:");
	bridge_draw_status_values(0);
	if (flip) {
		scrflip();
		setshow(-1);
	}
	panel_kind = PANEL_STATUS;
}

/*
 * bridge_panel: the side panel refresh of the Bridge, with the Crystal Cone the flashing of the Crystal Planet's control nexus, the Red Cylinder's finds on the planet map, the race
 * table and the alien tile libraries and music of an encounter, the start and end of a conversation.
 *
 * Original: STARFLT.AGO hunk 0, C:0x9F08..0xA474 (1388 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:09F08  planet_artifact_flash          planet map: with the Crystal Cone in the hold flash the Crystal Planet's control nexus (275,720) (the game's message names
 *                                           the Orb); with the Red Cylinder flash the artifacts it finds by scanning the surface items
 *   C:0A094  bridge_update_side_panel       per-tick refresh of the side panel according to mode and panel_kind
 *   C:0A15E  bridge_reload_alien_tiles      reload and draw the tile library of the current alien race (TLB group 4)
 *   C:0A1DA  bridge_load_alien_race         load the race tile library, start the music of the race (switch 0..14)
 *   C:0A386  bridge_start_comm              if a conversation is available: mode 7, load the race, hide the pad
 *   C:0A3A4  bridge_end_comm                conversation over: back to encounter mode 6
 *   C:0A40E  bridge_refresh_panel_and_menu  redraw the STATUS panel unless a special panel is up, re-select the current menu
 *
 * The module defines racetlb[] (D:164C, 15 pointers, strings follow at D:1688; the alien tile library names -- not
 * txtwin.c's racename[], the race names), between the strings of planet_artifact_flash and
 * those of bridge_load_alien_race.  flash_shown (D:124C) lives in bridge_land.
 */
VOID planet_artifact_flash()
{
	WORD kind, y, x, idx, oa, oc;
	LONG aux;

	flash_state = !flash_state;
	cargo_select(INV_HOLD);
	if (sys_get_planet_num() == PLANET_CRYSTAL && cargo_hold_amount(OBJ_ARTIFACT, ART_CRYSTAL_CONE)) {
		coordmap(NEXUS_Y, NEXUS_X, &y, &x);
		fillrec(y, x, y + 1, x + 1, flash_state ? CLR_RED : CLR_WHITE);
		if (!flash_shown) {
			tw_printf("The Crystal Orb is flashing.\n");
			flash_shown = -1;
		}
	}
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_RED_CYLINDER) && sys_get_planet_num() != PLANET_CRYSTAL) {
		for (idx = 0; idx < NBOXES; idx++) {
			artifact_table_rewind();
			for (; artifact_table_find(gal_y, gal_x, planet_orbit, idx, &kind, &aux, &y, &x);) {
				if (kind == OBJ_ARTIFACT || kind == OBJ_MESSAGE) {
					creature_box_to_xy(idx, &oc, &oa);
					coordmap(oc + y, oa + x, &y, &x);
					fillrec(y, x, y + 1, x + 1, flash_state ? CLR_RED : CLR_WHITE);
					if (!flash_shown) {
						tw_printf("The Red Cylinder is flashing.\n");
						flash_shown = -1;
					}
				}
			}
		}
	}
}

VOID bridge_update_side_panel(mode)
WORD mode;
{
	setshow(-1);
	switch (mode) {
	case BM_SYSTEM:
	case BM_ORBIT:
		switch (panel_kind) {
		case PANEL_STATUS:
			bridge_draw_status_values(-1);
			break;
		case PANEL_DOCTOR:
			ship_heal_screen();
			break;
		case PANEL_ENGINEER:
			ship_repair_screen();
			break;
		case PANEL_SHIP:
			break;
		case PANEL_PLANET_MAP:
			if (curidle())
				planet_artifact_flash();
			break;
		default:
			break;
		}
		break;
	case BM_HYPER:
	case BM_LANDED:
	case BM_ENCOUNTER:
	case BM_COMM:
	case BM_HOME_ORBIT:
	case BM_DOCKED:
		switch (panel_kind) {
		case PANEL_STATUS:
			bridge_draw_status_values(-1);
			break;
		case PANEL_DOCTOR:
			ship_heal_screen();
			break;
		case PANEL_ENGINEER:
			ship_repair_screen();
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
}

BYTE *racetlb[] = {		/* D:164C */
	"VELOXI", "SPEMIN", "THRYNN", "ELOWAN", "MECHAN", "GAZURTOI", "UHLEK", "NOMAD",
	"MYSTERIO", "ENTERPRIZE", "MINSTREL", "VPROBE", "STARPORTS", "DERELICT", "POLICE"
};

VOID bridge_reload_alien_tiles()
{
	abtwait();
	if (alien_race >= 0) {
		TLoad(alien_race == RACE_MYSTERIO - 1 || alien_race == RACE_POLICE - 1 ? 'A' : 'B', racetlb[alien_race], TG_PICTURE);
		Tdraw(AT(6), AT(4), TG_PICTURE, PIC_IMAGE);
		TPallette(TG_PICTURE, PIC_PALETTE, -1, 0);
		Tfree(TG_PICTURE);
	} else {
		scrflip();
		enc_tick();
	}
}

VOID bridge_load_alien_race()
{
	WORD race;

	race = enc_get_race() - 1;
	if (race == RACE_UHLEK - 1 || race == RACE_ENTERPRIZE - 1 || race == RACE_STARPORT - 1 || race == RACE_DERELICT - 1) {
		alien_race = -1;
		gs_walk_y = -1;
	} else if (race <= 20) {
		gs_walk_y = race;
		TLoad(race == RACE_MYSTERIO - 1 || race == RACE_POLICE - 1 ? 'A' : 'B', racetlb[race], TG_PICTURE);
		scrcopy();
		setshow(0);
		Tdraw(AT(6), AT(4), TG_PICTURE, PIC_IMAGE);
		TPallette(TG_PICTURE, PIC_PALETTE, -1, 0);
		setshow(-1);
		Tfree(TG_PICTURE);
		alien_race = race;
	}
	switch (race) {
	case RACE_VELOXI - 1:
		start_song(SONG_VELOXI);
		break;
	case RACE_SPEMIN - 1:
		start_song(SONG_SPEMIN);
		break;
	case RACE_THRYNN - 1:
		start_song(SONG_THRYNN);
		break;
	case RACE_ELOWAN - 1:
		start_song(SONG_ELOWAN);
		break;
	case RACE_MECHAN - 1:
		start_song(SONG_MECHAN);
		break;
	case RACE_GAZURTOI - 1:
		start_song(SONG_GAZURTOI);
		break;
	case RACE_UHLEK - 1:
		break;
	case RACE_NOMAD - 1:
		start_song(SONG_NOMAD);
		break;
	case RACE_MYSTERIO - 1:
		start_song(SONG_MYSTERIO);
		break;
	case RACE_ENTERPRIZE - 1:
		break;
	case RACE_MINSTREL - 1:
		start_song(SONG_MINSTREL);
		break;
	case RACE_VPROBE - 1:
		start_song(SONG_FANFARE);
		break;
	case RACE_STARPORT - 1:
		break;
	case RACE_DERELICT - 1:
		break;
	case RACE_POLICE - 1:
		start_song(SONG_POLICE);
		break;
	default:
		Error("no music for %d", race);
		break;
	}
}

VOID bridge_start_comm()
{
	if ((BYTE) comm_bridge_link_active()) {
		gs_sub = BM_COMM;
		bridge_load_alien_race();
		bridge_hide_pad();
	}
}

VOID bridge_end_comm()
{
	sndstop();
	comm_reset_state();
	if (alien_race >= 0) {
		scrcopy();
		setshow(0);
		mainview_fill(in_nebula ? CLR_LTGREEN : CLR_BLACK);
		TPallette(TG_MAP, STARS_PALETTE, -1, 0);
	}
	enc_tick();
	bridge_show_pad();
	setshow(-1);
	comm_pending = -1;
	bridge_set_menu(MENU_CREW);
	gs_sub = BM_ENCOUNTER;
}

VOID bridge_refresh_panel_and_menu(flag)
BYTE flag;
{
	if (panel_kind && panel_kind != PANEL_DOCTOR && panel_kind != PANEL_ENGINEER)
		bridge_draw_status_panel(flag);
	scrcopy();
	TPallette(TG_MAP, STARS_PALETTE, 0);
	bridge_menu_select(-1, flag, bridge_get_menu_id());
	if (flag)
		scrcopy();
	comm_kind = MENU_CREW;
}

/*
 * bridge_enc: leaving an encounter, hull heat, the per-tick handler of the Bridge modes, the result of a system-flight step, the
 * direction pad step and the cruise button helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0xA474..0xAB3E (1738 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:0A474  bridge_leave_encounter         "Leaving Encounter...": cloak off, back to hyperspace (random position) or the saved mode
 *   C:0A5B6  ship_hull_heat_damage          escalating hull heat messages in orbit around the Crystal Planet without the Crystal Orb (temperature increasing / glowing red / melting / death)
 *   C:0A640  bridge_poll_mode               per-tick handler of the current mode (switch on 0..10)
 *   C:0A804  sys_step_result                result of a system-flight step: leaving the system, docking at the starport, orbiting a planet
 *   C:0A950  bridge_disable_cruise_btn      dialog item 0x12 disabled
 *   C:0A966  bridge_enable_cruise_btn       dialog item 0x12 enabled
 *   C:0A97C  bridge_move_step               one ship step: dir = pad item BRI_PAD_FIRST..BRI_PAD_LAST, 9..16 (8 + heading); engines, fuel, mode 2/3/6 specific
 *   C:0AAC0  bridge_pad_button_cb           callback of the 8 direction pad buttons (item, y, x)
 *   C:0AB02  planet_setup_current           clear the scratch records, current star / planet pointers, generate the planet
 *
 * The module defines leave_enc (D:17B4, initialised 0, between the strings of ship_hull_heat_damage and those of the mode handler).
 */
VOID bridge_leave_encounter()
{
	tw_printf("Leaving Encounter...\n");
	if ((BYTE) ship_get_cloak()) {
		tw_printf("Cloaking device now inactive.\n");
		ship_set_cloak(0);
	}
	if (enc_hyper) {
		gal_x = rand(250);
		gal_y = rand(220);
		gs_sub = BM_HYPER;
		hyper_place_ship();
		redraw_hyper = -1;
	} else
		gs_sub = (BYTE) enc_get_saved_mode();
	if (bridge_get_menu_id() == MENU_COMM || bridge_get_menu_id() >= MENU_TALK)
		bridge_set_menu(MENU_CREW);
	if (gs_sub == BM_ORBIT) {
		if (comm_can_leave()) {
			if (cruise_on)
				DLItem(BRI_CRUISE, DM_RUN);
			bridge_set_menu(MENU_CREW);
			tw_printf("Initiating Orbital Maneuver...\n");
		} else if (gs_sub == BM_ORBIT)
			gs_sub = BM_SYSTEM;
	}
	scan_set_reading_valid(0);
	scrcopy();
	setshow(0);
	switch (gs_sub) {
	case BM_SYSTEM:
		systick(-1, 0);
		TPallette(TG_ALWAYS, AL_PALETTE, -1, 0);
		break;
	case BM_HYPER:
		hyper_step_check(-1, redraw_pass, 0);
		TPallette(TG_MAP, STARS_PALETTE, -1, 0);
		break;
	}
	setshow(-1);
	bridge_set_menu(bridge_get_menu_id());
}

VOID ship_hull_heat_damage()
{
	if (!heat_wait) {
		heat_level++;
		tw_printf("The Hull ");
		switch (heat_level) {
		case 1:
			tw_printf("temperature is increasing!\n");
			break;
		case 2:
			tw_printf("is glowing red!\n");
			break;
		case 3:
			tw_printf("is melting!\n");
			break;
		default:
			tw_printf("ahhhhh!!!!!\n");
			over_set(OVER_HULL_MELTED);
			DLItem(BRI_OPTIONS, DM_RUN);
			break;
		}
	}
	heat_wait++;
	if (heat_wait > 3)
		heat_wait = 0;
}

BYTE leave_enc = 0;			/* D:17B4 */

VOID bridge_poll_mode(mode)
WORD mode;
{
	BYTE alien;

	setshow(-1);
	dlghit();
	switch (mode) {
	case BM_SYSTEM:
		systick(redraw_sys, -1);
		break;
	case BM_ORBIT:
		rotstep(-1);
		if (sys_get_planet_num() == PLANET_CRYSTAL) {
			cargo_select(INV_HOLD);
			if (!cargo_hold_amount(OBJ_ARTIFACT, ART_CRYSTAL_ORB))
				ship_hull_heat_damage();
		}
		break;
	case BM_HYPER:
		if (enc_hyper) {
			hyper_travel_step(heading + 8);
			enc_hyper = 0;
		}
		hyper_step_check(redraw_hyper, redraw_pass, -1);
		galcoords();
		break;
	case BM_ENCOUNTER:
		alien = ship_any_component_damaged();
		if (enc_any_alien_alive())
			comm_pending = comm_poll(comm_kind, &comm_arg);
		if ((BYTE) enc_tick() && !leave_enc)
			bridge_start_comm();
		else {
			enc_end();
			enc_set_move_delay(3);
			leave_enc = 0;
			if (over_get())
				DLItem(BRI_OPTIONS, DM_RUN);
			else
				bridge_leave_encounter();
		}
		if (!alien && ship_any_component_damaged() && bridge_get_menu_id() == MENU_ENGINEER)
			bridge_menu_select(-1, -1, MENU_ENGINEER);
		break;
	case BM_STARPORT:
	case BM_LANDED:
	case BM_HOME_ORBIT:
	case BM_DOCKED:
		break;
	case BM_COMM:
		comm_pending = comm_poll(comm_kind, &comm_arg);
		if (comm_get_ended()) {
			bridge_end_comm();
			if (comm_can_leave()) {
				pad_repeat = 0;
				if (confirm("Leave Encounter?"))
					leave_enc = -1;
				scrcopy();
			}
		}
		break;
	default:
		Error("illegal mode in pollmain");
		break;
	}
	if (!enc_get_alien_present() && alien_race >= 0)
		alien_race = -1;
}

VOID sys_step_result(dir)
WORD dir;
{
	WORD res;

	res = sysmove(dir - 8);
	switch (res) {
	case 0:
		break;
	case -1:
		tw_printf("Leaving system...\n");
		tw_redraw_buffer();
		gs_sub = BM_HYPER;
		break;
	default:
		tw_reset_line_count();
		redraw_sys = -1;
		bridge_poll_mode(BM_SYSTEM);
		redraw_sys = 0;
		planet_orbit = res;
		if (gal_y == 100 && gal_x == 125 && res == 3 && comm_starport_reachable()) {
			tw_reset_line_count();
			pad_repeat = 0;
			if (confirm("Dock With Starport?")) {
				if (!gs_dock && game_time >= 1)
					gs_dock = -1;
				if (cruise_on)
					DLItem(BRI_CRUISE, DM_RUN);
				bridge_draw_status_panel(-1);
				scrcopy();
				dockanim();
				gs_sub = BM_DOCKED;
				if (bridge_get_menu_id())
					bridge_cmd_bridge();
				scrcopy();
			}
		} else {
			pad_repeat = 0;
			if (confirm("Orbit Planet?")) {
				gs_sub = BM_ORBIT;
				if (!enc_check_fixed()) {
					if (cruise_on)
						DLItem(BRI_CRUISE, DM_RUN);
					if (bridge_get_menu_id())
						bridge_cmd_bridge();
					tw_printf("Initiating Orbital Maneuver...\n");
					scrcopy();
				}
			}
		}
		break;
	}
}

VOID bridge_disable_cruise_btn()
{
	DLItem(BRI_CRUISE, DS_DISABLED);
}

VOID bridge_enable_cruise_btn()
{
	DLItem(BRI_CRUISE, DC_DISABLED);
}

VOID bridge_move_step(dir)
WORD dir;
{
	timer_event(-1);
	timer_event(0);
	if (!gs_engine || engine_off)
		return;
	if (!cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM)) {
		if (dir)
			tw_printf("You are Out of Fuel!\n");
		return;
	}
	switch (gs_sub) {
	case BM_SYSTEM:
		sys_step_result(dir);
		if (hidecoordsf)
			hidecoords(gsdata[post_slot[POST_NAVIGATOR] + CREW_NAVIGATION] / 10 <= rand(100));
		if (panel_kind == PANEL_SHIP)
			sysdraw(0, -1);
		galcoords();
		break;
	case BM_HYPER:
		if (hidecoordsf)
			hidecoords(gsdata[post_slot[POST_NAVIGATOR] + CREW_NAVIGATION] / 10 <= rand(100));
		hyper_travel_step(dir);
		galcoords();
		break;
	case BM_COMM:
		break;
	case BM_ENCOUNTER:
		enc_move_player(dir - 8);
		break;
	default:
		break;
	}
}

VOID bridge_pad_button_cb(item, y, x)
WORD item, y, x;
{
	if (cruise_on)
		cruise_dir = item;
	else {
		bridge_move_step(item);
		if (y >= 0) {
			pad_repeat = -1;
			pad_item = item;
		} else
			while (kbd_stat())
				keyget();
	}
}

VOID planet_setup_current()
{
	memmove_src2dest(curstar_rec, starrec, 12);
	curstar = (struct star *) starrec;
	curplanet = (struct planet *) planrec;
	planet_generate(cur_planet_orbit, cur_planet_num, curplanet_rec);
}

/*
 * bridge_enter: the Bridge mode switch handlers: entering system flight (2), orbit (4), landed (5), hyperspace (3), the orbit of
 * the home planet after launch (9) and the docked pad (10).  Each gets the previous mode (PREV_REDRAW back from the Options or the star map, PREV_NEW from init).
 *
 * Original: STARFLT.AGO hunk 0, C:0xAB3E..0xB0F2 (1460 bytes, 6 functions).  Starflight game code.
 *
 *   C:0AB3E  bridge_enter_system_mode    C:0AC98 bridge_enter_orbit_mode     C:0AE30 bridge_enter_landed_mode
 *   C:0AF08  bridge_enter_hyper_mode     C:0AFCE bridge_enter_homeorbit_mode C:0B04A bridge_enter_pad_mode
 *
 * The jump tables of the first switches cover the previous-mode range -2..13; bridge_enter_system_mode needs at least seven case
 * labels for the compiler to build a table, the seventh (case 12) is a guess (all unlisted values share the default body).
 */
extern VOID orbitdraw();

VOID bridge_enter_system_mode(prev)
WORD prev;
{
	BYTE h;

	hour_changed();
	mainview_fill(in_nebula ? CLR_LTGREEN : CLR_BLACK);
	switch (prev) {
	case PREV_NEW:
		dlghit();
		sysenter(SYS_AT_SAVED);
	case BM_ORBIT:
	case BM_HOME_ORBIT:
		bridge_enable_cruise_btn();
		break;
	case BM_HYPER:
		h = heading;
		h = (h + 4) % 8;
		if (!h)
			h = 8;
		sysenter(h);
		break;
	case PREV_REDRAW:
	case PREV_EMBARK:		/* a 7th label is needed for the compiler to build a jump table; its value is a guess */
	case PREV_CARGO:
	default:
		break;
	}
	systick(-1, 0);
	galcoords();
	if (prev != PREV_REDRAW && prev != PREV_CARGO) {
		tw_printf_sel(0, "Commencing system travel...\n");
		if (prev == BM_ORBIT)
			tw_printf_sel(0, "Outside Orbital Range.\n");
		scan_stellar_parameters(0);
	}
	bridge_show_pad();
	DLItem(BRI_CRUISE, DC_DISABLED);
	redraw_sys = -1;
	if (panel_kind != PANEL_DOCTOR && panel_kind != PANEL_ENGINEER) {
		sysdraw(-1, 0);
		panel_kind = PANEL_SHIP;
	}
	bridge_menu_select(-1, 0, bridge_get_menu_id());
	dlgdraw(-1);
	TPallette(TG_ALWAYS, AL_PALETTE, -1, 0);
}

VOID bridge_enter_orbit_mode(prev)
WORD prev;
{
	if (prev != PREV_REDRAW)
		ship_heat_reset();
	bridge_disable_cruise_btn();
	bridge_hide_pad();
	if (prev == BM_SYSTEM || prev == BM_ENCOUNTER)
		land_store_site(576, 576);
	ship_set_map_pos(site_lat, site_lon);
	switch (prev) {
	case BM_SYSTEM:
	case BM_ENCOUNTER:
		if (panel_kind == PANEL_SHIP)
			bridge_draw_status_panel(0);
		sys_locate_current_star();
		planet_setup_current();
		mapbuild(planet_get_map_seed());
		setmap(elevmap, planet_get_gravity_raw(), -1);
		abort_enable(0);
		rotstep(0);
		abort_enable(-1);
		abtwait();
		break;
	case PREV_NEW:
		sys_locate_current_star();
		sysenter(SYS_AT_ORBIT);
		planet_setup_current();
		mapbuild(planet_get_map_seed());
	case PREV_REDRAW:
		dlghit();
		setmap(elevmap, planet_get_gravity_raw(), -1);
		abort_enable(0);
		rotstep(0);
		abort_enable(-1);
		abtwait();
		galcoords();
		if (panel_kind == PANEL_PLANET_MAP)
			land_draw_latlong();
		else
			bridge_draw_status_panel(0);
		break;
	case PREV_EMBARK:
	case PREV_CARGO:
		break;
	case BM_LANDED:
		sysenter(SYS_AT_ORBIT);
		break;
	default:
		Error("illegal mode in switchmode");
		break;
	}
	bridge_hide_pad();
	redraw_sys = -1;
	dlgdraw(-1);
	abtwait();
	sys_set_planet_palette();
	if (prev == BM_SYSTEM || prev == BM_ENCOUNTER)
		tw_printf("...Orbit Established.\n");
}

VOID bridge_enter_landed_mode(prev)
WORD prev;
{
	bridge_disable_cruise_btn();
	bridge_hide_pad();
	if (prev != BM_ORBIT && prev != PREV_SURFACE && prev != PREV_REDRAW && prev != PREV_CARGO)
		Error("bad surf mode %d", prev);
	if (prev != PREV_CARGO) {
		land_draw_latlong();
		orbitdraw(0);
		bridge_draw_status_panel(0);
		galcoords();
		if (prev == BM_ORBIT) {
			tw_clear_nh();
			if (shields_up) {
				shields_up = 0;
				tw_printf_sel(0, "Shields lowered.\n");
			}
			if (weapons_armed) {
				weapons_armed = 0;
				tw_printf_sel(0, "Weapons disarmed.\n");
			}
			tw_printf_sel(0, "Safe landing, Captain.\n");
		}
		DLItem(BRI_CMD1, DC_DISABLED);
		DLItem(BRI_OPTIONS, DC_DISABLED);
		bridge_menu_select(-1, 0, MENU_CAPTAIN);
		dlgdraw(-1);
		sys_set_planet_palette();
	}
}

VOID bridge_enter_hyper_mode(prev)
WORD prev;
{
	hour_changed();
	switch (prev) {
	case PREV_REDRAW:
	case PREV_NEW:
		dlghit();
		bridge_draw_status_panel(0);
		galcoords();
		break;
	default:
		break;
	}
	if (prev != BM_ENCOUNTER)
		hyper_place_ship();
	redraw_hyper = -1;
	if (panel_kind != PANEL_DOCTOR && panel_kind != PANEL_ENGINEER)
		bridge_draw_status_panel(0);
	hyper_step_check(redraw_hyper, redraw_pass, 0);
	if (prev != PREV_REDRAW && prev != PREV_CARGO)
		tw_printf_sel(0, "Commencing inter-stellar travel\n");
	bridge_show_pad();
	bridge_menu_select(-1, 0, bridge_get_menu_id());
	dlgdraw(-1);
	TPallette(TG_MAP, STARS_PALETTE, -1, 0);
}

VOID bridge_enter_homeorbit_mode(prev)
WORD prev;
{
	DLItem(BRI_CRUISE, DS_DISABLED);
	bridge_hide_pad();
	heading = HEAD_S;
	if (prev == PREV_NEW)
		sysenter(SYS_AT_ORBIT);
	if (prev == PREV_NEW || prev == PREV_REDRAW) {
		dlghit();
		bridge_draw_status_panel(0);
		galcoords();
		mainview_fill(CLR_BLACK);
		land_starfield(rand());
	}
	dlgdraw(-1);
	TPallette(TG_ALWAYS, AL_PALETTE, -1, 0);
}

VOID bridge_enter_pad_mode(prev)
WORD prev;
{
	bridge_hide_pad();
	if (prev != BM_SYSTEM) {
		sysenter(SYS_AT_ORBIT);
		hyper_place_ship();
		galcoords();
		TLoad('B', "launch", TG_LAUNCH);
		doorsclosed();
		Tfree(TG_LAUNCH);
		bridge_draw_status_panel(0);
		tw_clear_nh();
		tw_reset_line_count();
		tw_printf_sel(0, "Ship computer activated.\n");
		tw_printf_sel(0, "Initiating pre-launch procedures.\n");
		tw_reset_line_count();
		tw_printf_sel(0, "Standing by to launch, Captain.\n");
	}
	dlgdraw(-1);
	TLoad('B', "launch", TG_LAUNCH);
	TPallette(TG_LAUNCH, LAUNCH_PALETTE, -1, 0);
	Tfree(TG_LAUNCH);
}

/*
 * bridge_idle: the Bridge mode dispatcher and the dialog idle callback of the Bridge.
 *
 * Original: STARFLT.AGO hunk 0, C:0xB0F2..0xB494 (930 bytes, 5 functions).  Starflight game code.  Defines tick_last (D:19B2, LONG,
 * initialised 0) between the strings of bridge_switch_mode and those of bridge_init.
 *
 *   C:0B0F2  bridge_switch_mode(mode)    run the enter handler of the new mode (previous mode in last_mode), then last_mode = mode
 *   C:0B286  bridge_tick_always          always true: sets redraw_pass
 *   C:0B290  bridge_tick_timer           true every 60 ticks (0.3 s) of the timer: sets redraw_hyper (the star blink)
 *   C:0B2B8  bridge_reset_to_home        galaxy position x 125, y 100, orbit 3
 *   C:0B2D2  bridge_idle_cb              the dialog idle callback of the Bridge (mode change, log mode, cruise, pad repeat, refresh,
 *                                        per-mode tick); returns 8 to leave the dialog (game over), else bridge_ret
 */
VOID bridge_switch_mode(mode)
WORD mode;
{
	if (!arenaflag && mode != BM_LANDED)
		Error("gm not init %d", mode);
	if (scrback()) {
		scrcopy();
		setshow(0);
	}
	tw_redraw_buffer();
	dlghit();
	switch (mode) {
	case BM_SYSTEM:
		bridge_enter_system_mode(last_mode);
		break;
	case BM_ORBIT:
		bridge_enter_orbit_mode(last_mode);
		break;
	case BM_HYPER:
		bridge_enter_hyper_mode(last_mode);
		break;
	case BM_HOME_ORBIT:
		bridge_enter_homeorbit_mode(last_mode);
		break;
	case BM_DOCKED:
		bridge_enter_pad_mode(last_mode);
		break;
	case BM_LANDED:
		bridge_enter_landed_mode(last_mode);
		break;
	case BM_COMM:
		DLItem(BRI_CRUISE, DC_DISABLED);
		dlgdraw(-1);
		if (last_mode == PREV_REDRAW) {
			bridge_draw_status_panel(0);
			bridge_reload_alien_tiles();
			galcoords();
		}
		break;
	case BM_ENCOUNTER:
		if (last_mode == PREV_REDRAW || (panel_kind != PANEL_DOCTOR && panel_kind != PANEL_ENGINEER && panel_kind)) {
			bridge_draw_status_panel(0);
			galcoords();
		}
		bridge_show_pad();
		DLItem(BRI_CRUISE, DC_DISABLED);
		if (cur_menu == MENU_NAVIGATOR && weapons_armed)
			DLItem(BRI_CMD4, DC_DISABLED);
		dlgdraw(-1);
		TPallette(TG_MAP, STARS_PALETTE, -1, 0);
		break;
	default:
		Error("Bad Brg Mode: %d to %d", last_mode, mode);
		break;
	}
	last_mode = mode;
	setshow(-1);
	scrcopy();
}

BYTE bridge_tick_always()
{
	return -1;
}

LONG tick_last = 0;			/* D:19B2 */

BYTE bridge_tick_timer()
{
	if (timrd() > tick_last + 60) {
		tick_last = timrd();
		return -1;
	}
	return 0;
}

VOID bridge_reset_to_home()
{
	gal_x = 125;
	gal_y = 100;
	planet_orbit = 3;
}

WORD bridge_idle_cb()
{
	WORD mode, x, y;

	tw_reset_line_count();
	do {
		setshow(-1);
		mode = gs_sub;
		if (mode != last_mode)
			bridge_switch_mode(mode);
		else if (log_active)
			padkey(-1, 0, 0);
		else {
			if (underway() && !(BYTE) clock_tick(mode)) {
				sys_star_flare_kills_ship();
				DLItem(BRI_OPTIONS, DM_RUN);
			}
			timer_poll(-1);
			if (cruise_on && cruise_dir != -1)
				bridge_move_step(cruise_dir);
			if (pad_repeat && (BYTE) moubutn() && !mouclik(&x, &y)) {
				x = dlghit();
				if (x >= BRI_PAD_FIRST && x <= BRI_PAD_LAST)
					pad_item = x;
				else if (x == BRI_PAD_STOP)
					pad_item = -1;
				if (pad_item >= 0)
					bridge_move_step(pad_item);
			} else
				pad_repeat = 0;
		}
		if (!log_active) {
			if (bridge_tick_always())
				redraw_pass = -1;
			if (bridge_tick_timer())
				redraw_hyper = -1;
			bridge_update_side_panel(mode);
			if (!(WORD) debt_get())
				bridge_poll_mode(mode);
			if (redraw_sys)
				redraw_sys = 0;
			if (redraw_hyper)
				redraw_hyper = 0;
			if (redraw_pass)
				redraw_pass = 0;
			if (comm_pending >= 0) {
				comm_kind = comm_pending;
				bridge_set_menu(comm_pending);
				comm_pending = -1;
			}
			if ((WORD) debt_get()) {
				bridge_reset_to_home();
				bridge_ret = GM_STARPORT;
			}
			if (over_get())
				return 8;
		}
	} while (pad_repeat && bridge_ret == GM_STAY && !want_cargo && !want_starmap && !want_options && !log_active);
	return bridge_ret;
}

/*
 * bridge_init: initialisation of the Bridge from the previous main state (BINIT_OPTIONS back from the Options; else the GM_* mode it comes from).
 *
 * Original: STARFLT.AGO hunk 0, C:0xB494..0xB7C6 (818 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:0B494  bridge_init                    set the mode (gs_sub), last_mode and side panel from the state we come from; titles; refresh flags; enter the mode
 */
VOID bridge_init(prev)
WORD prev;
{
	abort_enable(0);
	enc_hyper = 0;
	panel_refresh = (gs_sub != BM_LANDED);
	switch (prev) {
	case GM_STARPORT:
		gs_sub = BM_DOCKED;
		last_mode = PREV_NEW;
		if (gs_sub != BM_SYSTEM)
			panel_kind = PANEL_STATUS;
		else
			panel_kind = PANEL_SHIP;
		break;
	case GM_SURFACE:
	case GM_SURFACE_RETURN:
		gs_sub = BM_LANDED;
		last_mode = PREV_SURFACE;
		break;
	case GM_OPTIONS:
		last_mode = PREV_NEW;
		if (gs_sub != BM_SYSTEM)
			panel_kind = PANEL_STATUS;
		else
			panel_kind = PANEL_SHIP;
		scan_set_reading_valid(0);
		break;
	case GM_BRIDGE_EMBARK:
		last_mode = PREV_EMBARK;
		break;
	case GM_BRIDGE:
		last_mode = PREV_NEW;
		if (gs_sub != BM_SYSTEM)
			panel_kind = PANEL_STATUS;
		else
			panel_kind = PANEL_SHIP;
		break;
	case BINIT_OPTIONS:
		last_mode = PREV_REDRAW;
		break;
	case BINIT_CARGO:
		last_mode = PREV_CARGO;
		break;
	default:
		Error("Invalid initp in init bridge:%d.", prev);
		break;
	}
	redraw_pass = -1;
	redraw_hyper = -1;
	redraw_sys = -1;
	if (last_mode != PREV_REDRAW && last_mode != PREV_CARGO)
		cruise_on = 0;
	if (gs_sub != BM_LANDED) {
		arena_init("initbridge");
		hyper_gm_init();
	}
	if (prev != GM_BRIDGE_EMBARK && prev != BINIT_CARGO) {
		Tdraw(AT(0), AT(0), TG_SCREEN, SHIP_SCREEN);
		Tdraw(AT(2), AT_MID(0), TG_SCREEN, SHIP_WINDOW);
	}
	if (last_mode == PREV_NEW) {
		bridge_menu_select(-1, 0, prev == GM_SURFACE ? MENU_CAPTAIN : MENU_CREW);
		bridge_set_station_title("ISS", bridge_ship_name());
	} else {
		bridge_menu_select(-1, 0, bridge_get_menu_id());
		switch (bridge_get_menu_id()) {
		case MENU_CAPTAIN:
		case MENU_LANDING:
			bridge_set_station_title("Captain", bridge_crew_name(POST_CAPTAIN));
			break;
		case MENU_SCIENCE:
			bridge_set_station_title("Scientist", bridge_crew_name(POST_SCIENCE));
			break;
		case MENU_NAVIGATOR:
			bridge_set_station_title("Navigator", bridge_crew_name(POST_NAVIGATOR));
			break;
		case MENU_COMM:
		case MENU_TALK:
		case MENU_POSTURE:
		case MENU_TOPICS:
		case MENU_YESNO:
			bridge_set_station_title("Communications", bridge_crew_name(POST_COMM));
			break;
		case MENU_DOCTOR:
			bridge_set_station_title("Doctor", bridge_crew_name(POST_DOCTOR));
			break;
		case MENU_ENGINEER:
			bridge_set_station_title("Engineer", bridge_crew_name(POST_ENGINEER));
			break;
		default:
			bridge_set_station_title("ISS", bridge_ship_name());
			break;
		}
	}
	bridge_unused_word = 0;
	bridge_ret = GM_STAY;
	if (prev != -2 && prev != 5) {
		tw_setup(AT_MID(26), AT(4), 6, 38, 1, -1);
		tw_clear_nh();
		alien_race = -1;
		gs_walk_y = -1;
		ship_set_fuel_burn(7 - gs_engine);
		cargo_select(INV_HOLD);
		if (cargo_hold_amount(OBJ_ARTIFACT, ART_TESSERACT))
			ship_set_fuel_burn(ship_get_fuel_burn() / 2);
	}
	bridge_switch_mode(gs_sub);
	pad_repeat = 0;
	abort_enable(-1);
}

/*
 * bridge_main: the Bridge screen: builds the dialog (crew stations, direction pad, Options / Cruise / Log items) and runs it.
 * Game code, not toolkit.
 *
 * Original: STARFLT.AGO hunk 0, C:0xB7C6..0xBDCA (1540 bytes, one function).
 *
 *   C:0B7C6  bridge_main  bridge_main(prev, from_planet): the handler of main states 2/5 (Ghidra: bridge_main).  Loads the tile
 *                         libraries "stars" and "ship", builds the dialog, runs it until a request flag is set (Cargo, Options,
 *                         StarMap) or the return code D:930C changes, handles the request, repeats while the code is -2.
 *
 * Codes returned in bridge_ret (D:930C): -2 keep looping, -1 quit, 7+mode after a load; see analysis/30-game-architecture.md.
 * Strings are compiled into the data hunk (cflags +S).
 */
extern VOID bridge_set_from_surface(), bridge_init(), cargo_screen_open(), bridge_show_starmap();
extern WORD bridge_idle_cb();
extern VOID bridge_pad_center();
extern VOID bridge_pad_button_cb();
extern WORD bridge_log_key();
extern VOID bridge_log_exit();
extern VOID bridge_log_click();
extern VOID bridge_cmd_cruise_toggle();

WORD bridge_main(prev, from_planet)
WORD prev;
BYTE from_planet;
{
	BYTE cruise;
	WORD mode;

	abtwait();
	TLoad('B', "stars", TG_MAP);
	TLoad('B', "ship", TG_SCREEN);
	bridge_set_from_surface(from_planet);
	sys_set_flare_date(800 - (gal_x << 2));
	timers_init(5, 1, 720, 1000);
	do {
		setshow(0);
		dlgnew();
		dlgadd(DI_BUTTON, AT(40), AT_MID(8), "Captain", DA_IMG, IMG(TG_MAP, STARS_STATION), DA_KEY, 'c', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DS_EXIT, DA_CALL, bridge_station_captain,
		    DI_BUTTON, AT(46), AT_MID(8), "Science Officer", DA_IMG, IMG(TG_MAP, STARS_STATION), DA_KEY, 's', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DS_EXIT, DA_CALL, bridge_station_science,
		    DI_BUTTON, AT(52), AT_MID(8), "Navigator", DA_IMG, IMG(TG_MAP, STARS_STATION), DA_KEY, 'n', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DS_EXIT, DA_CALL, bridge_station_navigator,
		    DI_BUTTON, AT(58), AT_MID(8), "Engineer", DA_IMG, IMG(TG_MAP, STARS_STATION), DA_KEY, 'e', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DS_EXIT, DA_CALL, bridge_station_engineer,
		    0);
		dlgadd(DI_BUTTON, AT(64), AT_MID(8), "Communications", DA_IMG, IMG(TG_MAP, STARS_STATION), DA_KEY, 'o', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DS_EXIT, DA_CALL, bridge_station_comm,
		    DI_BUTTON, AT(70), AT_MID(8), "Doctor", DA_IMG, IMG(TG_MAP, STARS_STATION), DA_KEY, 'd', DS_ALT, DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DS_EXIT, DA_CALL, bridge_station_doctor,
		    DI_TEXT, AT_MID(17), AT(20), "ISS", DA_COLOR, INK(CLR_BLACK, CLR_BLUE),
		    DI_TEXT, AT_MID(21), AT(20), game_state_ptr(GS_SHIPNAME), DA_COLOR, INK(CLR_BLACK, CLR_BLUE),
		    DI_BUTTON, AT_MID(24), AT(4), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_CALL, bridge_request_options, DS_EXIT, DA_KEY, '#',
		    0);
		dlgadd(DI_AREA, AT(6), AT(50), 22, 26, DA_CALL, bridge_pad_button_cb, DA_KEY, K_KP9, DA_CURSOR, AL_ARROW_NE, DS_HIDDEN,
		    DI_AREA, AT(28), AT(50), 14, 26, DA_CALL, bridge_pad_button_cb, DA_KEY, K_RIGHT, DA_CURSOR, AL_ARROW_E, DS_HIDDEN,
		    DI_AREA, AT(42), AT(50), 24, 26, DA_CALL, bridge_pad_button_cb, DA_KEY, K_KP3, DA_CURSOR, AL_ARROW_SE, DS_HIDDEN,
		    0);
		dlgadd(DI_AREA, AT(42), AT(32), 24, 18, DA_CALL, bridge_pad_button_cb, DA_KEY, K_DOWN, DA_CURSOR, AL_ARROW_S, DS_HIDDEN,
		    DI_AREA, AT(42), AT(4), 24, 28, DA_CALL, bridge_pad_button_cb, DA_KEY, K_KP1, DA_CURSOR, AL_ARROW_SW, DS_HIDDEN,
		    0);
		dlgadd(DI_AREA, AT(28), AT(4), 14, 28, DA_CALL, bridge_pad_button_cb, DA_KEY, K_LEFT, DA_CURSOR, AL_ARROW_W, DS_HIDDEN,
		    DI_AREA, AT(6), AT(4), 22, 28, DA_CALL, bridge_pad_button_cb, DA_KEY, K_KP7, DA_CURSOR, AL_ARROW_NW, DS_HIDDEN,
		    DI_AREA, AT(6), AT(32), 22, 18, DA_CALL, bridge_pad_button_cb, DA_KEY, K_UP, DA_CURSOR, AL_ARROW_N, DS_HIDDEN,
		    DI_AREA, AT(28), AT(32), 14, 18, DA_CALL, bridge_pad_center, DA_KEY, K_KP5, DA_CURSOR, AL_CENTRE, DS_HIDDEN,
		    0);
		dlgadd(DI_CHECK, AT(57), AT_MID(-4), NULL, DA_IMG, IMG(TG_SCREEN, SHIP_CHECK), DA_CALL, bridge_cmd_cruise_toggle, DS_EXIT, DA_KEY, K_TAB, 0);
		if (cruise_on)
			DLItem(BRI_CRUISE, DS_ON);
		dlgadd(DI_BUTTON, AT_MID(19), AT(25), NULL, DA_IMG, IMG(TG_SCREEN, SHIP_BAR), DA_TEXT, "  Exit Log", DA_CALL, bridge_log_exit, DS_EXIT, DS_HIDDEN, DS_ALT,
		    DA_COLOR, INK(CLR_BLACK, CLR_BLUE), DA_KEY, '#', 0);
		dlgadd(DI_KEY, bridge_log_key, DS_HIDDEN, 0);
		dlgadd(DI_AREA, AT_MID(26), AT(4), AT_MID(30), AT(8), DA_CALL, bridge_log_click, DS_HIDDEN, 0);
		bridge_init(prev);
		while (bridge_ret == GM_STAY && !want_cargo && !want_starmap && !want_options)
			dlgrun(0L, bridge_idle_cb);
		dlgend();
		if (want_cargo) {
			cargo_screen_open();
			tw_init(AT_MID(26), AT(4), 6, 38, 1, -1);
			want_cargo = 0;
			prev = BINIT_CARGO;
		} else if (want_options) {
			cruise_on = 0;
			mode = gs_sub;
			if (mode == BM_LANDED || mode == BM_ENCOUNTER || mode == BM_COMM)
				cruise = 0;
			else
				cruise = -1;
			switch (menu_options(cruise)) {
			case -1:
				bridge_ret = GM_QUIT;
				break;
			case 0:
				bridge_ret = gs_mode + GM_LOADED;
				break;
			case 1:
				prev = BINIT_OPTIONS;
				break;
			default:
				Error("bad saverestore");
			}
			want_options = 0;
		} else if (want_starmap) {
			bridge_show_starmap();
			want_starmap = 0;
			prev = BINIT_OPTIONS;
		}
	} while (bridge_ret == GM_STAY);
	tw_noop();
	Tfree(TG_MAP);
	Tfree(TG_SCREEN);
	return (bridge_ret);
}

/*
 * bridge_menu: the Bridge command menus: station title, menu selection, enabling of menu items, filling the six menu buttons.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xBDCA..0xC3F0 (1574 bytes).
 *
 *   C:0BDCA  bridge_set_station_title  clear the name/title strip and set text items BRI_STATION_TXT (6, name) and BRI_CREW_TXT (7, title)  (Ghidra: bridge_set_station_title)
 *   C:0BE18  bridge_set_menu           bridge_menu_select(id, redraw both)                                    (bridge_set_menu)
 *   C:0BE32  bridge_menu_item_enable   menu->rec[idx].state = flag ? 0 : 2                                   (bridge_menu_item_enable)
 *   C:0BE5C  bridge_menu_item_pair     show item i (flag) or its alternative j (hidden)                       (bridge_menu_item_pair)
 *   C:0BEA8  bridge_menu_draw          copy the visible records into items BRI_CMD0..BRI_CMD5, blank the rest (bridge_menu_draw)
 *   C:0BFA2  bridge_menu_select        select menu 0..11 (0 crew list, 1 Captain, 2 Science, 3 Navigator, 4 Comm, 5 Doctor,
 *                                      6 Engineer, 7 Landing, 8 Statement/Question, 9 Posture, 10 Topics, 11 Yes/No), enable
 *                                      its items from ship mode and flags, redraw                              (bridge_menu_select)
 */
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

/* D:1D78 menu_comm: the communications menu */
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

	item = BRI_STATION_TXT;
	fillrec(AT_MID(17), AT(20), AT_MID(25), AT(76), CLR_BLUE);
	DLItem(item, DA_TEXT, name);
	DLItem(item + 1, DA_TEXT, title);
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
	for (i = 0, j = 0; i < n && j < BRI_CMD_COUNT; rec++, i++) {
		if (rec->mr_state >= 0) {
			DLItem(j, DA_KEY, rec->mr_key);
			DLItem(j, DA_CALL, rec->mr_call);
			DLItem(j, DA_TEXT, rec->mr_text);
			DLItem(j, rec->mr_state ? DS_DISABLED : DC_DISABLED);
			j++;
		}
	}
	while (j < BRI_CMD_COUNT) {
		DLItem(j, DS_DISABLED);
		DLItem(j, DA_KEY, 0);
		DLItem(j, DA_CALL, NULL);
		DLItem(j, DA_TEXT, NULL);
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
	case MENU_CAPTAIN:
		menu = &menu_captain;
		bridge_menu_item_pair(menu, 0, 1, gs_sub == BM_LANDED || gs_sub == BM_DOCKED);
		if (gs_sub != BM_LANDED && gs_sub != BM_ORBIT && gs_sub != BM_DOCKED)
			bridge_menu_item_enable(menu, 1, 0);
		bridge_menu_item_enable(menu, 2, gs_sub == BM_LANDED || gs_sub == BM_DOCKED);
		bridge_menu_item_enable(menu, 4, gs_sub == BM_LANDED || gs_sub == BM_ORBIT);
		break;
	case MENU_SCIENCE:
		menu = &menu_science;
		bridge_menu_item_enable(menu, 0, (gs_sub == BM_ORBIT || gs_sub == BM_ENCOUNTER || gs_sub == BM_LANDED) && !sens_off);
		bridge_menu_item_enable(menu, 1, (gs_sub == BM_ORBIT || gs_sub == BM_ENCOUNTER || gs_sub == BM_LANDED) && !sens_off);
		bridge_menu_item_enable(menu, 2, panel_kind != PANEL_STATUS);
		break;
	case MENU_NAVIGATOR:
		menu = &menu_navigator;
		bridge_menu_item_enable(menu, 0, gs_sub == BM_HOME_ORBIT || gs_sub == BM_ORBIT);
		bridge_menu_item_enable(menu, 1, gs_sub != BM_LANDED);
		if (in_nebula || !cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM)) {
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
		bridge_menu_item_enable(menu, 6, (gs_sub == BM_ENCOUNTER || gs_sub == BM_COMM) && weapons_armed);
		break;
	case MENU_COMM:
		menu = &menu_comm;
		bridge_menu_item_pair(menu, 0, 1, !((comm_alien_lines || comm_unanswered_calls) && (gs_sub == BM_ENCOUNTER || gs_sub == BM_COMM)));
		if (comm_alien_lines || comm_unanswered_calls)
			bridge_menu_item_enable(menu, 1, gs_sub == BM_ENCOUNTER || gs_sub == BM_COMM);
		else
			bridge_menu_item_enable(menu, 0, gs_sub == BM_ENCOUNTER || gs_sub == BM_COMM);
		break;
	case MENU_TALK:
		menu = &menu_talk;
		break;
	case MENU_DOCTOR:
		menu = &menu_doctor;
		bridge_menu_item_enable(menu, 3, ship_any_crew_injured());
		break;
	case MENU_ENGINEER:
		menu = &menu_engineer;
		bridge_menu_item_enable(menu, 3, ship_any_component_damaged());
		break;
	case MENU_LANDING:
		menu = &menu_landing;
		break;
	case MENU_POSTURE:
		menu = &menu_posture;
		break;
	case MENU_TOPICS:
		menu = &menu_topics;
		break;
	case MENU_YESNO:
		menu = &menu_yesno;
		break;
	case MENU_CREW:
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
