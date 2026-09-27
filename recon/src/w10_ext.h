/*
 * w10_ext.h - externals shared by the w10 modules (the Bridge: command handlers, status panel, mode switching; C:0x8B30..0xB7C6):
 * functions of other modules, a4 stubs, overlay entries (ov1_XXXXX = entry at O01.OVL+0xXXXXX) and the global variables.
 * Data offsets are data-hunk offsets (D:xxxx = 0x7FFE + a4 displacement).  Return types are what the callers show (tst.b / tst.w /
 * move.l after the call).  Functions still called by their stub names (game_XXXXX = C:0xXXXXX, unclassified) are documented in
 * recon/notes/w10.md.  Other workers' names for the same globals are given in recon/notes/w10_data.csv.
 */
#ifndef W10_EXT_H
#define W10_EXT_H
#include "sf.h"

/* ---------------------------------------------------------------- toolkit */
extern VOID tw_printf();			/* C:1EBC message strip, printf style */
extern VOID DLItem(), dlgeach(), dlgdraw(), Tmouse(), TPallette(), TLoad(), Tfree(), Tdraw();
extern WORD DLGet(), dlghit();
extern VOID scrcopy(), scrflip(), setshow(), fillrec(), abtwait(), bonk();
extern BYTE scrback();
extern VOID moupos(), unscale();
extern BYTE moubutn(), mouclik(), kbd_stat();
extern WORD keyget(), rand(), min();
extern VOID prntat(), Error(), start_song(), sndstop(), memmove_src2dest();
extern LONG timrd();

/* ---------------------------------------------------------------- resident game code of other modules */
extern BYTE confirm();				/* C:196A "Open Viewport?" style yes/no question (game_0196a) */
extern BYTE bridge_get_byte_1313(), bridge_get_menu_id(), enc_get_alien_present(), artifact_get_egg_prompt();
extern BYTE *bridge_ship_name(), *bridge_crew_name();
extern VOID bridge_planet_destroyed_event(), bridge_set_menu(), bridge_menu_select(), bridge_set_station_title();
extern VOID bridge_hide_pad(), bridge_show_pad();
extern WORD planet_get_gravity_raw();			/* C:76DE planet_get_gravity_raw: no arguments, word +2 of the current planet */
extern WORD planet_get_word6();			/* C:794C: no arguments, word +6 of the current planet */
extern WORD cargo_hold_amount();			/* C:33B4 (inventory, item) count */
extern WORD sys_get_word_21b2(), artifact_table_find(), stamp_get();
extern BYTE over_get(), underway(), clock_tick(), curidle();
extern VOID panelfill(), hidecoords(), galcoords(), abort_enable(), timer_event(), timer_poll(), date_decode(), hour_changed();
extern VOID arena_init(), mainview_fill(), tw_setup(), tw_redraw_buffer(), tw_clear(), tw_clear_nh(), tw_printf_sel(), tw_reset_line_count();
extern VOID cargo_select(), artifact_set_egg_prompt(), game_state_set_word(), artifact_table_rewind(), tv_get_pos2(), tv_set_pos2(), tv_set_pos(), sys_star_flare_kills_ship();
extern VOID sys_set_star_palette(), creature_box_to_xy(), drawmap(), drawlegend(), coordmap(), sitechoose(), loadblock(), latlong();
extern VOID over_set(), game_set_var_1066();
extern VOID land_enter_surface_data(), land_leave_surface_data(), creature_db_init(), creature_db_fini();
extern VOID cargo_tv_init(), cargo_tv_free(), sys_clear_flags_1064(), sys_locate_current_star(), mapbuild(), planet_generate();
extern VOID bridge_disable_cruise_btn(), bridge_enable_cruise_btn(), bridge_cmd_bridge(), bridge_draw_status_panel();
extern VOID bridge_draw_status_values(), bridge_reload_alien_tiles(), bridge_start_comm(), bridge_end_comm(), bridge_load_alien_race();
extern VOID bridge_enter_system_mode(), bridge_enter_orbit_mode(), bridge_enter_hyper_mode(), bridge_enter_homeorbit_mode();
extern VOID bridge_enter_pad_mode(), bridge_enter_landed_mode(), bridge_switch_mode(), bridge_update_side_panel();
extern VOID bridge_poll_mode(), bridge_reset_to_home(), bridge_move_step(), bridge_leave_encounter(), ship_hull_heat_damage();
extern VOID land_store_site(), land_draw_latlong(), planet_artifact_flash(), planet_setup_current();
extern BYTE bridge_shields_up(), bridge_weapons_armed(), bridge_tick_always(), bridge_tick_timer();

/* ---------------------------------------------------------------- overlay 1 entries */
extern BYTE scan_get_reading_valid(), game_black_egg_sequence(), enc_get_saved_mode(), ship_any_component_damaged(), ship_get_cloak(), enc_any_alien_alive(), enc_tick(), comm_get_ended(), comm_fn_711c_o1();
extern BYTE comm_fn_766c_o1(), comm_can_leave(), enc_check_fixed(), landsurf();
extern WORD ship_get_fuel_burn(), enc_get_race(), comm_poll(), sysmove();
extern VOID scan_set_reading_valid(), scan_stellar_parameters(), scan_planet_analysis(), scan_encounter_analysis(), scan_planet(), scan_select_target(), ship_set_fuel_burn(), planet_log_colonization(), enc_end();
extern VOID enc_set_move_delay(), ship_repair_screen(), ship_heal_screen(), hyper_gm_init(), hyper_gm_fini(), ship_set_cloak(), combat_player_fire(), enc_move_player(), comm_distress_call();
extern VOID comm_reset_state(), hyper_show_map(), hyper_view_origin(), hyper_step_check(), hyper_travel_step(), land_starfield(), rotstep(), setmap(), leavesurf();
extern VOID acresinit(), acresfini(), dockanim(), dock_launch(), padinit(), padnop(), padopen(), padkey(), ataraxia();
extern VOID sysinit_o1(), sysdraw(), systick();

/* ---------------------------------------------------------------- globals: Bridge state */
extern BYTE flash_state;		/* D:1060 artifact flash phase */
extern BYTE flash_shown;		/* D:124C "is flashing" message shown (defined in bridge_land) */
extern BYTE want_cargo;			/* D:1061 Cargo requested */
extern BYTE log_active;			/* D:1062 ship's log mode */
extern BYTE want_options;		/* D:1063 Options requested */
extern BYTE heat_level;			/* D:1064 hull heat escalation 0..4; non-zero = "computer overheated" */
extern BYTE heat_wait;			/* D:1065 counts 0..3 between heat messages */
extern BYTE panel_kind;			/* D:1066 side panel: 0 STATUS 1 doctor 2 engineer 3 ISS picture 4 planet map 5 sensor */
extern WORD comm_kind;			/* D:1068 comm action (menu 4, 8, 9, 10, 11) */
extern WORD comm_pending;		/* D:106A menu to select next, -1 none */
extern WORD comm_arg;			/* D:106C comm action argument */
extern BYTE gm_inited;			/* D:5234 */
extern BYTE want_starmap;		/* D:92FC StarMap requested */
extern WORD last_mode;			/* D:92FE last processed Bridge mode (-2 first pass) */
extern BYTE refresh1302, refresh1303, refresh1304;	/* D:9300 D:9301 D:9302 per-pass refresh flags */
extern BYTE pad_repeat;			/* D:9303 direction pad auto-repeat */
extern WORD pad_item;			/* D:9304 repeating pad item */
extern BYTE cruise_on;			/* D:9306 cruise control */
extern WORD cruise_dir;			/* D:9308 cruise direction item (-1 stop) */
extern BYTE panel_refresh;		/* D:930A */
extern WORD bridge_ret;			/* D:930C Bridge return code / main state (-2 loop) */
extern WORD alien_race;			/* D:930E race of the loaded alien tile library, -1 none */
extern BYTE cur_menu;			/* D:931A current command menu id */
extern BYTE sensor_target;		/* D:931B */
extern BYTE fuel_out;			/* D:931C "out of fuel" reported */
extern BYTE enc_hyper;			/* D:BEAE encounter started from hyperspace */
extern BYTE *racename[];		/* D:164C race name table = TLB file names (defined in bridge_panel) */
extern BYTE elevmap[];			/* D:BEB2 planet elevation map 48x24 */

/* ---------------------------------------------------------------- globals: ship and galaxy */
extern UBYTE gsdata[];			/* D:A1CC the saved-game block (GS) */
extern BYTE gs_mode;			/* D:A1CC GS+0 main mode / resume target */
extern UBYTE gs_sub;			/* D:A1CD GS+1 Bridge mode 2..10 */
extern BYTE gs_walk_x;			/* D:A1CE GS+2 (starport walker x; the Bridge stores the encounter race here) */
extern UBYTE gs_engine, gs_engine_cond;		/* D:A1D0 D:A1D1 */
extern UBYTE gs_shield, gs_shield_cond;		/* D:A1D2 D:A1D3 */
extern UBYTE gs_armor_cond;			/* D:A1D5 (armor class is D:A1D4) */
extern UBYTE gs_missile, gs_missile_cond;	/* D:A1D6 D:A1D7 */
extern UBYTE gs_laser, gs_laser_cond;		/* D:A1D8 D:A1D9 */
extern UBYTE gs_pods, gs_comm_cond;		/* D:A1DA D:A1DB */
extern WORD gs_post[];			/* D:A414 crew record offset per post (GS+0x248) */
extern BYTE gs_tv_lost;			/* D:A469 GS+0x29D terrain vehicle lost flag */
extern WORD gs_date;			/* D:A46A GS+0x29E game date in days */
extern WORD gs_armor_pts;		/* D:A732 GS+0x566 */
extern WORD gs_shield_energy;		/* D:A734 GS+0x568 */
extern UBYTE gs_sensor_cond;		/* D:A736 GS+0x56A */
extern UBYTE gal_x, gal_y;		/* D:A730 D:A731 galaxy position (home 100, 125) */
extern UBYTE clock_hour;		/* D:AD23 */
extern UBYTE heading;			/* D:AD24 ship heading 1..8 */
extern UBYTE planet_orbit;		/* D:AD25 orbit of the current planet (home 3) */
extern BYTE weapons_armed;		/* D:AD20 */
extern BYTE shields_up;			/* D:AD21 */
extern BYTE in_nebula;			/* D:AD36 */
extern BYTE gs_dock;			/* D:AD37 */
extern BYTE engine_off;			/* D:BC2C */
extern BYTE weapon_a, weapon_b;		/* D:BC2E D:BC2F */
extern BYTE hidecoordsf;			/* D:BC40 */
extern WORD site_lon, site_lat;		/* D:BC26 D:BC28 landing site */
extern WORD gm_flag_beb0;		/* D:BEB0 */
extern BYTE starrec[], planrec[], scratch12[], planseed[];	/* D:A17E D:A18A D:A1C0 D:A1B4 */
extern BYTE *curstar, *curplanet;	/* D:A1A8 D:A1AC */
extern WORD planseed_y, planseed_x;	/* D:A1B0 D:A1B2 */
#endif
