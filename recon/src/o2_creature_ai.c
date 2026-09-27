/*
 * o2_creature_ai.c - the vehicle (TV) hunts creatures: shot resolution and the AI tick of the neighbourhood.
 *
 * Original: O02.OVL code, O2:0xA688..0xA886 (510 bytes, two functions).  Data names and record layouts follow worker w19
 * (creature.h, notes/w19_data.csv): tvc/tvr the TV position, curacre / curobj / cursp / crr / crc the creature being handled,
 * nbacre1..3 / nbval1..3 the neighbouring acres and their validity.
 *
 *   O2:0A688  tv_resolve_shot_at_target   for the creatures at the shot's acre load their species and apply the weapon effects
 *                                                                         (Ghidra: tv_resolve_shot_at_target)
 *   O2:0A752  creature_ai_tick_neighbourhood  run the AI of the creatures in the acres around the vehicle (rand(4) != 0: 75 % each);
 *                                              -1 when no neighbouring acre is left, else 0    (creature_ai_tick_neighbourhood)
 */
#include "sf.h"
#include "creature.h"

extern WORD shotr, shotc;		/* D:A150 A152 */
extern WORD tvc, tvr;			/* D:A154 A156 */
extern WORD crr, crc;			/* D:A158 A15A */
extern WORD curacre;			/* D:A15C */
extern struct acreobj *curobj;		/* D:A15E */
extern struct species *cursp;		/* D:A162 */
extern WORD nbacre1, nbacre2, nbacre3;	/* D:A168 A16A A16C */
extern WORD nbval1, nbval2, nbval3;	/* D:A16E A170 A172 */

extern VOID tv_get_pos();
extern WORD creature_box_from_xy();
extern VOID creature_box_to_xy();
extern struct acreobj *creature_box_first(), *creature_record_next();
extern BYTE creature_box_more();
extern struct species *creature_species_ptr();
extern BYTE creature_at_target(), creature_has_hp(), creature_in_active_range();
extern VOID creature_apply_weapon_effects(), creature_ai_update();
extern WORD rand();

VOID tv_resolve_shot_at_target()
{
	struct acreobj *p;
	WORD ro;
	WORD co;
	WORD acre;

	tv_get_pos(&tvc, &tvr);
	if ((BYTE) creature_box_from_xy(shotc, shotr, &acre)) {
		creature_box_to_xy(acre, &co, &ro);
		for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
			if (p->ao_type == 6) {
				curobj = p;
				cursp = creature_species_ptr(curobj->ao_kind);
				crr = curobj->ao_x + ro;
				crc = curobj->ao_y + co;
				if (creature_at_target() && creature_has_hp())
					creature_apply_weapon_effects();
			}
		}
	}
}

WORD creature_ai_tick_neighbourhood()
{
	register struct acreobj *p;
	WORD ro;
	WORD co;

	tv_get_pos(&tvc, &tvr);
	if (nbval1 > 0 || nbval2 > 0 || nbval3 > 0) {
		if (curacre >= 0 && curacre <= 0x120) {
			creature_box_to_xy(curacre, &co, &ro);
			for (p = creature_box_first(curacre); creature_box_more(p); p = creature_record_next(p)) {
				if (p->ao_type == 6) {
					curobj = p;
					cursp = creature_species_ptr(curobj->ao_kind);
					crr = curobj->ao_x + ro;
					crc = curobj->ao_y + co;
					if (creature_in_active_range() && creature_has_hp() && rand(4))
						creature_ai_update();
				}
			}
		}
		if (curacre == nbacre1)
			nbval1--;
		if (curacre == nbacre2)
			nbval2--;
		if (curacre == nbacre3)
			nbval3--;
		if (nbval1 > 0)
			curacre = nbacre1;
		else if (nbval2 > 0)
			curacre = nbacre2;
		else if (nbval3 > 0)
			curacre = nbacre3;
		return 0;
	}
	return -1;
}
