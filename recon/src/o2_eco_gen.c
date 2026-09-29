/*
 * o2_eco_gen.c - the ecology generator, part 4: variants, group scale, zone base values, the entry point.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x8D00..0x8F8A (650 bytes, 4 functions).  No strings.
 *
 *   O2:08D00  creature_copy_niche_to_variants  copy niche and zone of a species to its variants (+30 range)
 *   O2:08D80  eco_set_zone_abundance              zl_abundance = max(capacity / (arg + 10), 2)
 *   O2:08DFE  eco_init_levels_base             zone ids 0..5 and base niche quality -100 20 50 70 10 -100
 *   O2:08EFE  eco_generate_planet_life         ENTRY: the whole ecosystem of the planet; returns the number of species
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "bridge.h"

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

VOID eco_set_zone_abundance(k)
WORD k;
{
	struct zlife *b;
	struct zenv *a;
	BYTE lev;

	for (lev = 0; lev <= 5; lev++) {
		a = creature_zone_env_ptr(lev);
		b = creature_zone_ptr(lev);
		if (a) {
			if (a->ze_cap)
				b->zl_abundance = max(a->ze_cap / (k + 10), 2);
			else
				b->zl_abundance = 0;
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
		a = creature_zone_env_ptr(i);
		b = creature_zone_ptr(i);
		switch (hi - i) {
		case TEMP_SUBFREEZING:
			a->ze_temp = TEMP_SUBFREEZING;
			b->zl_habitability = -100;
			break;
		case TEMP_ARCTIC:
			a->ze_temp = TEMP_ARCTIC;
			b->zl_habitability = 20;
			break;
		case TEMP_TEMPERATE:
			a->ze_temp = TEMP_TEMPERATE;
			b->zl_habitability = 50;
			break;
		case TEMP_TROPICAL:
			a->ze_temp = TEMP_TROPICAL;
			b->zl_habitability = 70;
			break;
		case TEMP_SEARING:
			a->ze_temp = TEMP_SEARING;
			b->zl_habitability = 10;
			break;
		case TEMP_FURNACE:
			a->ze_temp = TEMP_FURNACE;
			b->zl_habitability = -100;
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
		eco_set_zone_abundance(nspecies);
	} else
		nspecies = 0;
	return nspecies;
}
