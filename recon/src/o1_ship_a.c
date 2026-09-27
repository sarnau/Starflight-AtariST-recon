/*
 * o1_ship_a.c - ship status queries: damaged crew / components, component names and where their efficiency lives.
 *
 * Original: O01.OVL (unit O1), 0x2CE4..0x2E7E.  Strings inline in the code (no +Q).
 * D:A1CC is the game-state record of the ship: a table of six words at +0x248 holds the offsets of the crew records
 * (health byte at record +0x36); the seven ship components keep their efficiency (0..100) at the offsets of
 * ship_component_eff_offset.
 *
 *   O1:2CE4  ship_repair_heal_reset       clear the repair / heal targets (D:5214, D:5216) and the selection
 *   O1:2CFC  ship_any_crew_injured        true if any of the six crew has 0 < health < 100
 *   O1:2D52  ship_any_component_damaged   true if any of the seven components has 0 < efficiency < 100
 *   O1:2D9A  ship_component_name          index 0..6 -> "Hull" "Engine" "Sensor" "Comm" "Shield" "Missile" "Laser"
 *   O1:2E30  ship_component_eff_offset    component -> offset of its efficiency byte in the game-state record
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:5214 2 bytes */
WORD repair_target = 0;

/* D:5216 2 bytes */
WORD heal_target = 0;

extern UBYTE gsdata[];			/* D:A1CC ship game-state record */
extern WORD repair_target;		/* D:5214 */
extern WORD heal_target;		/* D:5216 */
extern VOID ui_set_list_sel();
extern WORD ship_component_eff_offset();

VOID ship_repair_heal_reset()
{
	repair_target = 0;
	heal_target = 0;
	ui_set_list_sel(0);
}

BYTE ship_any_crew_injured()
{
	WORD i;

	for (i = 0x248; i <= 0x252; i += 2) {
		if (gsdata[*(WORD *) (gsdata + i) + 0x36] < 100 && gsdata[*(WORD *) (gsdata + i) + 0x36] > 0)
			return -1;
	}
	return 0;
}

BYTE ship_any_component_damaged()
{
	WORD i;

	for (i = 0; i <= 6; i++) {
		if (gsdata[ship_component_eff_offset(i)] < 100 && gsdata[ship_component_eff_offset(i)] > 0)
			return -1;
	}
	return 0;
}

BYTE *ship_component_name(n)
WORD n;
{
	switch (n) {
	case 0:
		return "Hull";
	case 1:
		return "Engine";
	case 2:
		return "Sensor";
	case 3:
		return "Comm";
	case 4:
		return "Shield";
	case 5:
		return "Missile";
	case 6:
		return "Laser";
	}
}

WORD ship_component_eff_offset(n)
WORD n;
{
	switch (n) {
	case 0:
		return 9;
	case 1:
		return 5;
	case 2:
		return 0x56a;
	case 3:
		return 0xf;
	case 4:
		return 7;
	case 5:
		return 0xb;
	case 6:
		return 0xd;
	}
}
