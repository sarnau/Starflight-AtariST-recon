/*
 * o2_creature_ai.c - the vehicle (TV) hunts creatures: shot resolution and the AI tick of the neighbourhood.
 *
 * Original: O02.OVL code, O2:0xA688..0xA886 (510 bytes, two functions).  Data names:
 * tvr/tvc the TV position, cur_box (an object-database box) / curobj / cursp / crc / crr the creature being handled,
 * nbbox1..3 / nbtodo1..3 the neighbouring boxes and their validity.
 *
 *   O2:0A688  tv_resolve_shot_at_target   for the creatures in the shot's box load their species and apply the weapon effects
 *                                                                         (Ghidra: tv_resolve_shot_at_target)
 *   O2:0A752  creature_ai_tick_neighbourhood  run the AI of the creatures in the boxes around the vehicle (rand(4) != 0: 75 % each);
 *                                              -1 when no neighbouring box is left, else 0    (creature_ai_tick_neighbourhood)
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "tv.h"

VOID tv_resolve_shot_at_target()
{
	struct acreobj *p;
	WORD co;
	WORD ro;
	WORD box;

	tv_get_pos(&tvr, &tvc);
	if ((BYTE) creature_box_from_xy(shotr, shotc, &box)) {
		creature_box_to_xy(box, &ro, &co);
		for (p = creature_box_first(box); creature_box_more(p); p = creature_record_next(p)) {
			if (p->ao_type == OBJ_CREATURE) {
				curobj = p;
				cursp = creature_species_ptr(curobj->ao_kind);
				crc = curobj->ao_x + co;
				crr = curobj->ao_y + ro;
				if (creature_near_shot() && creature_has_hp())
					creature_apply_weapon_effects();
			}
		}
	}
}

WORD creature_ai_tick_neighbourhood()
{
	register struct acreobj *p;
	WORD co;
	WORD ro;

	tv_get_pos(&tvr, &tvc);
	if (nbtodo1 > 0 || nbtodo2 > 0 || nbtodo3 > 0) {
		if (cur_box >= 0 && cur_box <= NBOXES) {	/* one too many, never reached (bugs.md) */
			creature_box_to_xy(cur_box, &ro, &co);
			for (p = creature_box_first(cur_box); creature_box_more(p); p = creature_record_next(p)) {
				if (p->ao_type == OBJ_CREATURE) {
					curobj = p;
					cursp = creature_species_ptr(curobj->ao_kind);
					crc = curobj->ao_x + co;
					crr = curobj->ao_y + ro;
					if (creature_in_active_range() && creature_has_hp() && rand(4))
						creature_ai_update();
				}
			}
		}
		if (cur_box == nbbox1)
			nbtodo1--;
		if (cur_box == nbbox2)
			nbtodo2--;
		if (cur_box == nbbox3)
			nbtodo3--;
		if (nbtodo1 > 0)
			cur_box = nbbox1;
		else if (nbtodo2 > 0)
			cur_box = nbbox2;
		else if (nbtodo3 > 0)
			cur_box = nbbox3;
		return 0;
	}
	return -1;
}
