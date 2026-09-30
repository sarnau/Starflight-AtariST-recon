/*
 * o2_creature_idx.c - creature description words to index numbers, and the specimen mass.
 * Inline strings (compiled without +Q).  struct species: creature.h, struct boxobj: planet.h (read-only includes).
 *
 * Original: O02.OVL, O2:0x2FEA..0x3518 (1326 bytes).
 *
 *   O2:2FEA  creature_shape_to_index         body shape word (" amorphous" ... " bilateral") -> CT_AMORPHOUS ..
 *                                            CT_BILATERAL; Error "bad shape"
 *   O2:30B4  creature_resemblance_to_index   resemblance word (" tree-like" ... " anemone-like") -> CT_TREE ..
 *                                            CT_ANEMONE; Error "Bad Resem"
 *   O2:33A6  creature_species_kind_index     species -> body type (CT_*): CT_PLANT for bilateral + niche test, else the
 *                                            shape / resemblance index
 *   O2:342C  creature_specimen_mass          mass of a specimen from niche, intelligence, size and the distance from Arth,
 *                                            reduced at Arth / with reduce (/ 8) / for dead ones unless keep_dead (the
 *                                            caller passes 0, 0)
 * kind_index calls niche_is_plant of the creature description module (o2_cg_body.c).
 */
#include "sf.h"
#include "sys.h"
#include "creature.h"
#include "txt.h"
#include "gs.h"


WORD creature_shape_to_index(s)
BYTE *s;
{
	if (stricmp(s, " amorphous"))
		return CT_AMORPHOUS;
	if (stricmp(s, " irregular"))
		return CT_IRREGULAR;
	if (stricmp(s, " spherical"))
		return CT_SPHERICAL;
	if (stricmp(s, " radial"))
		return CT_RADIAL;
	if (stricmp(s, " bilateral"))
		return CT_BILATERAL;
	Error("bad shape:*%s*", s);
	return CT_NOTHING;
}

WORD creature_resemblance_to_index(s)
BYTE *s;
{
	if (stricmp(s, " tree-like"))
		return CT_TREE;
	if (stricmp(s, " balloon-like"))
		return CT_BALLOON;
	if (stricmp(s, " antelope-like"))
		return CT_ANTELOPE;
	if (stricmp(s, " bird-like"))
		return CT_BIRD;
	if (stricmp(s, " dinosaur-like"))
		return CT_DINOSAUR;
	if (stricmp(s, " humanoid"))
		return CT_HUMANOID;
	if (stricmp(s, " insectoid"))
		return CT_INSECTOID;
	if (stricmp(s, " plant-like"))
		return CT_PLANT;
	if (stricmp(s, " bear-like"))
		return CT_BEAR;
	if (stricmp(s, " reptilian"))
		return CT_REPTILIAN;
	if (stricmp(s, " rodent-like"))
		return CT_RODENT;
	if (stricmp(s, " slug-like"))
		return CT_SLUG;
	if (stricmp(s, " snail-like"))
		return CT_SNAIL;
	if (stricmp(s, " snake-like"))
		return CT_SNAKE;
	if (stricmp(s, " spider-like"))
		return CT_SPIDER;
	if (stricmp(s, " turtle-like"))
		return CT_TURTLE;
	if (stricmp(s, " rock-like"))
		return CT_ROCK;
	if (stricmp(s, " fungoid"))
		return CT_FUNGOID;
	if (stricmp(s, " starfish-like"))
		return CT_STARFISH;
	if (stricmp(s, " anemone-like"))
		return CT_ANEMONE;
	Error("Bad Resem:*%s*", s);
	return CT_NOTHING;
}

WORD creature_species_kind_index(i)
WORD i;
{
	struct species *sp;

	sp = creature_species_ptr(i);
	if (!sp->sp_body || !*sp->sp_body) {
		if (!(stricmp(sp->sp_shape, " bilateral") && niche_is_plant((UBYTE) sp->sp_niche)))
			return creature_shape_to_index(sp->sp_shape);
		return CT_PLANT;
	}
	return creature_resemblance_to_index(sp->sp_body);
}

WORD creature_specimen_mass(obj, spno, reduce, keep_dead)
struct boxobj *obj;
WORD spno;
BYTE reduce, keep_dead;
{
	struct species *sp;
	WORD mass;

	sp = creature_species_ptr(spno);
	if (sp->sp_niche & NICHE_PRODUCER)
		mass = 10;
	if (sp->sp_niche & NICHE_HERBIVORE)
		mass = 30;
	if (sp->sp_niche & NICHE_CARNIVORE)
		mass = 50;
	mass += (WORD) (UBYTE) sp->sp_intelligence / 10;
	mass *= sp->sp_size;
	mass *= hyper_dist_from_home(gs.gal_y, gs.gal_x) / 13 + 1;
	if (gs.gal_y == HOME_Y && gs.gal_x == HOME_X)
		mass /= 10;
	if (reduce)
		mass /= 8;
	if (!keep_dead && obj->ao_hp <= 0)
		mass /= 10;
	return mass;
}
