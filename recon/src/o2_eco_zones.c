/*
 * o2_eco_zones.c - the ecology generator, part 1: the six latitude zones ("levels"), their flags and niches.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x7B2C..0x8144 (1560 bytes, 15 functions, one inline string).
 * Zone records: creature_zone_ptr(i) -> struct zlife, creature_zone_env_ptr(i) -> struct zenv (resident program).
 * Niche ids (nichetbl): 1 carpet, 2 producer, 4 herbivore, 8 carnivore, 12 omnivore.
 *
 *   O2:07B2C  eco_reset_levels         clear all zone records
 *   O2:07BC0  eco_seed_capacity        capacity = rand(3 * ((planet+8 + population) / 4)) per inhabited zone
 *   O2:07C44  eco_roll_herbivores / 07C7E eco_roll_carnivores   zl_has_herbivores / _carnivores with probability capacity %
 *   O2:07CB4  eco_roll_carpet_producers  zl_has_carpet / _producers from the capacity (thresholds 15, 50)
 *   O2:07D48  eco_roll_flags_all       flags for every inhabited zone
 *   O2:07DBC  eco_all_zero             three counters all <= 0
 *   O2:07DDE  eco_split_bits           niche mask bits 2/4/8 -> three counters (4 / 8 / 16)
 *   O2:07E1C  eco_dec_by_bits          decrement the counters chosen by the niche bits
 *   O2:07E4E  eco_add_to_slot          put a niche id into the first free slot (0 if already present)
 *   O2:07EB2  eco_count_bump           count the niche group (eco_producer_niches, D:80D6 for the producer bit, else
 *                                      eco_consumer_niches, D:80D8)
 *   O2:07ECC  eco_choose_niche         pick a niche id 2..14 for a mask with random thresholds
 *   O2:07FE2  eco_assign_level_niches  fill the slots of a zone until every counter is used up
 *   O2:080A6  eco_level_flag_summary   mask of the non-zero flags +A..+D
 *   O2:080F8  eco_assign_all_levels    niches for every inhabited zone
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"

/* ecology state (D:80D4..80E1, initialised data): species count, the two group counters, group sizes and numbers */
WORD nspecies = 0;
WORD eco_producer_niches = 0;
WORD eco_consumer_niches = 0;
WORD eco_producer_groups = 0;
WORD eco_consumer_groups = 0;
WORD eco_consumer_group_size = 0;
WORD eco_producer_group_size = 0;


VOID eco_reset_levels()
{
	BYTE lev, i;
	struct zlife *z;

	for (lev = 0; lev <= NZONES - 1; lev++) {
		z = creature_zone_ptr(lev);
		z->zl_has_carpet = 0;
		for (i = 0; i <= NSLOTS - 1; i++) {
			z->zl_slot[i] = 0;
			z->zl_cnt[i] = 0;
		}
		z->zl_abundance = 0;
		z->zl_producers_left = 0;
		z->zl_consumers_left = 0;
		z->zl_producer_total = 0;
		z->zl_consumer_total = 0;
	}
}

VOID eco_seed_capacity(n)
BYTE n;
{
	BYTE i;
	WORD v;
	struct zenv *a;
	struct zlife *b;

	for (i = 0; i < n; i++) {
		a = creature_zone_env_ptr(i);
		b = creature_zone_ptr(i);
		if (b->zl_habitability > 0) {
			v = (curplanet->pl_bio + b->zl_habitability) >> 2;
			v = rand2(v * 3);
			a->ze_cap = v;
		} else
			a->ze_cap = 0;
	}
}

BYTE eco_roll_herbivores(env, life)
struct zenv *env;
struct zlife *life;
{
	if (env->ze_cap > rand2(100)) {
		life->zl_has_herbivores = -1;
		return -1;
	}
	life->zl_has_herbivores = 0;
	return 0;
}

VOID eco_roll_carnivores(env, life)
struct zenv *env;
struct zlife *life;
{
	if (env->ze_cap > rand2(100))
		life->zl_has_carnivores = -1;
	else
		life->zl_has_carnivores = 0;
}

VOID eco_roll_carpet_producers(env, life)
struct zenv *env;
struct zlife *life;
{
	WORD p;
	BYTE fb, fa;

	p = env->ze_cap;
	if (p < 15) {
		fa = -1;
#if SF_FIX_CARPET_PRODUCERS
		fb = 0;				/* sf.h: carpet alone */
#endif
	} else if (p < 50) {
		if (p > rand2(50)) {
			fb = -1;
			fa = -1;
		} else if (p < rand2(50)) {
			fa = -1;
			fb = 0;
		} else {
			fa = 0;
			fb = -1;
		}
	} else {
		fa = -1;
		fb = -1;
	}
	life->zl_has_carpet = fa;
	life->zl_has_producers = fb;
}

VOID eco_roll_flags_all(n)
BYTE n;
{
	BYTE i;
	struct zlife *b;
	struct zenv *a;

	for (i = 0; i < n; i++) {
		a = creature_zone_env_ptr(i);
		b = creature_zone_ptr(i);
		if (b->zl_habitability > 0) {
			eco_roll_carpet_producers(a, b);
			if (eco_roll_herbivores(a, b))
				eco_roll_carnivores(a, b);
		}
	}
}

BYTE eco_all_zero(a, b, c)
BYTE a, b, c;
{
	return (a <= 0 && b <= 0 && c <= 0);
}

VOID eco_split_bits(mask, pa, pb, pc)
BYTE mask;
BYTE *pa, *pb, *pc;
{
	*pa = (mask & NICHE_PRODUCER) << 1;
	*pb = (mask & NICHE_HERBIVORE) << 1;
	*pc = (mask & NICHE_CARNIVORE) << 1;
}

VOID eco_dec_by_bits(mask, pa, pb, pc)
BYTE mask;
BYTE *pa, *pb, *pc;
{
	if (mask & NICHE_PRODUCER)
		(*pa)--;
	if (mask & NICHE_HERBIVORE)
		(*pb)--;
	if (mask & NICHE_CARNIVORE)
		(*pc)--;
}

BYTE eco_add_to_slot(id, z)
BYTE id;
struct zlife *z;
{
	BYTE i;

	i = 0;
	while (i <= 7) {
		if (z->zl_slot[i] == 0) {
			z->zl_slot[i] = id;
			return -1;
		}
		if (z->zl_slot[i] == id)
			return 0;
		i++;
	}
	return 0;
}

VOID eco_count_bump(id)
BYTE id;
{
	if (id & NICHE_PRODUCER)
		eco_producer_niches++;
	else
		eco_consumer_niches++;
}

BYTE eco_choose_niche(mask)
BYTE mask;
{
	BYTE r;

	r = rand2(100);
	switch (mask) {
	case NICHE_PRODUCER:
		return NICHE_PRODUCER;
	case NICHE_HERBIVORE:
		return NICHE_HERBIVORE;
	case NICHE_CARNIVORE:
		return NICHE_CARNIVORE;
	case NICHE_HERB_PRODUCER:
		if (r < 60)
			return NICHE_PRODUCER;
		if (r < 90)
			return NICHE_HERBIVORE;
		return NICHE_HERB_PRODUCER;
	case NICHE_CARN_PRODUCER:
		if (r < 60)
			return NICHE_PRODUCER;
		if (r < 90)
			return NICHE_CARNIVORE;
		return NICHE_CARN_PRODUCER;
	case NICHE_OMNIVORE:
		if (r < 50)
			return NICHE_HERBIVORE;
		if (r < 75)
			return NICHE_CARNIVORE;
		return NICHE_OMNIVORE;
	case NICHE_OMNI_PRODUCER:
		if (r < 50)
			return NICHE_PRODUCER;
		if (r < 70)
			return NICHE_HERBIVORE;
		if (r < 80)
			return NICHE_CARNIVORE;
		if (r < 90)
			return NICHE_OMNI_PRODUCER;
		if (r < 95)
			return NICHE_CARN_PRODUCER;
		return NICHE_OMNIVORE;
	default:
		Error("bad niche input");
	}
}

VOID eco_assign_level_niches(mask, z)
BYTE mask;
struct zlife *z;
{
	BYTE bits, niche, need_prod, need_herb, need_carn;	/* niches still to place per role: 4 each for a role present */

	need_carn = 0;
	need_herb = 0;
	need_prod = 0;
	bits = mask & NICHE_OMNI_PRODUCER;
	if (bits) {
		eco_split_bits(bits, &need_prod, &need_herb, &need_carn);
		do {
			niche = eco_choose_niche(bits);
			niche |= mask & NICHE_CARPET;
			if (eco_add_to_slot(niche, z))
				eco_count_bump(niche);
			eco_dec_by_bits(niche, &need_prod, &need_herb, &need_carn);
		} while (!eco_all_zero(need_prod, need_herb, need_carn));
	}
}

BYTE eco_level_flag_summary(z)
struct zlife *z;
{
	BYTE r;

	r = 0;
	if (z->zl_has_carpet)
		r |= NICHE_CARPET;
	if (z->zl_has_producers)
		r |= NICHE_PRODUCER;
	if (z->zl_has_herbivores)
		r |= NICHE_HERBIVORE;
	if (z->zl_has_carnivores)
		r |= NICHE_CARNIVORE;
	return r;
}

VOID eco_assign_all_levels(n)
BYTE n;
{
	BYTE i;
	struct zlife *z;

	for (i = 0; i < n; i++) {
		z = creature_zone_ptr(i);
		if (z->zl_habitability > 0)
			eco_assign_level_niches(eco_level_flag_summary(z), z);
	}
}
