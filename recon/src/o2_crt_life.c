/*
 * o2_crt_life.c - creature object predicates and the creation of the creatures of an acre.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x5534..0x59D4 (1184 bytes, 13 functions).  No strings.
 *
 *   O2:05534  creature_obj_stamina_zero   stamina <= 0
 *   O2:0554E  creature_obj_mood_high      mood >= 0x2e
 *   O2:0556A  creature_obj_mode_zero      mode == 0
 *   O2:05584  creature_obj_collectable    stamina zero or mood not high       (Ghidra: creature_obj_collectable)
 *   O2:055AA  creature_gen_body_words     body word (+AE) from plant / hard surface / animal covering
 *   O2:05610  creature_generate_all_fields  run every field generator for a species
 *   O2:056A2  creature_spawned_count_get  UBYTE counter of creatures spawned
 *   O2:056B0  minerals_deposit_count_get  UBYTE counter of mineral deposits created
 *   O2:056BE  creature_base_species       species record of the first variant (walk back to +30 == 0)
 *   O2:056F6  creature_species_instantiate  copy the base species' fields into a variant and generate it
 *   O2:05804  creature_obj_init           set up the acre object from the species record
 *   O2:05858  creature_spawn_instance     put one creature on a random midland cell of the acre
 *   O2:058F6  creature_spawn_for_acre     spawn the creatures of every species living at the planet's latitude
 */
#include "sf.h"
#include "w19_creature.h"

extern struct oplan *curplanet;

BYTE creature_gen_size_class(), creature_gen_default_name(), creature_gen_aggression(), creature_gen_stat_34();
BYTE creature_gen_stat_33(), creature_gen_float_rating(), creature_gen_icon(), creature_gen_height();
BYTE creature_gen_intelligence(), creature_gen_part_descriptors(), creature_gen_part_builds();
BYTE creature_gen_body_colour(), creature_gen_part_colours(), creature_gen_part_size_words();
BYTE *creature_pick_plant_body(), *creature_pick_hard_surface(), *creature_animal_covering();
BYTE planet_cell_is_midland();
struct species *creature_species_ptr();
struct aobj *creature_record_alloc();
UBYTE *creature_class_ptr();
WORD rand2(), planet_lat_zone();
VOID setshow(), creature_box_to_xy();

UBYTE ncreatures = 0;			/* D:7A28 */
UBYTE ndeposits = 0;			/* D:7A29 */

BYTE creature_obj_stamina_zero(o)
struct aobj *o;
{
	return (o->ao_stamina <= 0);
}

BYTE creature_obj_mood_high(o)
struct aobj *o;
{
	return (o->ao_mood >= 0x2e);
}

BYTE creature_obj_mode_zero(o)
struct aobj *o;
{
	return (o->ao_mode == 0);
}

WORD creature_obj_collectable(o)
struct aobj *o;
{
	if (creature_obj_stamina_zero(o) || !creature_obj_mood_high(o))
		return -1;
	return 0;
}

VOID creature_gen_body_words(s, n)
struct species *s;
BYTE n;
{
	BYTE *p;

	if (s->sp_niche & 3)
		s->sp_body = creature_pick_plant_body(s);
	else {
		p = creature_pick_hard_surface(s);
		if (*p == 0)
			s->sp_body = creature_animal_covering(s, n);
		else
			s->sp_body = p;
	}
}

VOID creature_generate_all_fields(s)
struct species *s;
{
	BYTE size;

	creature_gen_default_name(s);
	size = creature_gen_size_class(s);
	creature_gen_aggression(s);
	creature_gen_stat_34(s);
	creature_gen_stat_33(s);
	creature_gen_float_rating(s);
	creature_gen_icon(s);
	creature_gen_height(s);
	creature_gen_intelligence(s);
	creature_gen_part_descriptors(s);
	creature_gen_body_words(s, size);
	creature_gen_part_builds(s);
	creature_gen_body_colour(s);
	creature_gen_part_colours(s);
	creature_gen_part_size_words(s);
}

UBYTE creature_spawned_count_get()
{
	return ncreatures;
}

UBYTE minerals_deposit_count_get()
{
	return ndeposits;
}

struct species *creature_base_species(i)
WORD i;
{
	struct species *s;

	s = creature_species_ptr(i);
	while (s->sp_30 == 0) {
		i--;
		s = creature_species_ptr(i);
	}
	return s;
}

VOID creature_species_instantiate(i, s, base)
WORD i;
struct species *s, *base;
{
	if (!s->sp_3c) {
		if (!s->sp_30 && i) {
			s->sp_10 = base->sp_10;
			s->sp_22 = base->sp_22;
			s->sp_2e = base->sp_2e;
			s->sp_26 = base->sp_26;
			s->sp_1c = base->sp_1c;
			s->sp_21 = base->sp_21;
			s->sp_2a = base->sp_2a;
			s->sp_18 = base->sp_18;
			s->sp_20 = base->sp_20;
			s->sp_0e = base->sp_0e;
			s->sp_0d = base->sp_0d;
			s->sp_14 = base->sp_14;
			s->sp_0f = base->sp_0f;
			s->sp_size = base->sp_size;
			s->sp_31 = base->sp_31;
		}
		creature_generate_all_fields(s);
		s->sp_3c = -1;
	}
}

VOID creature_obj_init(o, s)
struct aobj *o;
struct species *s;
{
	o->ao_hp = s->sp_34;
	o->ao_mode = 0;
	o->ao_w4 = s->sp_37;
	o->ao_mood = s->sp_36;
	o->ao_flags = 0;
	o->ao_stamina = s->sp_33;
}

VOID creature_spawn_instance(i, acre, xoff, yoff)
WORD i, acre, xoff, yoff;
{
	struct aobj *o;
	struct species *s;
	WORD y, x;

	setshow(-1);
	y = rand2(0x30);
	x = rand2(0x60);
	if (planet_cell_is_midland(x + xoff, y + yoff)) {
		o = creature_record_alloc(acre, -1);
		o->ao_type = 6;
		o->ao_kind = i;
		o->ao_y = y;
		o->ao_x = x;
		s = creature_species_ptr(i);
		creature_obj_init(o, s);
		ncreatures++;
	}
}

VOID creature_spawn_for_acre(acre)
WORD acre;
{
	WORD zone, j, i, cnt;
	struct species *s, *base;
	UBYTE *life;
	WORD xoff, yoff, n;

	zone = planet_lat_zone();
	life = creature_class_ptr(zone);
	creature_box_to_xy(acre, &xoff, &yoff);
	for (i = 0; i < curplanet->op_nspecies; i++) {
		s = creature_species_ptr(i);
		if (s->sp_zone == zone) {
			n = life[0x1a] * 3 + 1;
			cnt = rand2(n);
			if (cnt) {
				base = creature_base_species(i);
				creature_species_instantiate(i, s, base);
				for (j = 1; j <= cnt; j++)
					creature_spawn_instance(i, acre, xoff, yoff);
			}
		}
	}
}
