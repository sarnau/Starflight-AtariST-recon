/*
 * o1_ship_e.c - mouse selection on the HEAL and REPAIR panels.
 *
 * Original: O01.OVL (unit O1), 0x3FE4..0x43B6.  Strings inline in the code (no +Q).  Each function repeats the name list
 * (crew names cut to nine characters / component names), reads the mouse position, turns it into a line number and moves
 * the highlight (colour -1 selected, -2 normal) until a click is pending (mouflag).
 *
 *   O1:3FE4  ship_heal_click_select    "Select Crew Member."
 *   O1:4210  ship_repair_click_select  "Select Ship Component."
 */
#include "sf.h"

extern UBYTE gsdata[];			/* D:A1CC */
extern VOID tw_printf(), prntat(), moupos(), unscale(), Tmouse(), ui_set_list_sel();
extern WORD ui_get_list_sel(), strlen(), min();
extern BYTE mouflag();
extern BYTE *game_state_ptr(), *ship_component_name();
extern VOID ship_print_crew_status(), ship_print_component_status();

VOID ship_heal_click_select()
{
	BYTE i, j, nw, sel;
	BYTE *name;
	BYTE names[6][10];
	BYTE lens[6];
	WORD my, mx;

	tw_printf("Select Crew Member.\n");
	sel = ui_get_list_sel() - 1;
	for (i = 0; i <= 5; i++) {
		name = game_state_ptr(*(WORD *) &gsdata[i * 2 + 0x248] + 0x22);
		lens[i] = min(9, strlen(name));
		for (j = 0; j < lens[i]; j++)
			names[i][j] = name[j];
		names[i][j] = 0;
	}
	do {
		moupos(&my, &mx);
		unscale(0x1f42, 0x2ee4, my, mx, &my, &mx);
		nw = (my - 10) / 4;
		if (nw != sel && nw >= 0 && nw <= 5) {
			prntat(nw * 4 + 0x1f4c, 0x2f08 - lens[nw] * 4, -1, "%s:", names[nw]);
			prntat(sel * 4 + 0x1f4c, 0x2f08 - lens[sel] * 4, -2, "%s:", names[sel]);
			sel = nw;
			ui_set_list_sel(sel + 1);
			ship_print_crew_status(sel);
		}
	} while (!mouflag());
}

VOID ship_repair_click_select()
{
	BYTE i, nw, sel;
	BYTE lens[7];
	WORD my, mx;

	tw_printf("Select Ship Component.\n");
	sel = ui_get_list_sel();
	for (i = 0; i <= 6; i++)
		lens[i] = strlen(ship_component_name(i));
	do {
		moupos(&my, &mx);
		unscale(0x1f42, 0x2ee4, my, mx, &my, &mx);
		nw = (my - 6) / 4;
		if (nw >= 0 && nw <= 6 && mx >= 0) {
			Tmouse(0, 1);
			if (nw != sel) {
				prntat(nw * 4 + 0x1f48, 0x2f04 - lens[nw] * 4, -1, "%s:", ship_component_name(nw));
				prntat(sel * 4 + 0x1f48, 0x2f04 - lens[sel] * 4, -2, "%s:", ship_component_name(sel));
				sel = nw;
				ui_set_list_sel(sel);
				ship_print_component_status(sel);
			}
		} else
			Tmouse(0, 2);
	} while (!mouflag());
}
