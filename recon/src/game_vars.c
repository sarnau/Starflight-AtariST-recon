/*
 * game_vars.c - small game-state variables and accessors, the terrain vehicle's cargo buffers, the crew station buttons of the
 * bridge and the planet-destroyed event.  Compiled with +S: the string constants live in the DATA hunk (D:106F..D:1190).
 *
 * Original: STARFLT.AGO hunk 0, C:0x871C..0x8B30 (1044 bytes, 36 functions).  Starflight game code.  Whether all of these
 * belong to one source file is not provable (the first function that uses a string constant is cargo_tv_init).
 *
 *   C:0871C  sys_clear_flags_1064 / C:0872C game_var_1066_is_zero / C:087CC game_set_var_1066 / C:087DA game_get_var_1066
 *   C:08742  bridge_set_byte_1313 / bridge_get_byte_1313, C:0885E enc_set/get_alien_present, C:0887A bridge_set/get_menu_id
 *   C:0875E  cargo_tv_inited / C:0876C cargo_tv_init (1000 and 200 byte buffers from the arena) / C:087B2 cargo_tv_free
 *   C:087E8  ui_set_list_sel / ui_get_list_sel / C:08802 bridge_get_panel_list_kind
 *   C:0880E  bridge_crew_name(slot)     name of the crew member of a station (state block word 0x248 + 2 * slot, + 0x22)
 *   C:08834  bridge_ship_name           the ship name (state block +0x10) or " --- "
 *   C:08896  lib_copy_string(dst, src, terminate)   memmove of strlen bytes; optionally NUL; returns the length
 *   C:088D4  bridge_hide_pad / C:088EE bridge_show_pad   dialog items 9..17 hidden / shown
 *   C:08908..08A1A  bridge_station_captain / science / navigator / engineer / comm / doctor    (station button handlers)
 *   C:08A70  bridge_planet_destroyed_event   tremor / communications-ceased message, record the destroyed planet at 0xB6C
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:1060 1 bytes - artifact flash phase toggled by planet_artifact_flash (0/1) */
BYTE flash_state = 0;

/* D:1061 1 bytes - Cargo requested from the Bridge (also w11 req_cargo) */
BYTE want_cargo = 0;

/* D:1062 1 bytes - Ship's Log mode active */
BYTE log_active = 0;

/* D:1063 1 bytes - Options requested (also w11 req_options) */
BYTE want_options = 0;

/* D:1064 1 bytes - hull heat escalation 0..4 (ship_hull_heat_damage); non-zero = "computer overheated" (Select Site / Descend refuse); w9 flag_1064 */
BYTE heat_level = 0;

/* D:1065 1 bytes - counts 0..3 between the heat messages; w9 flag_1065 */
BYTE heat_wait = 0;

/* D:1066 2 bytes - side panel 0 STATUS 1 doctor 2 engineer 3 ISS picture 4 planet map 5 sensor; also w9/w11 side_panel */
BYTE panel_kind[2] = { 0, 0 };

/* D:1068 2 bytes - comm action selected by the conversation menu entries (4 hail/distress 8 statement.. 9 posture 10 topic 11 yes/no); w9 word_1068 */
WORD comm_kind = -1;

/* D:106A 2 bytes - menu to select next in bridge_idle_cb / -1 none (set to -1 by bridge_end_comm and after use) */
WORD comm_pending = -1;

/* D:106C 2 bytes - argument of the comm action (menu item); w9 word_106c */
WORD comm_arg = -1;

/* D:106E 1 bytes - alignment */
BYTE data_106e = 0;

extern BYTE flag_1064;		/* D:1064 */
extern BYTE flag_1065;		/* D:1065 */
extern BYTE side_panel;		/* D:1066 */
extern WORD word_1068;		/* D:1068 */
extern WORD word_106c;		/* D:106C */
extern BYTE tv_inited;		/* D:106E */
extern BYTE alien_present;	/* D:9310 */
extern BYTE byte_1313;		/* D:9311 */
extern BYTE cur_menu;		/* D:931A */
extern BYTE panel_refresh;	/* D:930A */
extern WORD panel_list_kind;	/* D:92F6 */
extern WORD list_sel;		/* D:92F8 */
extern WORD list_sel2;		/* D:92FA */
extern UBYTE *tv_buf1;		/* D:9312 */
extern UBYTE *tv_buf2;		/* D:9316 */
extern UBYTE gsdata[];	/* D:A1CC */
extern UBYTE gal_x, gal_y, planet_orbit;	/* D:A730, D:A731, D:AD25 */

extern UBYTE *arena_alloc();
extern VOID arena_reset(), cargo_init_buffers(), dlgeach(), memmove_src2dest(), tw_printf(), tw_reset_line_count();
extern VOID bridge_set_station_title(), bridge_set_menu(), ship_repair_screen(), ship_repair_select_next(), ship_heal_screen(), ship_heal_select_next();
extern VOID enc_clear_race(), sysinit_o1(), game_state_set_word(), kbtime();
extern BYTE comm_fn_711c_o1();
extern WORD sys_get_word_21b2(), strlen();
extern BYTE *game_state_ptr();

VOID sys_clear_flags_1064()
{
	flag_1064 = 0;
	flag_1065 = 0;
}

BYTE game_var_1066_is_zero()
{
	return side_panel == 0;
}

VOID bridge_set_byte_1313(v)
BYTE v;
{
	byte_1313 = v;
}

BYTE bridge_get_byte_1313()
{
	return byte_1313;
}

BYTE cargo_tv_inited()
{
	return tv_inited;
}

VOID cargo_tv_init()
{
	tv_buf1 = arena_alloc(1000, "inittvinven1");
	tv_buf2 = arena_alloc(200, "initTVinven2");
	cargo_init_buffers(tv_buf1, 1000, tv_buf2, 200);
	tv_inited = -1;
}

VOID cargo_tv_free()
{
	arena_reset(tv_buf1, "finitvinven");
	tv_inited = 0;
}

VOID game_set_var_1066(v)
BYTE v;
{
	side_panel = v;
}

BYTE game_get_var_1066()
{
	return side_panel;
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
	return game_state_ptr(*(WORD *) &gsdata[slot * 2 + 0x248] + 0x22);
}

BYTE *bridge_ship_name()
{
	BYTE *p;

	p = game_state_ptr(0x10);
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
	dlgeach(9, 0x11, 0x11);
}

VOID bridge_show_pad()
{
	dlgeach(9, 0x11, 0x19);
}

VOID bridge_station_captain()
{
	bridge_set_station_title("Captain", bridge_crew_name(0));
	bridge_set_menu(1);
}

VOID bridge_station_science()
{
	bridge_set_station_title("Scientist", bridge_crew_name(1));
	bridge_set_menu(2);
}

VOID bridge_station_navigator()
{
	bridge_set_station_title("Navigator", bridge_crew_name(2));
	bridge_set_menu(3);
}

VOID bridge_station_engineer()
{
	bridge_set_station_title("Engineer", bridge_crew_name(3));
	bridge_set_menu(6);
	panel_refresh = side_panel == 0;
	side_panel = 2;
	ship_repair_screen();
	panel_list_kind = 0;
	list_sel = -1;
	ship_repair_select_next();
	list_sel2 = -1;
}

VOID bridge_station_comm()
{
	bridge_set_station_title("Communications", bridge_crew_name(4));
	word_1068 = 0;
	word_106c = 4;
	if (comm_fn_711c_o1())
		bridge_set_menu(8);
	else
		bridge_set_menu(4);
}

VOID bridge_station_doctor()
{
	bridge_set_station_title("Doctor", bridge_crew_name(5));
	bridge_set_menu(5);
	panel_refresh = side_panel == 0;
	side_panel = 1;
	ship_heal_screen();
	panel_list_kind = 1;
	list_sel = 0;
	ship_heal_select_next();
	list_sel2 = -1;
}

VOID bridge_planet_destroyed_event()
{
	WORD n;

	enc_clear_race(sys_get_word_21b2());
	tw_reset_line_count();
	switch (sys_get_word_21b2()) {
	case 0x27:
		break;
	case 0x25:
		tw_printf("Captain, I felt a tremor as if millions of voices ");
		tw_printf("cried out and were suddenly silenced.\n");
		break;
	case 0x28:
		tw_printf("Captain, all alien communications in the vicinity have ceased.\n");
		break;
	}
	n = 0;
	while (*(WORD *) &gsdata[n * 2 + 0xb6c])
		n++;
	game_state_set_word(n * 2 + 0xb6c, (gal_x << 8) + gal_y);
	gsdata[n + 0xb72] = planet_orbit;
	sysinit_o1(0xb);
	tw_printf("The planet has been obliterated...\n");
	kbtime(5);
}
