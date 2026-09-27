/*
 * o2_eco_b.c - the ecology generator, part 2: group sizes, slot counts, species apportioning, slot picking.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x8144..0x8734 (1520 bytes, 12 functions).  No strings.
 *
 *   O2:08144  eco_sum_capacity         largest capacity over n zones (max16 chain)
 *   O2:0818E  eco_set_group_sizes      group sizes D:80DA / D:80DC from the total capacity
 *   O2:0821E  eco_calc_group_sizes     the two above
 *   O2:08240  eco_init_slot_counts     count per slot = rand(1..min(capacity/10, 5)) for slots with niche bits
 *   O2:0830E  eco_sum_slot_counts      sum of the 8 slot counts
 *   O2:08348  eco_apportion_species    zl_nspec from capacity and slot counts
 *   O2:08410  eco_accumulate_totals    totals +E..+11 from the slot counts (herbivore / carnivore side by niche test)
 *   O2:08506  eco_build_food_web       the seven passes above and in o2_eco_a for n zones
 *   O2:08566  eco_summarize_levels     group numbers D:80DE / D:80E0 from the totals
 *   O2:085E4  eco_pick_slot            random slot that has a niche of the wanted side and a count left
 *   O2:08684  eco_assign_species_slot  choose zone and slot for a new species
 */
#include "sf.h"
#include "creature.h"

extern WORD eco_producer_niches, eco_consumer_niches, eco_producer_groups, eco_consumer_groups, eco_consumer_group_size, eco_producer_group_size;

struct zlife *creature_class_ptr();
struct zenv *creature_class_aux_ptr();
WORD rand2(), max(), min();
BYTE niche_test();
VOID eco_seed_capacity(), eco_roll_flags_all(), eco_assign_all_levels();

WORD eco_sum_capacity(n)
BYTE n;
{
	WORD sum;
	BYTE i;
	struct zenv *a;

	sum = 0;
	for (i = 0; i < n; i++) {
		a = creature_class_aux_ptr(i);
		sum = max(sum, a->ze_cap);
	}
	return sum;
}

VOID eco_set_group_sizes(total)
WORD total;
{
	if (eco_producer_niches) {
		if (total > 80)
			eco_producer_groups = rand2(3) + 2;
		else
			eco_producer_groups = rand2(max(total / 15, 1)) + 2;
	}
	if (eco_consumer_niches) {
		if (total > 80)
			eco_consumer_groups = rand2(3) + 2;
		else
			eco_consumer_groups = rand2(max(total / 15, 1)) + 2;
	}
}

VOID eco_calc_group_sizes(n)
BYTE n;
{
	WORD t;

	t = eco_sum_capacity(n);
	eco_set_group_sizes(t);
}

VOID eco_init_slot_counts(n)
BYTE n;
{
	BYTE bits, j, m, i;
	struct zlife *z;
	struct zenv *a;

	for (i = 0; i < n; i++) {
		a = creature_class_aux_ptr(i);
		z = creature_class_ptr(i);
		if (z->zl_pop > 0) {
			for (j = 0; j <= 7; j++) {
				bits = z->zl_slot[j];
				if (bits & 0xe) {
					m = min(a->ze_cap / 10, 5);
					z->zl_cnt[j] = rand2(m) + 1;
				} else
					z->zl_cnt[j] = 0;
			}
		}
	}
}

BYTE eco_sum_slot_counts(z)
struct zlife *z;
{
	BYTE sum, i;

	sum = 0;
	for (i = 0; i <= 7; i++)
		sum += z->zl_cnt[i];
	return sum;
}

VOID eco_apportion_species(n)
BYTE n;
{
	WORD m, i, t;
	BYTE cnt;
	struct zlife *b;
	struct zenv *a;

	for (i = 0; i < n; i++) {
		a = creature_class_aux_ptr(i);
		b = creature_class_ptr(i);
		if (b->zl_pop > 0) {
			cnt = eco_sum_slot_counts(b);
			if (cnt == 0)
				b->zl_nspec = 0;
			else {
				m = min(a->ze_cap, 40);
				if (cnt >= m)
					t = cnt;
				else
					t = rand2(m - cnt) + cnt;
				b->zl_nspec = t / cnt;
			}
		}
	}
}

VOID eco_accumulate_totals(n)
BYTE n;
{
	BYTE lev, bits, j;
	struct zlife *z;

	for (lev = 0; lev < n; lev++) {
		z = creature_class_ptr(lev);
		if (z->zl_pop > 0) {
			z->zl_has_carpet = 0;
			for (j = 0; j <= 7; j++) {
				bits = z->zl_slot[j] & 0xe;
				if (bits) {
					if (niche_test(bits)) {
						z->zl_producers_left += z->zl_cnt[j];
						z->zl_producer_total += z->zl_cnt[j];
					} else {
						z->zl_consumers_left += z->zl_cnt[j];
						z->zl_consumer_total += z->zl_cnt[j];
					}
				}
			}
		}
	}
}

VOID eco_build_food_web(n)
BYTE n;
{
	eco_seed_capacity(n);
	eco_roll_flags_all(n);
	eco_assign_all_levels(n);
	eco_calc_group_sizes(n);
	eco_init_slot_counts(n);
	eco_apportion_species(n);
	eco_accumulate_totals(n);
}

VOID eco_summarize_levels(n)
BYTE n;
{
	WORD sf, se;
	BYTE i;
	struct zlife *z;

	se = 0;
	sf = 0;
	for (i = 0; i < n; i++) {
		z = creature_class_ptr(i);
		sf += z->zl_consumer_total;
		se += z->zl_producer_total;
	}
	if (eco_consumer_niches)
		eco_consumer_group_size = sf / eco_consumer_groups + 1;
	if (eco_producer_niches)
		eco_producer_group_size = se / eco_producer_groups + 1;
}

BYTE eco_pick_slot(flag, z)
BYTE flag;
struct zlife *z;
{
	BYTE idx, bits, cnt, ok;

	do {
		idx = rand2(8);
		bits = z->zl_slot[idx] & 0xe;
		cnt = z->zl_cnt[idx];
		if (bits % 4) {
			if (!flag)
				ok = -1;
			else
				ok = 0;
		} else {
			if (flag)
				ok = -1;
			else
				ok = 0;
		}
	} while (!ok || !cnt);
	z->zl_cnt[idx]--;
	return bits;
}

VOID eco_assign_species_slot(flag, sp, nz)
BYTE flag;
struct species *sp;
BYTE nz;
{
	BYTE zone, slot;
	struct zlife *z;

	do {
		zone = rand2(nz);
		z = creature_class_ptr(zone);
		if (flag) {
			if (z->zl_consumers_left)
				slot = eco_pick_slot(flag, z);
			else
				slot = 0;
		} else {
			if (z->zl_producers_left)
				slot = eco_pick_slot(flag, z);
			else
				slot = 0;
		}
	} while (!slot);
	if (flag)
		z->zl_consumers_left--;
	else
		z->zl_producers_left--;
	sp->sp_niche = slot;
	sp->sp_zone = zone;
}
