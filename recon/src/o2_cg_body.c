/*
 * o2_cg_body.c - descriptive words of a creature: body shape and covering by niche.
 *
 * Original: O02.OVL code, O2:0xA886..0xAB9E, string constants in the DATA segment (compiled with +S; the words start with a
 * blank because the caller concatenates them).
 *
 *   O2:0A886  niche_is_plant       -1 unless the niche value is a multiple of 4        (Ghidra: eco_niche_test_a886)
 *   O2:0A8A6  pick_body_shape  body shape word by niche and a 0..99 roll            (creature_pick_body_shape)
 *   O2:0A95A  pick_covering    covering word by niche, body shape and a roll         (creature_pick_covering)
 *
 * The third covering table tests `roll < 10` again after `roll < 30` (dead branch, " surface"): kept as the bytes show it.
 * pick_covering falls off its end without a return value for a shape that is none of the five words.
 */
#include "sf.h"
#include "sys.h"

extern WORD stricmp();

BYTE niche_is_plant(niche)
BYTE niche;
{
	if (niche % 4)
		return -1;
	return 0;
}

char *pick_body_shape(niche)
BYTE niche;
{
	BYTE roll;

	roll = rand2(100);
	if (!niche_is_plant(niche)) {
		if (roll < 10)
			return " amorphous";
		if (roll < 20)
			return " irregular";
		if (roll < 35)
			return " spherical";
		if (roll < 60)
			return " radial";
		return " bilateral";
	}
	if (roll < 5)
		return " amorphous";
	if (roll < 10)
		return " irregular";
	if (roll < 15)
		return " spherical";
	if (roll < 45)
		return " radial";
	return " bilateral";
}

char *pick_covering(niche, shape)
BYTE niche;
char *shape;
{
	BYTE roll;

	if (!niche_is_plant(niche)) {
		roll = rand2(100);
		if (stricmp(shape, " bilateral")) {
			if (roll < 10)
				return " scales";
			if (roll < 20)
				return " exoskeleton";
			if (roll < 25)
				return " skin";
			if (roll < 30)
				return " hair";
			if (roll < 35)
				return " feathered surface";
			if (roll < 40)
				return " armor";
			if (roll < 50)
				return " surface";
			if (roll < 57)
				return " patterned surface";
			if (roll < 67)
				return " fur";
			return "";
		} else if (stricmp(shape, " radial")) {
			if (roll < 10)
				return " scales";
			if (roll < 20)
				return " exoskeleton";
			if (roll < 30)
				return " fur";
			if (roll < 35)
				return " skin";
			if (roll < 40)
				return " hair";
			if (roll < 45)
				return " armor";
			if (roll < 55)
				return " surface";
			if (roll < 62)
				return " patterned surface";
			return "";
		} else if (stricmp(shape, " spherical")) {
			if (roll < 10)
				return " scales";
			if (roll < 20)
				return " fur";
			if (roll < 25)
				return " hair";
			if (roll < 30)
				return " armor";
			if (roll < 10)
				return " surface";
			return "";
		} else if (stricmp(shape, " amorphous"))
			return " surface";
		else if (stricmp(shape, " irregular"))
			return " surface";
	} else
		return " surface";
}
