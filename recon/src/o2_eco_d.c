/*
 * o2_eco_d.c - the ecology generator, part 3: creating the species records.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x89A8..0x8D00 (856 bytes, 6 functions).  No strings.
 * The species counter is the WORD nspecies (D:80D4); its low byte is what the code stores into the +0/+1/+2F/+30 fields.
 *
 *   O2:089A8  eco_count_slots               sum of the zone totals +11 (flag) or +10 over n zones
 *   O2:08A36  creature_species_make_variants  extra species records for the same niche (zl_nspec of the zone)
 *   O2:08AB8  creature_species_make_group   species of one group while the totals last
 *   O2:08B4E  creature_species_clear_range  +30 = +2F = 0
 *   O2:08B66  creature_species_clear_flag   +30 = +0 = 0
 *   O2:08B7C  eco_generate_species          the species list (at most 0x4F): herbivore groups, a gap, carnivore groups
 */
#include "sf.h"
#include "creature.h"

extern WORD nspecies, eco_producer_niches, eco_consumer_niches, eco_producer_groups, eco_consumer_groups, eco_consumer_group_size, eco_producer_group_size;

struct zlife *creature_class_ptr();
struct species *creature_species_ptr();
VOID creature_species_record_clear(), eco_summarize_levels(), eco_assign_species_slot();

BYTE eco_count_slots(flag, n)
BYTE flag, n;
{
	BYTE sum, i;
	struct zlife *z;

	sum = 0;
	if (flag) {
		for (i = 0; i < n; i++) {
			z = creature_class_ptr(i);
			if (z->zl_pop > 0)
				sum += z->zl_consumers_left;
		}
	} else {
		for (i = 0; i < n; i++) {
			z = creature_class_ptr(i);
			if (z->zl_pop > 0)
				sum += z->zl_producers_left;
		}
	}
	return sum;
}

VOID creature_species_make_variants(sp)
struct species *sp;
{
	struct zlife *z;
	BYTE k;
	struct species *first;

	sp->sp_variant_first = nspecies;
	first = sp;
	z = creature_class_ptr(sp->sp_zone);
	for (k = 1; k <= z->zl_nspec && nspecies < 0x4f; k++) {
		if (k > 1) {
			nspecies++;
			sp = creature_species_ptr(nspecies);
			creature_species_record_clear(sp);
		}
	}
	first->sp_variant_last = nspecies;
}

VOID creature_species_make_group(flag, sp, cnt, n)
BYTE flag;
struct species *sp;
BYTE cnt, n;
{
	BYTE k;

	for (k = 1; k <= cnt && nspecies < 0x4f; k++) {
		if (eco_count_slots(flag, n)) {
			if (k > 1) {
				nspecies++;
				sp = creature_species_ptr(nspecies);
				creature_species_record_clear(sp);
			}
			eco_assign_species_slot(flag, sp, n);
			sp->sp_niche &= 0xe;
			creature_species_make_variants(sp);
		} else
			break;
	}
}

VOID creature_species_clear_range(sp)
struct species *sp;
{
	sp->sp_variant_last = 0;
	sp->sp_variant_first = 0;
}

VOID creature_species_clear_flag(sp)
struct species *sp;
{
	sp->sp_variant_last = 0;
	sp->sp_group_first = 0;
}

VOID eco_generate_species(n)
BYTE n;
{
	struct species *sp, *first;
	BYTE k;

	eco_summarize_levels(n);
	sp = creature_species_ptr(nspecies);
	creature_species_clear_range(sp);
	creature_species_clear_flag(sp);
	for (k = 1; k <= eco_consumer_groups && nspecies < 0x4f; k++) {
		if (eco_count_slots(-1, n)) {
			if (k > 1)
				nspecies++;
			sp = creature_species_ptr(nspecies);
			creature_species_record_clear(sp);
			sp->sp_group_first = nspecies;
			first = sp;
			creature_species_make_group(-1, sp, eco_consumer_group_size, n);
			first->sp_group_last = nspecies;
		} else
			break;
	}
	if (nspecies && eco_producer_groups && nspecies < 0x4f) {
		nspecies++;
		sp = creature_species_ptr(nspecies);
		creature_species_clear_range(sp);
		creature_species_clear_flag(sp);
	}
	for (k = 1; k <= eco_producer_groups && nspecies < 0x4f; k++) {
		if (eco_count_slots(0, n)) {
			if (k > 1)
				nspecies++;
			sp = creature_species_ptr(nspecies);
			creature_species_record_clear(sp);
			sp->sp_group_first = nspecies;
			first = sp;
			creature_species_make_group(0, sp, eco_producer_group_size, n);
			first->sp_group_last = nspecies;
		} else
			break;
	}
}
