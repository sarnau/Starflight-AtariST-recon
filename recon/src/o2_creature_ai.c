/*
 * o2_creature_ai.c - the vehicle (TV) hunts creatures: shot resolution and the AI tick of the neighbourhood.
 *
 * Original: O02.OVL code, O2:0xA688..0xA886 (510 bytes, two functions).  Data names and record layouts follow worker w19
 * (w19_creature.h, notes/w19_data.csv): tvc/tvr the TV position, curacre / curobj / cursp / crr / crc the creature being handled,
 * nbacre1..3 / nbval1..3 the neighbouring acres and their validity.
 *
 *   O2:0A688  tv_resolve_shot_at_target   for the creatures at the shot's acre load their species and apply the weapon effects
 *                                                                         (Ghidra: tv_resolve_shot_at_target)
 *   O2:0A752  creature_ai_tick_neighbourhood  run the AI of the creatures in the acres around the vehicle (rand(4) != 0: 75 % each);
 *                                              -1 when no neighbouring acre is left, else 0    (creature_ai_tick_neighbourhood)
 */
#include "sf.h"
#include "w19_creature.h"

extern WORD shotr, shotc;		/* D:A150 A152 */
extern WORD tvc, tvr;			/* D:A154 A156 */
extern WORD crr, crc;			/* D:A158 A15A */
extern WORD curacre;			/* D:A15C */
extern struct aobj *curobj;		/* D:A15E */
extern struct species *cursp;		/* D:A162 */
extern WORD nbacre1, nbacre2, nbacre3;	/* D:A168 A16A A16C */
extern WORD nbval1, nbval2, nbval3;	/* D:A16E A170 A172 */

extern VOID game_072ae();
extern BYTE game_08544();
extern VOID game_08584();
extern struct aobj *game_084c4(), *game_08520();
extern BYTE game_08506();
extern struct species *game_085b6();
extern BYTE creature_at_target(), creature_has_hp(), creature_in_active_range();
extern VOID creature_apply_weapon_effects(), creature_ai_update();
extern WORD rand();

VOID tv_resolve_shot_at_target()
{
	struct aobj *p;
	WORD ro;
	WORD co;
	WORD acre;

	game_072ae(&tvc, &tvr);
	if (game_08544(shotc, shotr, &acre)) {
		game_08584(acre, &co, &ro);
		for (p = game_084c4(acre); game_08506(p); p = game_08520(p)) {
			if (p->ao_type == 6) {
				curobj = p;
				cursp = game_085b6(curobj->ao_kind);
				crr = curobj->ao_y + ro;
				crc = curobj->ao_x + co;
				if (creature_at_target() && creature_has_hp())
					creature_apply_weapon_effects();
			}
		}
	}
}

WORD creature_ai_tick_neighbourhood()
{
	register struct aobj *p;
	WORD ro;
	WORD co;

	game_072ae(&tvc, &tvr);
	if (nbval1 > 0 || nbval2 > 0 || nbval3 > 0) {
		if (curacre >= 0 && curacre <= 0x120) {
			game_08584(curacre, &co, &ro);
			for (p = game_084c4(curacre); game_08506(p); p = game_08520(p)) {
				if (p->ao_type == 6) {
					curobj = p;
					cursp = game_085b6(curobj->ao_kind);
					crr = curobj->ao_y + ro;
					crc = curobj->ao_x + co;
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
