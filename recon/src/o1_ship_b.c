/*
 * o1_ship_b.c - the component and crew status lines of the REPAIR / HEAL panels.
 *
 * Original: O01.OVL (unit O1), 0x2E7E..0x324C.  Strings inline in the code (no +Q).
 * gs = D:A1CC, the ship's game-state record (see o1_ship_a.c).  The component bytes are addressed as gs[n] here: the
 * efficiency of component c is gs[ship_component_eff_offset(c)]; gs[4], gs[6], gs[0xA], gs[0xC] are the "class" bytes of
 * engine, shield, missile, laser.  The bytes D:BC2C..BC31 (engine_off, shield_off, missile_off, laser_off, comm_off, sensor_off) mark a component as switched off.
 *
 *   O1:2E7E  ship_print_component_status  name; armor class / points or class; efficiency; "Current Functionality: ..."
 *   O1:312C  ship_print_crew_status       name is injured / not injured / dead, vitality, durability
 */
#include "sf.h"

extern UBYTE gsdata[];			/* D:A1CC */
extern WORD armor;		/* D:A732 */
extern BYTE engine_off;			/* D:BC2C */
extern BYTE shield_off;			/* D:BC2D */
extern BYTE miss_off;			/* D:BC2E */
extern BYTE laser_off;			/* D:BC2F */
extern BYTE comm_off;			/* D:BC30 */
extern BYTE sens_off;			/* D:BC31 */
extern UBYTE gs_sensor_cond;		/* D:A736 */
extern VOID game_01cac(), msg_printf();
extern BYTE *ship_component_name(), *game_06d08();
extern WORD ship_component_eff_offset(), game_026a8();

VOID ship_print_component_status(comp)
WORD comp;
{
	BYTE res;

	res = 1;
	game_01cac();
	msg_printf("%s\n", ship_component_name(comp));
	switch (comp) {
	case 0:
		msg_printf("Armor Class: %d\n", gsdata[8]);
		msg_printf("Armor Points: %d\n", armor);
		break;
	case 1:
		msg_printf("Class: %d\n", gsdata[4]);
		if (engine_off)
			res = 0;
		if (gsdata[5] <= 0)
			res = -1;
		break;
	case 2:
		if (sens_off)
			res = 0;
		if (gs_sensor_cond <= 0)
			res = -1;
		break;
	case 3:
		if (comm_off)
			res = 0;
		if (gsdata[0xf] <= 0)
			res = -1;
		break;
	case 4:
		msg_printf("Class: %d\n", gsdata[6]);
		if (shield_off)
			res = 0;
		if (gsdata[7] <= 0)
			res = -1;
		if (gsdata[6] == 0)
			res = -2;
		break;
	case 5:
		msg_printf("Class: %d\n", gsdata[0xa]);
		if (miss_off)
			res = 0;
		if (gsdata[0xb] <= 0)
			res = -1;
		if (gsdata[0xa] == 0)
			res = -2;
		break;
	case 6:
		msg_printf("Class: %d\n", gsdata[0xc]);
		if (laser_off)
			res = 0;
		if (gsdata[0xd] <= 0)
			res = -1;
		if (gsdata[0xc] == 0)
			res = -2;
		break;
	}
	if (res != -2)
		msg_printf("Efficiency: %3d%\n", gsdata[ship_component_eff_offset(comp)]);
	switch (res) {
	case 1:
		msg_printf("Current Functionality: Operative\n");
		break;
	case 0:
		msg_printf("Current Functionality: INOPERATIVE\n");
		break;
	case -1:
		msg_printf("Current Functionality: DESTROYED\n");
		break;
	}
}

VOID ship_print_crew_status(who)
WORD who;
{
	WORD health;

	game_01cac();
	health = gsdata[*(WORD *) &gsdata[who * 2 + 0x248] + 0x36];
	msg_printf("%s ", game_06d08(*(WORD *) &gsdata[who * 2 + 0x248] + 0x22));
	if (health < 100 && health > 0)
		msg_printf("is injured, ");
	if (health == 100)
		msg_printf("is not injured, ");
	if (health <= 0)
		msg_printf("is dead, ");
	msg_printf("has a vitality of %3d, ", health);
	msg_printf("and a durability of %2d\n", game_026a8(who * 22, 7));
}
