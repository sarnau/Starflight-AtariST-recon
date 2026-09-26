/*
 * o2_creature_idx.c - creature description words to index numbers, and the specimen mass.
 * Inline strings (compiled without +Q).  struct species and struct aobj: w19_creature.h (read-only include).
 *
 * Original: O02.OVL, O2:0x2FEA..0x3518 (1326 bytes).
 *
 *   O2:2FEA  creature_shape_to_index         body shape word (" amorphous" ... " bilateral") -> 1..5; Error "bad shape"   (Ghidra: creature_shape_to_index)
 *   O2:30B4  creature_resemblance_to_index   resemblance word (" tree-like" ... " anemone-like") -> 7..27; Error "Bad Resem" (creature_resemblance_to_index)
 *   O2:33A6  creature_species_kind_index     species -> kind index: 14 for bilateral + niche test, else the shape / resemblance index
 *                                            (creature_species_kind_index)
 *   O2:342C  creature_specimen_mass          mass of a specimen from niche, intelligence, size, gravity of the star system,
 *                                            reduced for a special place / flagA / dead ones      (creature_specimen_mass)
 * kind_index calls eco_niche_test_a886 of the creature description module (w20).
 */
#include "sf.h"
#include "w19_creature.h"

extern UBYTE gal_x;			/* D:A730 */
extern UBYTE gal_y;			/* D:A731 */

WORD stricmp();
VOID Error();
struct species *creature_species_ptr();
WORD hyper_dist_from_origin();
BYTE eco_niche_test_a886();

WORD creature_shape_to_index(s)
BYTE *s;
{
	if (stricmp(s, " amorphous"))
		return 1;
	if (stricmp(s, " irregular"))
		return 2;
	if (stricmp(s, " spherical"))
		return 3;
	if (stricmp(s, " radial"))
		return 4;
	if (stricmp(s, " bilateral"))
		return 5;
	Error("bad shape:*%s*", s);
	return 0;
}

WORD creature_resemblance_to_index(s)
BYTE *s;
{
	if (stricmp(s, " tree-like"))
		return 7;
	if (stricmp(s, " balloon-like"))
		return 8;
	if (stricmp(s, " antelope-like"))
		return 9;
	if (stricmp(s, " bird-like"))
		return 10;
	if (stricmp(s, " dinosaur-like"))
		return 11;
	if (stricmp(s, " humanoid"))
		return 12;
	if (stricmp(s, " insectoid"))
		return 13;
	if (stricmp(s, " plant-like"))
		return 14;
	if (stricmp(s, " bear-like"))
		return 15;
	if (stricmp(s, " reptilian"))
		return 16;
	if (stricmp(s, " rodent-like"))
		return 17;
	if (stricmp(s, " slug-like"))
		return 18;
	if (stricmp(s, " snail-like"))
		return 19;
	if (stricmp(s, " snake-like"))
		return 20;
	if (stricmp(s, " spider-like"))
		return 21;
	if (stricmp(s, " turtle-like"))
		return 22;
	if (stricmp(s, " rock-like"))
		return 23;
	if (stricmp(s, " fungoid"))
		return 24;
	if (stricmp(s, " starfish-like"))
		return 26;
	if (stricmp(s, " anemone-like"))
		return 27;
	Error("Bad Resem:*%s*", s);
	return 0;
}

WORD creature_species_kind_index(i)
WORD i;
{
	struct species *sp;

	sp = creature_species_ptr(i);
	if (!sp->sp_body || !*sp->sp_body) {
		if (!(stricmp(sp->sp_shape, " bilateral") && eco_niche_test_a886((UBYTE) sp->sp_niche)))
			return creature_shape_to_index(sp->sp_shape);
		return 14;
	}
	return creature_resemblance_to_index(sp->sp_body);
}

WORD creature_specimen_mass(obj, spno, flagA, flagB)
struct aobj *obj;
WORD spno;
BYTE flagA, flagB;
{
	struct species *sp;
	WORD mass;

	sp = creature_species_ptr(spno);
	if (sp->sp_niche & 2)
		mass = 10;
	if (sp->sp_niche & 4)
		mass = 30;
	if (sp->sp_niche & 8)
		mass = 50;
	mass += (WORD) (UBYTE) sp->sp_35 / 10;
	mass *= sp->sp_size;
	mass *= hyper_dist_from_origin(gal_x, gal_y) / 13 + 1;
	if (gal_x == 100 && gal_y == 125)
		mass /= 10;
	if (flagA)
		mass /= 8;
	if (!flagB && obj->ao_hp <= 0)
		mass /= 10;
	return mass;
}
