/*
 * o2_creature_ai.c - the vehicle (TV) hunts creatures: shot resolution and the AI tick of the neighbourhood.
 *
 * Original: O02.OVL code, O2:0xA688..0xA886 (510 bytes, two functions).  Data names:
 * tvr/tvc the TV position, curacre / curobj / cursp / crc / crr the creature being handled,
 * nbacre1..3 / nbtodo1..3 the neighbouring acres and their validity.
 *
 *   O2:0A688  tv_resolve_shot_at_target   for the creatures at the shot's acre load their species and apply the weapon effects
 *                                                                         (Ghidra: tv_resolve_shot_at_target)
 *   O2:0A752  creature_ai_tick_neighbourhood  run the AI of the creatures in the acres around the vehicle (rand(4) != 0: 75 % each);
 *                                              -1 when no neighbouring acre is left, else 0    (creature_ai_tick_neighbourhood)
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "tv.h"

extern BYTE creature_near_shot(), creature_in_active_range();
extern VOID creature_apply_weapon_effects(), creature_ai_update();

VOID tv_resolve_shot_at_target()
{
	struct acreobj *p;
	WORD co;
	WORD ro;
	WORD acre;

	tv_get_pos(&tvr, &tvc);
	if ((BYTE) creature_box_from_xy(shotr, shotc, &acre)) {
		creature_box_to_xy(acre, &ro, &co);
		for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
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
		if (curacre >= 0 && curacre <= 0x120) {
			creature_box_to_xy(curacre, &ro, &co);
			for (p = creature_box_first(curacre); creature_box_more(p); p = creature_record_next(p)) {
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
		if (curacre == nbacre1)
			nbtodo1--;
		if (curacre == nbacre2)
			nbtodo2--;
		if (curacre == nbacre3)
			nbtodo3--;
		if (nbtodo1 > 0)
			curacre = nbacre1;
		else if (nbtodo2 > 0)
			curacre = nbacre2;
		else if (nbtodo3 > 0)
			curacre = nbacre3;
		return 0;
	}
	return -1;
}
