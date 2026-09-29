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
#include "creature.h"
#include "gfx.h"
#include "sys.h"
#include "bridge.h"

BYTE creature_gen_body_build();
VOID creature_gen_hit_points();
VOID creature_gen_body_sizeword();
VOID creature_gen_aggression();
VOID creature_gen_stamina();
VOID creature_gen_icon();
VOID creature_gen_height();
VOID creature_gen_float_rating();
VOID creature_gen_part_descriptors();
VOID creature_gen_part_builds();
VOID creature_gen_intelligence();
VOID creature_gen_part_size_words();
VOID creature_gen_part_colours();
VOID creature_gen_body_colour();
BYTE *creature_pick_plant_body(), *creature_pick_animal_body(), *creature_pick_animal_likeness();
BYTE planet_cell_is_midland();

UBYTE ncreatures = 0;			/* D:7A28 */
UBYTE ndeposits = 0;			/* D:7A29 */

BYTE creature_obj_stamina_zero(o)
struct acreobj *o;
{
	return (o->ao_stamina <= 0);
}

BYTE creature_obj_mood_high(o)
struct acreobj *o;
{
	return (o->ao_aggression >= AGGR_HOSTILE);
}

BYTE creature_obj_mode_zero(o)
struct acreobj *o;
{
	return (o->ao_mode == MOVE_WALK);
}

WORD creature_obj_collectable(o)
struct acreobj *o;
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

	if (s->sp_niche & (NICHE_CARPET | NICHE_PRODUCER))
		s->sp_body = creature_pick_plant_body(s);
	else {
		p = creature_pick_animal_body(s);
		if (*p == 0)
			s->sp_body = creature_pick_animal_likeness(s, n);
		else
			s->sp_body = p;
	}
}

VOID creature_generate_all_fields(s)
struct species *s;
{
	BYTE size;

	creature_gen_body_sizeword(s);
	size = creature_gen_body_build(s);
	creature_gen_aggression(s);
	creature_gen_hit_points(s);
	creature_gen_stamina(s);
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
	while (s->sp_variant_last == 0) {
		i--;
		s = creature_species_ptr(i);
	}
	return s;
}

VOID creature_species_instantiate(i, s, base)
WORD i;
struct species *s, *base;
{
	if (!s->sp_generated) {
		if (!s->sp_variant_last && i) {
			s->sp_pattern = base->sp_pattern;
			s->sp_limb = base->sp_limb;
			s->sp_limbn = base->sp_limbn;
			s->sp_loco = base->sp_loco;
			s->sp_flight = base->sp_flight;
			s->sp_flightn = base->sp_flightn;
			s->sp_flying = base->sp_flying;
			s->sp_head = base->sp_head;
			s->sp_headn = base->sp_headn;
			s->sp_col_hi = base->sp_col_hi;
			s->sp_col_lo = base->sp_col_lo;
			s->sp_weapon = base->sp_weapon;
			s->sp_weaponn = base->sp_weaponn;
			s->sp_size = base->sp_size;
			s->sp_speed = base->sp_speed;
		}
		creature_generate_all_fields(s);
		s->sp_generated = -1;
	}
}

VOID creature_obj_init(o, s)
struct acreobj *o;
struct species *s;
{
	o->ao_hp = s->sp_hit_points;
	o->ao_mode = MOVE_WALK;
	o->ao_amount = s->sp_volume;
	o->ao_aggression = s->sp_aggression;
	o->ao_flags = 0;
	o->ao_stamina = s->sp_stamina;
}

VOID creature_spawn_instance(i, acre, yoff, xoff)
WORD i, acre, yoff, xoff;
{
	struct acreobj *o;
	struct species *s;
	WORD x, y;

	setshow(-1);
	x = rand2(48);
	y = rand2(96);
	if (planet_cell_is_midland(y + yoff, x + xoff)) {
		o = creature_record_alloc(acre, -1);
		o->ao_type = OBJ_CREATURE;
		o->ao_kind = i;
		o->ao_x = x;
		o->ao_y = y;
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
	struct zlife *life;
	WORD yoff, xoff, n;

	zone = planet_lat_zone();
	life = creature_zone_ptr(zone);
	creature_box_to_xy(acre, &yoff, &xoff);
	for (i = 0; i < curplanet->pl_nspecies; i++) {
		s = creature_species_ptr(i);
		if (s->sp_zone == zone) {
			n = life->zl_abundance * 3 + 1;
			cnt = rand2(n);
			if (cnt) {
				base = creature_base_species(i);
				creature_species_instantiate(i, s, base);
				for (j = 1; j <= cnt; j++)
					creature_spawn_instance(i, acre, yoff, xoff);
			}
		}
	}
}
