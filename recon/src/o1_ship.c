/*
 * o1_ship.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_ship_a, o1_ship_b, o1_ship_c, o1_ship_d.
 */
#include "sf.h"
#include "bridge.h"
#include "gs.h"
#include "txt.h"
#include "comm.h"
#include "enc.h"
#include "cargo.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

/*
 * o1_ship_a: ship status queries: damaged crew / components, component names and where their efficiency lives.
 *
 * Original: O01.OVL (unit O1), 0x2CE4..0x2E7E.  Strings inline in the code (no +Q).
 * The saved game gs (D:A1CC, gs.h): gs.post_slot holds the crew record offset of each post (the vitality at
 * CREW_VITALITY from it); the seven ship components keep their condition (0..COND_FULL) at the offsets of
 * ship_component_eff_offset.
 *
 *   O1:2CE4  ship_repair_heal_reset       clear the repair / heal targets (repair_target D:5214, heal_target D:5216)
 *                                         and the selection
 *   O1:2CFC  ship_any_crew_injured        true if any of the six crew has 0 < health < VITALITY_FULL
 *   O1:2D52  ship_any_component_damaged   true if any of the seven components has 0 < efficiency < 100
 *   O1:2D9A  ship_component_name          index 0..6 -> "Hull" "Engine" "Sensor" "Comm" "Shield" "Missile" "Laser"
 *   O1:2E30  ship_component_eff_offset    component -> offset of its efficiency byte in the game-state record
 */
/* D:5214 2 bytes */
WORD repair_target = 0;

/* D:5216 2 bytes */
WORD heal_target = 0;


VOID ship_repair_heal_reset()
{
	repair_target = 0;
	heal_target = 0;
	ui_set_list_sel(0);
}

BYTE ship_any_crew_injured()
{
	WORD i;

	for (i = GS_POSTS; i <= GS_POSTS + 2 * POST_DOCTOR; i += 2) {
		if (GSB(GSW(i) + CREW_VITALITY) < VITALITY_FULL && GSB(GSW(i) + CREW_VITALITY) > 0)
			return -1;
	}
	return 0;
}

BYTE ship_any_component_damaged()
{
	WORD i;

	for (i = 0; i <= COMP_LASER; i++) {
		if (GSB(ship_component_eff_offset(i)) < COND_FULL && GSB(ship_component_eff_offset(i)) > 0)
			return -1;
	}
	return 0;
}

BYTE *ship_component_name(n)
WORD n;
{
	switch (n) {
	case COMP_HULL:
		return "Hull";
	case COMP_ENGINE:
		return "Engine";
	case COMP_SENSOR:
		return "Sensor";
	case COMP_COMM:
		return "Comm";
	case COMP_SHIELD:
		return "Shield";
	case COMP_MISSILE:
		return "Missile";
	case COMP_LASER:
		return "Laser";
	}
}

WORD ship_component_eff_offset(n)
WORD n;
{
	switch (n) {
	case COMP_HULL:
		return GS_HULL_COND;
	case COMP_ENGINE:
		return GS_ENGINE_COND;
	case COMP_SENSOR:
		return GS_SENSOR_COND;
	case COMP_COMM:
		return GS_COMM_COND;
	case COMP_SHIELD:
		return GS_SHIELD_COND;
	case COMP_MISSILE:
		return GS_MISSILE_COND;
	case COMP_LASER:
		return GS_LASER_COND;
	}
}

/*
 * o1_ship_b: the component and crew status lines of the REPAIR / HEAL panels.
 *
 * Original: O01.OVL (unit O1), 0x2E7E..0x324C.  Strings inline in the code (no +Q).
 * gs (D:A1CC) is the saved game (gs.h).  The efficiency of component c is GSB(ship_component_eff_offset(c)); the "class"
 * bytes of engine, shield, missile, laser are gs.engine_class, shield_class, missile_class, laser_class.  gs.engine_off ..
 * gs.sens_off (D:BC2C..BC31) mark a component as switched off.
 *
 *   O1:2E7E  ship_print_component_status  name; armor class / points or class; efficiency; "Current Functionality: ..."
 *   O1:312C  ship_print_crew_status       name is injured / not injured / dead, vitality, durability
 */
/* ship_print_component_status: the state of a component */
#define CS_OPERATIVE	1
#define CS_INOPERATIVE	0		/* switched off by damage (gs.engine_off ..) */
#define CS_DESTROYED	(-1)		/* its condition is 0 */
#define CS_NONE		(-2)		/* not fitted (class 0) */

VOID ship_print_component_status(comp)
WORD comp;
{
	BYTE res;

	res = CS_OPERATIVE;
	tw_clear();
	tw_printf("%s\n", ship_component_name(comp));
	switch (comp) {
	case COMP_HULL:
		tw_printf("Armor Class: %d\n", gs.armor_class);
		tw_printf("Armor Points: %d\n", gs.armor);
		break;
	case COMP_ENGINE:
		tw_printf("Class: %d\n", gs.engine_class);
		if (gs.engine_off)
			res = CS_INOPERATIVE;
		if (gs.engine_cond <= 0)
			res = CS_DESTROYED;
		break;
	case COMP_SENSOR:
		if (gs.sens_off)
			res = CS_INOPERATIVE;
		if (gs.sensor_cond <= 0)
			res = CS_DESTROYED;
		break;
	case COMP_COMM:
		if (gs.comm_off)
			res = CS_INOPERATIVE;
		if (gs.comm_cond <= 0)
			res = CS_DESTROYED;
		break;
	case COMP_SHIELD:
		tw_printf("Class: %d\n", gs.shield_class);
		if (gs.shield_off)
			res = CS_INOPERATIVE;
		if (gs.shield_cond <= 0)
			res = CS_DESTROYED;
		if (gs.shield_class == 0)
			res = CS_NONE;
		break;
	case COMP_MISSILE:
		tw_printf("Class: %d\n", gs.missile_class);
		if (gs.miss_off)
			res = CS_INOPERATIVE;
		if (gs.missile_cond <= 0)
			res = CS_DESTROYED;
		if (gs.missile_class == 0)
			res = CS_NONE;
		break;
	case COMP_LASER:
		tw_printf("Class: %d\n", gs.laser_class);
		if (gs.laser_off)
			res = CS_INOPERATIVE;
		if (gs.laser_cond <= 0)
			res = CS_DESTROYED;
		if (gs.laser_class == 0)
			res = CS_NONE;
		break;
	}
	if (res != CS_NONE)
		tw_printf("Efficiency: %3d%\n", GSB(ship_component_eff_offset(comp)));
	switch (res) {
	case CS_OPERATIVE:
		tw_printf("Current Functionality: Operative\n");
		break;
	case CS_INOPERATIVE:
		tw_printf("Current Functionality: INOPERATIVE\n");
		break;
	case CS_DESTROYED:
		tw_printf("Current Functionality: DESTROYED\n");
		break;
	}
}

VOID ship_print_crew_status(who)
WORD who;
{
	WORD health;

	tw_clear();
	health = GSB(POST_CREW(who) + CREW_VITALITY);
	tw_printf("%s ", game_state_ptr(POST_CREW(who) + CREW_NAME));
	if (health < VITALITY_FULL && health > 0)
		tw_printf("is injured, ");
	if (health == VITALITY_FULL)
		tw_printf("is not injured, ");
	if (health <= 0)
		tw_printf("is dead, ");
	tw_printf("has a vitality of %3d, ", health);
#if SF_FIX_DOCTOR_DURABILITY
	/* sf.h: the race of the officer at post who */
	tw_printf("and a durability of %2d\n", crew_race_stat(GSB(POST_CREW(who) + CREW_RACE), RSTAT_DURABILITY));
#else
	/* who is a post, but who * CR_SIZE is the record of roster entry who (and post 0 gives race 0): the original's slip */
	tw_printf("and a durability of %2d\n", crew_race_stat(who * CR_SIZE, RSTAT_DURABILITY));
#endif
}

/*
 * o1_ship_c: the REPAIR panel: gauges, selection, starting a repair, the material request and the repair tick.
 *
 * Original: O01.OVL (unit O1), 0x324C..0x3A30.  Strings inline in the code (no +Q).  The two select_prev/next functions
 * reach ship_show_selection_status with a bsr.b, so this range is one file (the HEAL panel functions of the next file
 * share the small select helpers, see o1_ship.c).  Repair state: repair_target (D:5214) = component being repaired + 1
 * (0 none).  gs (D:A1CC) is the ship's game-state record; for repair_target t the material asked for is kept in
 * GSB(GS_REPAIR + 2t) (element id) and GSB(GS_REPAIR + 2t + 1) (amount, 0.1 m^3), comp_offflag[c] (D:5218) is the gs
 * offset of the component's "switched off" byte (engine_off ..  sensor_off), cleared when it is repaired; the repair
 * screen shows a switched-off component in colour 2.
 *
 *   O1:324C  ship_repair_screen        the REPAIR panel: seven gauges, redrawn at most every 0x48 ticks
 *   O1:33E4  ship_show_selection_status   status of the selected component (panel 0) or crew member
 *   O1:3410  ship_repair_select_prev / 343A ship_repair_select_next   (wrap 0..6)
 *   O1:3464  ship_heal_select_prev / 3492 ship_heal_select_next       (wrap 1..6)
 *   O1:34C0  ship_engineer_skill       the engineer's engineering skill byte
 *   O1:34DC  ship_repair_begin         start repairing the selected component; estimate the time
 *   O1:36EA  ship_repair_use_material  ask for / take the material of a repair step
 *   O1:3914  ship_repair_tick          raise the efficiency; "Repairing %s" / "%s repaired"
 */
/* D:5218 14 bytes */
WORD comp_offflag[] = { 0, GS_DISABLED + 0, GS_DISABLED + 5, GS_DISABLED + 4, GS_DISABLED + 1, GS_DISABLED + 2, GS_DISABLED + 3 };	/* engine, sensors, comms, shield, missile, laser */

/* D:5226 4 bytes */
LONG repair_next = 0;

/* D:522A 6 bytes - element ids a repair may ask for: 1 4 12 16 20 */
BYTE repair_items[] = { MIN_ALUMINUM, MIN_COBALT, MIN_MOLYBDENUM, MIN_PROMETHIUM, MIN_TITANIUM, 0 };	/* the manual's repair minerals */

VOID ship_repair_screen()
{
	WORD i, col, eff;

	if (timrd() < repair_next)
		return;
	repair_next = timrd() + TICKS_SECOND;
	scrcopy();
	setshow(0);
	bridge_set_panel_kind(PANEL_ENGINEER);
	Tdraw(AT(2), AT_MID(0), TG_SCREEN, SHIP_WINDOW);
	txtfgbg(CLR_DKBLUE, CLR_WHITE);
	txtpos(AT(4), AT_MID(24));
	txtprnt("REPAIR");
	txtfgbg(CLR_BLACK, CLR_WHITE);
	for (i = 0; i <= COMP_LASER; i++) {
		if (ui_get_list_sel() == i)
			col = TX_NORMAL;
		else
			col = TX_INVERSE;
		prntat(i * 4 + AT(8), AT_MID(36) - strlen(ship_component_name(i)) * 4, col, "%s:", ship_component_name(i));
		eff = GSB(ship_component_eff_offset(i));
		if (eff == COND_FULL)
			col = CLR_LTGREEN;
		else if (i == COMP_HULL || GSB(comp_offflag[i]) == 0)
			col = CLR_YELLOW;
		else
			col = CLR_RED;
		fillrec(i * 4 + AT(9), AT_MID(45), i * 4 + AT(11), eff * 2 / 7 + AT_MID(45), col);
	}
	txtfgbg(CLR_BLACK, CLR_BLUE);
	scrflip();
	setshow(-1);
}

VOID ship_show_selection_status()
{
	if (bridge_get_panel_list_kind() == 0)
		ship_print_component_status(ui_get_list_sel());
	else
		ship_print_crew_status(ui_get_list_sel() - 1);
}

VOID ship_repair_select_prev()
{
	ui_set_list_sel(ui_get_list_sel() - 1);
	if (ui_get_list_sel() < 0)
		ui_set_list_sel(6);
	ship_show_selection_status();
}

VOID ship_repair_select_next()
{
	ui_set_list_sel(ui_get_list_sel() + 1);
	if (ui_get_list_sel() > 6)
		ui_set_list_sel(0);
	ship_show_selection_status();
}

VOID ship_heal_select_prev()
{
	ui_set_list_sel(ui_get_list_sel() - 1);
	if (ui_get_list_sel() < 1)
		ui_set_list_sel(6);
	ship_show_selection_status();
}

VOID ship_heal_select_next()
{
	ui_set_list_sel(ui_get_list_sel() + 1);
	if (ui_get_list_sel() > 6)
		ui_set_list_sel(1);
	ship_show_selection_status();
}

WORD ship_engineer_skill()
{
	return POST_SKILL(POST_ENGINEER, CREW_ENGINEERING);
}

VOID ship_repair_begin()
{
	WORD comp, eff, hours, need;
	BYTE item;
	BYTE *nm;

	need = 0;
	item = 0;
	if (!ship_any_component_damaged()) {
		tw_clear();
		tw_printf("No components damaged\n");
		return;
	}
	tw_clear();
	comp = ui_get_list_sel();
	eff = GSB(ship_component_eff_offset(comp));
	if (eff >= COND_FULL) {
		tw_printf("%s is not damaged\n", ship_component_name(comp));
		return;
	}
	if (eff <= 0) {
		tw_printf("%s is destroyed\n", ship_component_name(comp));
		return;
	}
	if (eff < COND_FULL) {
		repair_target = comp + 1;
		item = GSB(repair_target * 2 + GS_REPAIR);
		need = GSB(repair_target * 2 + (GS_REPAIR + 1));
		if (item) {
			nm = mineral_name(item);
			tw_clear();
			if (cargo_hold_amount(OBJ_MINERAL, item) < need) {
				tw_printf("Captain, we don't have enough %s to continue repairs.\n", nm);
				repair_target = 0;
				return;
			}
		}
#if SF_FIX_REPAIR_TIME
		hours = (COND_FULL - eff) / max(1, ship_engineer_skill() / 25) + 1;	/* sf.h: as the progress step guards it */
#else
		hours = (COND_FULL - eff) / (ship_engineer_skill() / 25) + 1;
#endif
		tw_printf("Beginning repairs on %s\n", ship_component_name(comp));
		tw_printf("Estimated Repair Time: %d hours\n", hours);
	}
	txtfgbg(CLR_BLACK, CLR_BLUE);
}

BYTE ship_repair_use_material()
{
	WORD unused;	/* never used: keeps the stack frame the original allocates */
	WORD need;
	BYTE item;
	BYTE *nm;

	need = 0;
	item = 0;
	if (!rand(ship_engineer_skill() / 50) || GSB(repair_target * 2 + GS_REPAIR)) {
		item = GSB(repair_target * 2 + GS_REPAIR);
		need = GSB(repair_target * 2 + (GS_REPAIR + 1));
		if (!item) {
			item = repair_items[rand(NITEMS(repair_items) - 1)];
			need = rand(90) + 1;
		}
		nm = mineral_name(item);
		tw_clear();
		if (cargo_hold_amount(OBJ_MINERAL, item) < need) {
			tw_printf("Captain, we don't have enough %s to continue repairs.\n", nm);
			GSB(repair_target * 2 + GS_REPAIR) = item;
			GSB(repair_target * 2 + (GS_REPAIR + 1)) = need;
			repair_target = 0;
			return 0;
		}
		if (!confirm("Captain, can I have %d.%d m^3 of %s for repairs?", need / 10, need % 10, mineral_name(item))) {
			GSB(repair_target * 2 + GS_REPAIR) = item;
			GSB(repair_target * 2 + (GS_REPAIR + 1)) = need;
			tw_printf("Repairs halted.\n");
			repair_target = 0;
			return 0;
		}
		cargo_find(OBJ_MINERAL, item);
		cargo_remove_volume(need);
		GSB(repair_target * 2 + GS_REPAIR) = 0;
		GSB(repair_target * 2 + (GS_REPAIR + 1)) = 0;
	}
	return -1;
}

VOID ship_repair_tick()
{
	if (!repair_target || !ship_repair_use_material())
		return;
	GSB(ship_component_eff_offset(repair_target - 1)) =
	    max(1, ship_engineer_skill() / 25) + GSB(ship_component_eff_offset(repair_target - 1));
	tw_printf("Repairing %s\n", ship_component_name(repair_target - 1));
	if (GSB(ship_component_eff_offset(repair_target - 1)) >= COND_FULL) {
		GSB(ship_component_eff_offset(repair_target - 1)) = COND_FULL;
		if (comp_offflag[repair_target - 1])
			GSB(comp_offflag[repair_target - 1]) = 0;
		tw_printf("%s repaired\n", ship_component_name(repair_target - 1));
		repair_target = 0;
	}
}

/*
 * o1_ship_d: the HEAL panel: crew health bars, starting a treatment, the healing tick.
 *
 * Original: O01.OVL (unit O1), 0x3A30..0x3FE4.  Strings inline in the code (no +Q).
 * POST_CREW(n) is the crew record offset of the officer at post n (the name at + CREW_NAME, the vitality at
 * + CREW_VITALITY); heal_target (D:5216) is the post being treated + 1 (0 none), so the code reads its record as
 * GSW(heal_target * 2 + (GS_POSTS - 2)): POST_CREW(heal_target - 1) would compile differently.  The doctor's skill is
 * at + CREW_MEDICINE.
 *
 *   O1:3A30  ship_heal_screen   the HEAL panel: six health bars, redrawn at most every 0x48 ticks
 *   O1:3C4C  ship_heal_begin    start treating the selected crew member
 *   O1:3DBE  ship_heal_tick     heal the target and, at half rate, every other injured crew member (each record once),
 *                               by the doctor's skill
 */
/* D:5230 4 bytes */
LONG heal_next = 0;

VOID ship_heal_screen()
{
	WORD i, col, k, eff;
	BYTE *name;
	BYTE buf[10];

	if (timrd() < heal_next)
		return;
	heal_next = timrd() + TICKS_SECOND;
	scrcopy();
	setshow(0);
	Tdraw(AT(2), AT_MID(0), TG_SCREEN, SHIP_WINDOW);
	txtfgbg(CLR_DKBLUE, CLR_WHITE);
	txtpos(AT(6), AT_MID(24));
	txtprnt("HEAL");
	txtfgbg(CLR_BLACK, CLR_WHITE);
	for (i = 0; i <= POST_DOCTOR; i++) {
		if (GSB(POST_CREW(i) + CREW_VITALITY)) {
			if (ui_get_list_sel() - 1 == i)
				col = TX_NORMAL;
			else
				col = TX_INVERSE;
			name = game_state_ptr(POST_CREW(i) + CREW_NAME);
			if (strlen(name) <= (WORD) sizeof(buf) - 1)
				prntat(i * 4 + AT(12), AT_MID(40) - strlen(name) * 4, col, "%s:", name);
			else {
				for (k = 0; k < (WORD) sizeof(buf) - 1; k++)
					buf[k] = name[k];
				buf[(WORD) sizeof(buf) - 1] = 0;
				prntat(i * 4 + AT(12), AT_MID(4), col, "%s:", buf);
			}
			eff = GSB(POST_CREW(i) + CREW_VITALITY);
			if (eff == VITALITY_FULL)
				col = CLR_LTGREEN;
			else if (eff >= 50)
				col = CLR_YELLOW;
			else
				col = CLR_RED;
			fillrec(i * 4 + AT(13), AT_MID(45), i * 4 + AT(15), eff * 2 / 7 + AT_MID(45), col);
		}
	}
	txtfgbg(CLR_BLACK, CLR_BLUE);
	scrflip();
	setshow(-1);
}

VOID ship_heal_begin()
{
	WORD who, health;
	BYTE *name;

	if (!ship_any_crew_injured()) {
		tw_clear();
		tw_printf("No crew members injured\n");
		return;
	}
	tw_clear();
	who = ui_get_list_sel() - 1;
	health = GSB(POST_CREW(who) + CREW_VITALITY);
	name = game_state_ptr(POST_CREW(who) + CREW_NAME);
	if (health >= VITALITY_FULL) {
		tw_printf("%s is not injured\n", name);
		return;
	}
	if (health <= 0) {
		tw_printf("%s is dead\n", name);
		return;
	}
	if (GSW(heal_target * 2 + (GS_POSTS - 2)) == POST_CREW(who))
		tw_printf("Already treating %s. \n", name);
	else if (health < VITALITY_FULL) {
		tw_printf("Beginning treatment of %s\n", name);
		heal_target = who + 1;
	}
	txtfgbg(CLR_BLACK, CLR_BLUE);
}

VOID ship_heal_tick()
{
	WORD off, amt, i, j;
	BYTE *name;

	amt = POST_SKILL(POST_DOCTOR, CREW_MEDICINE);
	amt = (amt + 25) * 2 / 50;
	if (heal_target) {
		off = GSW(heal_target * 2 + (GS_POSTS - 2)) + CREW_VITALITY;
		name = game_state_ptr(GSW(heal_target * 2 + (GS_POSTS - 2)) + CREW_NAME);
		if (GSB(off)) {
			GSB(off) = GSB(off) + amt;
			tw_printf("Healing %s\n", name);
			if (GSB(off) >= VITALITY_FULL) {
				GSB(off) = VITALITY_FULL;
				tw_printf("%s is healed\n", name);
				heal_target = 0;
			}
		}
	}
	amt = (amt + 1) / 2;
	for (i = 0; i <= POST_DOCTOR; i++) {
		if (heal_target - 1 == i)
			continue;
		for (j = 0; j < i && POST_CREW_AT(i + i) != POST_CREW_AT(j + j); j++)
			;
		if (j < i)
			continue;
		off = POST_CREW(i) + CREW_VITALITY;
		if (GSB(off) > 0 && GSB(off) < VITALITY_FULL) {
			GSB(off) = GSB(off) + amt;
			if (GSB(off) >= VITALITY_FULL) {
				GSB(off) = VITALITY_FULL;
				name = game_state_ptr(POST_CREW(i) + CREW_NAME);
				tw_printf("%s is healed\n", name);
			}
		}
	}
}
