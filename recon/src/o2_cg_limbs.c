/*
 * o2_cg_limbs.c - the creature generator: flight organ, mobility and the limb word.
 *
 * Original: O02.OVL code, O2:0xB642..0xBB1E (1244 bytes, string constants in the data segment: +S).
 *
 *   O2:0B642  pick_flight_organ  wing / float sac words and the flying class (uses roll_flyer)   (Ghidra: creature_pick_flight_organ)
 *   O2:0B7D8  pick_mobility      mobile / sessile by niche and a roll (the limit uses rand, the roll rand2)  (creature_pick_mobility)
 *   O2:0B864  pick_limb          limb word by body shape and roll (leg tentacle pseudopod cilia)        (creature_pick_limb)
 *   O2:0BA60  pick_limb_type     limb word: animals pick_limb by body shape; mobile plants tentacles or (35 %) sessile, sessile plants none   (creature_pick_locomotion)
 *
 * pick_limb falls off its end (no return value) for a shape that is none of the five words.
 */
#include "creature.h"
#include "sys.h"

extern VOID roll_flyer();

VOID pick_flight_organ(sp)
struct species *sp;
{
	BYTE can_fly;
	BYTE small;

	if (sp->sp_size < 4)
		small = -1;
	else
		small = 0;
	roll_flyer(sp, &can_fly);
	if (!niche_is_plant(sp->sp_niche) && small) {
		if (can_fly) {
			if (rand2(100) < 80) {
				sp->sp_flight = " wing";
				sp->sp_flying = " flying";
			} else {
				sp->sp_flight = " float sac";
				sp->sp_flying = " floating";
			}
			sp->sp_flightn = (BYTE) (rand2(2) + 1) << 1;
		} else {
			sp->sp_flight = sp->sp_flying = "";
			sp->sp_flightn = 0;
		}
	} else if (small) {
		if (can_fly) {
			if (rand2(2)) {
				sp->sp_flight = " float sac";
				sp->sp_flying = " floating";
				sp->sp_flightn = 1;
			} else {
				sp->sp_flight = sp->sp_flying = "";
				sp->sp_flightn = 0;
				sp->sp_loco = " sessile";
			}
		} else {
			sp->sp_flight = sp->sp_flying = "";
			sp->sp_flightn = 0;
			sp->sp_loco = " sessile";
		}
	} else {
		sp->sp_flight = sp->sp_flying = "";
		sp->sp_flightn = 0;
		sp->sp_loco = " sessile";
	}
}

VOID pick_mobility(sp)
struct species *sp;
{
	WORD limit;

	if (niche_is_plant(sp->sp_niche)) {
		if (sp->sp_niche == NICHE_PRODUCER)
			limit = rand(10);
		else
			limit = rand(10) + 30;
		if (rand2(100) < limit)
			sp->sp_loco = " mobile";
		else {
			sp->sp_speed = GAIT_SESSILE;
			sp->sp_loco = " sessile";
		}
	} else
		sp->sp_loco = " mobile";
}

char *pick_limb(shape)
char *shape;
{
	BYTE roll;

	roll = rand2(100);
	if (stricmp(shape, " bilateral")) {
		if (roll < 20)
			return "";
		if (roll < 60)
			return " leg";
		if (roll < 90)
			return " tentacle";
		if (roll < 95)
			return " pseudopod";
		return " cilia";
	}	 else if (stricmp(shape, " radial")) {
		if (roll < 5)
			return "";
		if (roll < 35)
			return " leg";
		if (roll < 75)
			return " tentacle";
		if (roll < 95)
			return " pseudopod";
		return " cilia";
	}	 else if (stricmp(shape, " spherical")) {
		if (roll < 40)
			return "";
		if (roll < 45)
			return " leg";
		if (roll < 50)
			return " tentacle";
		if (roll < 80)
			return " pseudopod";
		return " cilia";
	}	 else if (stricmp(shape, " amorphous")) {
		if (roll < 20)
			return "";
		if (roll < 25)
			return " leg";
		if (roll < 30)
			return " tentacle";
		if (roll < 70)
			return " pseudopod";
		return " cilia";
	}	 else if (stricmp(shape, " irregular")) {
		if (roll < 20)
			return "";
		if (roll < 25)
			return " leg";
		if (roll < 30)
			return " tentacle";
		if (roll < 60)
			return " pseudopod";
		return " cilia";
	}
}

VOID pick_limb_type(sp)
struct species *sp;
{
	if (!niche_is_plant(sp->sp_niche))
		sp->sp_limb = pick_limb(sp->sp_shape);
	else if (stricmp(sp->sp_loco, " mobile")) {
		if (rand2(100) < 35) {
			sp->sp_loco = " sessile";
			sp->sp_speed = GAIT_SESSILE;
			sp->sp_limb = "";
			sp->sp_limbn = 0;
		} else
			sp->sp_limb = " tentacle";
	} else {
		sp->sp_loco = " sessile";
		sp->sp_speed = GAIT_SESSILE;
		sp->sp_limb = "";
		sp->sp_limbn = 0;
	}
}
