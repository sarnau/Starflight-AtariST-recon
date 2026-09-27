/*
 * o2_eco_e.c - the ecology generator, part 4: variants, group scale, zone base values, the entry point.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x8D00..0x8F8A (650 bytes, 4 functions).  No strings.
 *
 *   O2:08D00  creature_copy_niche_to_variants  copy niche and zone of a species to its variants (+30 range)
 *   O2:08D80  eco_set_group_scale              zl_nspec = max(capacity / (arg + 10), 2)
 *   O2:08DFE  eco_init_levels_base             zone ids 0..5 and base niche quality -100 20 50 70 10 -100
 *   O2:08EFE  eco_generate_planet_life         ENTRY: the whole ecosystem of the planet; returns the number of species
 */
#include "sf.h"
#include "creature.h"

extern struct planet *curplanet;
extern WORD nspecies;

struct zlife *creature_class_ptr();
struct zenv *creature_class_aux_ptr();
struct species *creature_species_ptr();
WORD max();
VOID eco_reset_levels(), eco_build_food_web(), eco_generate_species();

VOID creature_copy_niche_to_variants(n)
WORD n;
{
	BYTE niche, zone;
	WORD i, last;
	struct species *sp;

	i = 0;
	while (i < n) {
		sp = creature_species_ptr(i);
		niche = sp->sp_niche;
		zone = sp->sp_zone;
		last = sp->sp_variant_last;
		i++;
		while (i <= last) {
			sp = creature_species_ptr(i++);
			sp->sp_niche = niche;
			sp->sp_zone = zone;
		}
	}
}

VOID eco_set_group_scale(k)
WORD k;
{
	struct zlife *b;
	struct zenv *a;
	BYTE lev;

	for (lev = 0; lev <= 5; lev++) {
		a = creature_class_aux_ptr(lev);
		b = creature_class_ptr(lev);
		if (a) {
			if (a->ze_cap)
				b->zl_nspec = max(a->ze_cap / (k + 10), 2);
			else
				b->zl_nspec = 0;
		}
	}
}

VOID eco_init_levels_base(lo, hi)
BYTE lo, hi;
{
	BYTE i, n;
	struct zenv *a;
	struct zlife *b;

	n = hi - lo + 1;
	for (i = 0; i < n; i++) {
		a = creature_class_aux_ptr(i);
		b = creature_class_ptr(i);
		switch (hi - i) {
		case 0:
			a->ze_id = 0;
			b->zl_pop = -100;
			break;
		case 1:
			a->ze_id = 1;
			b->zl_pop = 20;
			break;
		case 2:
			a->ze_id = 2;
			b->zl_pop = 50;
			break;
		case 3:
			a->ze_id = 3;
			b->zl_pop = 70;
			break;
		case 4:
			a->ze_id = 4;
			b->zl_pop = 10;
			break;
		case 5:
			a->ze_id = 5;
			b->zl_pop = -100;
			break;
		}
	}
}

WORD eco_generate_planet_life()
{
	BYTE n, lo, hi;

	eco_reset_levels();
	lo = (BYTE) curplanet->pl_zone1;
	hi = (BYTE) curplanet->pl_zone2;
	eco_init_levels_base(lo, hi);
	n = hi - lo + 1;
	if (curplanet->pl_bio) {
		eco_build_food_web(n);
		nspecies = 0;
		eco_generate_species(n);
		creature_copy_niche_to_variants(nspecies);
		eco_set_group_scale(nspecies);
	} else
		nspecies = 0;
	return nspecies;
}
