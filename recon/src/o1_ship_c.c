/*
 * o1_ship_c.c - the REPAIR panel: gauges, selection, starting a repair, the material request and the repair tick.
 *
 * Original: O01.OVL (unit O1), 0x324C..0x3A30.  Strings inline in the code (no +Q).  The two select_prev/next functions
 * reach ship_show_selection_status with a bsr.b, so this range is one file (the HEAL panel functions of the next file
 * share the small select helpers, see o1_ship_d.c).
 * Repair state: repair_target (D:5214) = component being repaired + 1 (0 none).  gs (D:A1CC) is the ship's game-state record;
 * for repair_target t the material asked for is kept in gs[0x1A64 + 2t] (element id) and gs[0x1A65 + 2t] (amount, 0.1 m^3),
 * comp_item[c] (D:5218) is the offset of one more gs byte per component that is cleared when the component is repaired.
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
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:5218 14 bytes */
WORD comp_item[] = { 0, 6752, 6757, 6756, 6753, 6754, 6755 };

/* D:5226 4 bytes */
LONG repair_next = 0;

/* D:522A 6 bytes - element ids a repair may ask for: 1 4 12 16 20 */
BYTE repair_items[] = { 1, 4, 12, 16, 20, 0 };

extern UBYTE gsdata[];			/* D:A1CC */
extern WORD comp_item[];		/* D:5218 */
extern BYTE repair_items[];		/* D:522A element ids a repair may ask for: 1 4 12 16 20 */
extern WORD repair_target;		/* D:5214 */
extern LONG repair_next;		/* D:5226 */
extern WORD engineer_off;		/* D:A41A offset of the engineer's crew record in gs */
extern LONG timrd();
extern VOID scrcopy(), setshow(), scrflip(), Tdraw(), txtfgbg(), txtpos(), txtprnt(), prntat(), fillrec(), tw_printf();
extern VOID tw_clear(), bridge_set_panel_kind(), ui_set_list_sel(), cargo_remove_volume();
extern BYTE cargo_find();
extern WORD ui_get_list_sel(), bridge_get_panel_list_kind(), cargo_hold_amount(), strlen(), rand(), max();
extern BYTE confirm();
extern BYTE *mineral_name();
extern VOID ship_print_component_status(), ship_print_crew_status();
extern BYTE ship_any_component_damaged();
extern BYTE *ship_component_name();
extern WORD ship_component_eff_offset(), ship_engineer_skill();
extern BYTE ship_repair_use_material();

VOID ship_repair_screen()
{
	WORD i, col, eff;

	if (timrd() < repair_next)
		return;
	repair_next = timrd() + 0x48;
	scrcopy();
	setshow(0);
	bridge_set_panel_kind(2);
	Tdraw(0x1f42, 0x2ee0, 1, 3);
	txtfgbg(7, 1);
	txtpos(0x1f44, 0x2ef8);
	txtprnt("REPAIR");
	txtfgbg(0, 1);
	for (i = 0; i <= 6; i++) {
		if (ui_get_list_sel() == i)
			col = -1;
		else
			col = -2;
		prntat(i * 4 + 0x1f48, 0x2f04 - strlen(ship_component_name(i)) * 4, col, "%s:", ship_component_name(i));
		eff = gsdata[ship_component_eff_offset(i)];
		if (eff == 100)
			col = 5;
		else if (i == 0 || gsdata[comp_item[i]] == 0)
			col = 4;
		else
			col = 2;
		fillrec(i * 4 + 0x1f49, 0x2f0d, i * 4 + 0x1f4b, eff * 2 / 7 + 0x2f0d, col);
	}
	txtfgbg(0, 6);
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
	return gsdata[engineer_off + 0x33];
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
	eff = gsdata[ship_component_eff_offset(comp)];
	if (eff >= 100) {
		tw_printf("%s is not damaged\n", ship_component_name(comp));
		return;
	}
	if (eff <= 0) {
		tw_printf("%s is destroyed\n", ship_component_name(comp));
		return;
	}
	if (eff < 100) {
		repair_target = comp + 1;
		item = gsdata[repair_target * 2 + 0x1a64];
		need = gsdata[repair_target * 2 + 0x1a65];
		if (item) {
			nm = mineral_name(item);
			tw_clear();
			if (cargo_hold_amount(1, item) < need) {
				tw_printf("Captain, we don't have enough %s to continue repairs.\n", nm);
				repair_target = 0;
				return;
			}
		}
		hours = (100 - eff) / (ship_engineer_skill() / 25) + 1;
		tw_printf("Beginning repairs on %s\n", ship_component_name(comp));
		tw_printf("Estimated Repair Time: %d hours\n", hours);
	}
	txtfgbg(0, 6);
}

BYTE ship_repair_use_material()
{
	WORD unused;
	WORD need;
	BYTE item;
	BYTE *nm;

	need = 0;
	item = 0;
	if (!rand(ship_engineer_skill() / 50) || gsdata[repair_target * 2 + 0x1a64]) {
		item = gsdata[repair_target * 2 + 0x1a64];
		need = gsdata[repair_target * 2 + 0x1a65];
		if (!item) {
			item = repair_items[rand(5)];
			need = rand(90) + 1;
		}
		nm = mineral_name(item);
		tw_clear();
		if (cargo_hold_amount(1, item) < need) {
			tw_printf("Captain, we don't have enough %s to continue repairs.\n", nm);
			gsdata[repair_target * 2 + 0x1a64] = item;
			gsdata[repair_target * 2 + 0x1a65] = need;
			repair_target = 0;
			return 0;
		}
		if (!confirm("Captain, can I have %d.%d m^3 of %s for repairs?", need / 10, need % 10, mineral_name(item))) {
			gsdata[repair_target * 2 + 0x1a64] = item;
			gsdata[repair_target * 2 + 0x1a65] = need;
			tw_printf("Repairs halted.\n");
			repair_target = 0;
			return 0;
		}
		cargo_find(1, item);
		cargo_remove_volume(need);
		gsdata[repair_target * 2 + 0x1a64] = 0;
		gsdata[repair_target * 2 + 0x1a65] = 0;
	}
	return -1;
}

VOID ship_repair_tick()
{
	if (!repair_target || !ship_repair_use_material())
		return;
	gsdata[ship_component_eff_offset(repair_target - 1)] =
	    max(1, ship_engineer_skill() / 25) + gsdata[ship_component_eff_offset(repair_target - 1)];
	tw_printf("Repairing %s\n", ship_component_name(repair_target - 1));
	if (gsdata[ship_component_eff_offset(repair_target - 1)] >= 100) {
		gsdata[ship_component_eff_offset(repair_target - 1)] = 100;
		if (comp_item[repair_target - 1])
			gsdata[comp_item[repair_target - 1]] = 0;
		tw_printf("%s repaired\n", ship_component_name(repair_target - 1));
		repair_target = 0;
	}
}
