/*
 * bridge_panel.c - the side panel refresh of the Bridge, the flashing of the Crystal Orb / Red Cylinder on the planet map, the race
 * table and the alien tile libraries and music of an encounter, the start and end of a conversation.
 *
 * Original: STARFLT.AGO hunk 0, C:0x9F08..0xA474 (1388 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:09F08  planet_artifact_flash          planet map: flash the Crystal Orb (planet 0x17) or a Red Cylinder found by scanning the surface items
 *   C:0A094  bridge_update_side_panel       per-tick refresh of the side panel according to mode and panel_kind
 *   C:0A15E  bridge_reload_alien_tiles      reload and draw the tile library of the current alien race (TLB group 4)
 *   C:0A1DA  bridge_load_alien_race         load the race tile library, start the music of the race (switch 0..14)
 *   C:0A386  bridge_start_comm              if a conversation is available: mode 7, load the race, hide the pad
 *   C:0A3A4  bridge_end_comm                conversation over: back to encounter mode 6
 *   C:0A40E  bridge_refresh_panel_and_menu  redraw the STATUS panel unless a special panel is up, re-select the current menu
 *
 * The module defines racetlb[] (D:164C, 15 pointers, strings follow at D:1688; the alien tile library names -- not
 * txtwin3.c's racename[], the race names), between the strings of planet_artifact_flash and
 * those of bridge_load_alien_race.  flash_shown (D:124C) lives in bridge_land.
 */
#include "sf.h"
#include "bridge.h"
#include "artifact.h"
#include "cargo.h"
#include "creature.h"
#include "enc.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"

VOID planet_artifact_flash()
{
	WORD kind, y, x, idx, oa, oc;
	LONG aux;

	flash_state = !flash_state;
	cargo_select(0);
	if (sys_get_planet_num() == 0x17 && cargo_hold_amount(2, 2)) {
		coordmap(0x113, 0x2d0, &y, &x);
		fillrec(y, x, y + 1, x + 1, flash_state ? 2 : 1);
		if (!flash_shown) {
			tw_printf("The Crystal Orb is flashing.\n");
			flash_shown = -1;
		}
	}
	if (cargo_hold_amount(2, 11) && sys_get_planet_num() != 0x17) {
		for (idx = 0; idx < 0x120; idx++) {
			artifact_table_rewind();
			for (; artifact_table_find(gal_x, gal_y, planet_orbit, idx, &kind, &aux, &y, &x);) {
				if (kind == 2 || kind == 3) {
					creature_box_to_xy(idx, &oc, &oa);
					coordmap(oc + y, oa + x, &y, &x);
					fillrec(y, x, y + 1, x + 1, flash_state ? 2 : 1);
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
	case 2:
	case 4:
		switch (panel_kind) {
		case 0:
			bridge_draw_status_values(-1);
			break;
		case 1:
			ship_heal_screen();
			break;
		case 2:
			ship_repair_screen();
			break;
		case 3:
			break;
		case 4:
			if (curidle())
				planet_artifact_flash();
			break;
		default:
			break;
		}
		break;
	case 3:
	case 5:
	case 6:
	case 7:
	case 9:
	case 10:
		switch (panel_kind) {
		case 0:
			bridge_draw_status_values(-1);
			break;
		case 1:
			ship_heal_screen();
			break;
		case 2:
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
		TLoad(alien_race == 8 || alien_race == 14 ? 'A' : 'B', racetlb[alien_race], 4);
		Tdraw(0x1f46, 0x1f44, 4, 1);
		TPallette(4, 0, -1, 0);
		Tfree(4);
	} else {
		scrflip();
		enc_tick();
	}
}

VOID bridge_load_alien_race()
{
	WORD race;

	race = enc_get_race() - 1;
	if (race == 6 || race == 9 || race == 12 || race == 13) {
		alien_race = -1;
		gs_walk_y = -1;
	} else if (race <= 20) {
		gs_walk_y = race;
		TLoad(race == 8 || race == 14 ? 'A' : 'B', racetlb[race], 4);
		scrcopy();
		setshow(0);
		Tdraw(0x1f46, 0x1f44, 4, 1);
		TPallette(4, 0, -1, 0);
		setshow(-1);
		Tfree(4);
		alien_race = race;
	}
	switch (race) {
	case 0:
		start_song(8);
		break;
	case 1:
		start_song(13);
		break;
	case 2:
		start_song(7);
		break;
	case 3:
		start_song(10);
		break;
	case 4:
		start_song(12);
		break;
	case 5:
		start_song(11);
		break;
	case 6:
		break;
	case 7:
		start_song(4);
		break;
	case 8:
		start_song(9);
		break;
	case 9:
		break;
	case 10:
		start_song(2);
		break;
	case 11:
		start_song(5);
		break;
	case 12:
		break;
	case 13:
		break;
	case 14:
		start_song(3);
		break;
	default:
		Error("no music for %d", race);
		break;
	}
}

VOID bridge_start_comm()
{
	if ((BYTE) comm_bridge_link_active()) {
		gs_sub = 7;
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
		mainview_fill(in_nebula ? 5 : 0);
		TPallette(2, 0, -1, 0);
	}
	enc_tick();
	bridge_show_pad();
	setshow(-1);
	comm_pending = -1;
	bridge_set_menu(0);
	gs_sub = 6;
}

VOID bridge_refresh_panel_and_menu(flag)
BYTE flag;
{
	if (panel_kind && panel_kind != 1 && panel_kind != 2)
		bridge_draw_status_panel(flag);
	scrcopy();
	TPallette(2, 0, 0);
	bridge_menu_select(-1, flag, bridge_get_menu_id());
	if (flag)
		scrcopy();
	comm_kind = 0;
}
