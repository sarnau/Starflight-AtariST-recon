/*
 * o2_creature_cd.c - the creature generator: weapon and plant organs, symmetry, head part, the "can fly" roll.
 *
 * Original: O02.OVL code, O2:0xADA6..0xB642 (2204 bytes, string constants in the data segment: +S).  One module because of the DATA:
 * the word tables grav_mod / size_mod (D:8444, D:8450) start at an even address after 52 bytes of strings that begin at the odd
 * address D:840F; the assembler's alignment is relative to the start of the object, so an object that started at D:840F would
 * not have the pad byte at D:8443.  The strings of pick_symmetry therefore belong to a file that began before them.
 *
 *   O2:0ADA6  pick_weapon_organ  weapon word by niche and roll (thorns, poison sac, acid sac | mandible teeth beak claws quills
 *                                pincer tusk horn stinger); sets the "armed" flag                 (Ghidra: creature_pick_weapon_organ)
 *   O2:0AFD0  pick_plant_organ   plant / sensory organ word by niche and roll (returns the word)  (creature_pick_plant_organ)
 *   O2:0B21A  pick_symmetry      index 0..12 (32767 = none) for a body shape word and a roll     (creature_pick_symmetry)
 *   O2:0B50A  gen_head_part      count / symmetry of the head part of a species                  (creature_gen_head_part)
 *   O2:0B5AA  roll_flyer         *flag = -1 when the roll (gravity, planet size) says the species can fly  (creature_roll_flyer)
 * Initialised data: grav_mod[6] D:8444 and size_mod[5] D:8450 between gen_head_part and roll_flyer.
 */
#include "creature.h"

extern struct planet *curplanet;
extern WORD rand2(), stricmp(), min(), max();
extern BYTE niche_test(), creature_pick_weapon_part(), creature_pick_body_part(), creature_part_needs_no_s();

VOID pick_weapon_organ(sp)
struct species *sp;
{
	BYTE roll;

	roll = rand2(100);
	if (niche_test(sp->sp_niche)) {
		if (roll < 20)
			sp->sp_weapon = "";
		else if (roll < 50)
			sp->sp_weapon = " thorns";
		else if (roll < 70)
			sp->sp_weapon = " poison sac";
		else
			sp->sp_weapon = " acid sac";
	} else {
		switch (roll / 10) {
		case 0:
			sp->sp_weapon = "";
			break;
		case 1:
			sp->sp_weapon = "";
			break;
		case 2:
			sp->sp_weapon = "";
			break;
		case 3:
			if (roll % 10 < 5)
				sp->sp_weapon = " mandible";
			else
				sp->sp_weapon = " teeth";
			break;
		case 4:
			if (roll % 10 < 5)
				sp->sp_weapon = " beak";
			else
				sp->sp_weapon = " claws";
			break;
		case 5:
			if (roll % 10 < 5)
				sp->sp_weapon = " quills";
			else
				sp->sp_weapon = " pincer";
			break;
		case 6:
			if (roll % 10 < 5)
				sp->sp_weapon = " tusk";
			else
				sp->sp_weapon = " horn";
			break;
		case 7:
			if (roll % 10 < 5)
				sp->sp_weapon = " stinger";
			else
				sp->sp_weapon = " poison sac";
			break;
		default:
			sp->sp_weapon = " acid sac";
			break;
		}
	}
	if (sp->sp_weapon && *sp->sp_weapon) {
		if (creature_pick_weapon_part(sp->sp_weapon))
			sp->sp_armed = 0;
		else
			sp->sp_armed = 1;
	} else
		sp->sp_armed = 0;
}

char *pick_plant_organ(sp)
struct species *sp;
{
	BYTE roll;

	roll = rand2(100);
	if (niche_test(sp->sp_niche)) {
		if (roll < 5)
			return " protrusion";
		if (roll < 20)
			return " flowers";
		if (roll < 24)
			return " fruits";
		if (roll < 28)
			return " berries";
		if (roll < 33)
			return " projection";
		if (roll < 37)
			return " bark";
		if (roll < 42)
			return " bulbs";
		if (roll < 62)
			return " leaves";
		if (roll < 72)
			return " vines";
		if (roll < 82)
			return " stem";
		return " branches";
	} else {
		if (roll < 5)
			return " snout";
		if (roll < 8)
			return " feeler";
		if (roll < 13)
			return " shell";
		if (roll < 17)
			return " protrusion";
		if (roll < 19)
			return " crest";
		if (roll < 21)
			return " mane";
		if (roll < 28)
			return " ear";
		if (roll < 37)
			return " compound eye";
		if (roll < 54)
			return " eye spot";
		if (roll < 61)
			return " eye stalk";
		if (roll < 71)
			return " eye";
		if (roll < 80)
			return " head";
		if (roll < 85)
			return " mouth";
		if (roll < 88)
			return " whiskers";
		if (roll < 90)
			return " plumes";
		if (roll < 94)
			return " projection";
		if (roll < 95)
			return " tata";
		if (roll < 96)
			return " hooter";
		if (roll < 97)
			return " bazwango";
		if (roll < 99)
			return " fendibular extremulator";
		return " tail";
	}
}

WORD pick_symmetry(shape)
char *shape;
{
	BYTE roll;

	roll = rand2(100);
	if (stricmp(shape, " bilateral")) {
		if (roll < 10)
			return 1;
		if (roll < 15)
			return 1;
		if (roll < 33)
			return 2;
		if (roll < 43)
			return 4;
		if (roll < 55)
			return 6;
		if (roll < 67)
			return 8;
		if (roll < 77)
			return 12;
		if (roll < 78)
			return 3;
		if (roll < 79)
			return 5;
		if (roll < 82)
			return 7;
		if (roll < 85)
			return 9;
		if (roll < 88)
			return 11;
		return 10;
	}	 else if (stricmp(shape, " radial")) {
		if (roll < 2)
			return 2;
		if (roll < 4)
			return 4;
		if (roll < 16)
			return 6;
		if (roll < 28)
			return 8;
		if (roll < 40)
			return 10;
		if (roll < 42)
			return 12;
		if (roll < 44)
			return 1;
		if (roll < 46)
			return 3;
		if (roll < 48)
			return 5;
		if (roll < 60)
			return 7;
		if (roll < 72)
			return 9;
		if (roll < 84)
			return 11;
		return 32767;
	}	 else if (stricmp(shape, " spherical")) {
		if (roll < 30)
			return 0;
		if (roll < 40)
			return 2;
		if (roll < 42)
			return 4;
		if (roll < 47)
			return 6;
		if (roll < 52)
			return 8;
		if (roll < 57)
			return 10;
		if (roll < 59)
			return 12;
		if (roll < 61)
			return 1;
		if (roll < 63)
			return 3;
		if (roll < 65)
			return 5;
		if (roll < 70)
			return 7;
		if (roll < 75)
			return 9;
		if (roll < 80)
			return 11;
		return 32767;
	}	 else if (stricmp(shape, " irregular")) {
		if (roll < 20)
			return 0;
		if (roll < 24)
			return 6;
		if (roll < 28)
			return 7;
		if (roll < 32)
			return 8;
		if (roll < 36)
			return 9;
		if (roll < 40)
			return 10;
		if (roll < 44)
			return 11;
		return 32767;
	} else if (stricmp(shape, " amorphous"))
		return 0;
	else
		return 1;
}

VOID gen_head_part(sp)
struct species *sp;
{
	WORD s;

	if (sp->sp_head && *sp->sp_head) {
		if (creature_pick_body_part(sp->sp_head))
			sp->sp_headn = 1;
		else if (creature_part_needs_no_s(sp->sp_head)) {
			s = pick_symmetry(sp->sp_shape);
			if (s && s < 16)
				s++;
			sp->sp_headn = s;
		} else
			sp->sp_headn = pick_symmetry(sp->sp_shape);
	} else
		sp->sp_headn = 0;
}

WORD grav_mod[6] = { 30, 10, 0, -30, -100, -100 };
WORD size_mod[5] = { -50, 0, 20, 40, 50 };

VOID roll_flyer(sp, flag)
struct species *sp;
BYTE *flag;
{
	BYTE a;
	BYTE b;
	BYTE i;
	BYTE sum;

	i = min(curplanet->pl_mass / 100, 5);
	a = grav_mod[i];
	b = size_mod[(UBYTE) curplanet->pl_size - 1];
	sum = b + a;
	sum = max(0, sum);
	if (rand2(100) < sum)
		*flag = -1;
	else
		*flag = 0;
}
