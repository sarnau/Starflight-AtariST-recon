/*
 * o2_eco_clear.c - clear a species record.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x8734..0x89A8 (628 bytes, one function) + 33 inline empty strings + pad.
 *
 *   O2:08734  creature_species_record_clear  all numbers 0, every word field to its own "" string, the fields +3E to NULL
 */
#include "sf.h"
#include "creature.h"

VOID creature_species_record_clear(s)
struct species *s;
{
	s->sp_group_first = 0;
	s->sp_group_last = 0;
	s->sp_shape = "";
	s->sp_cover = "";
	s->sp_zone = 0;
	s->sp_size = 0;
	s->sp_niche = 0;
	s->sp_col_lo = 0;
	s->sp_col_hi = 0;
	s->sp_pattern = "";
	s->sp_weapon = "";
	s->sp_weaponn = 0;
	s->sp_head = "";
	s->sp_headn = 0;
	s->sp_flight = "";
	s->sp_flightn = 0;
	s->sp_limb = "";
	s->sp_limbn = 0;
	s->sp_loco = "";
	s->sp_flying = "";
	s->sp_variant_first = 0;
	s->sp_variant_last = 0;
	s->sp_speed = GAIT_SESSILE;
	s->sp_air_rating = 0;
	s->sp_stamina = 0;
	s->sp_hit_points = 0;
	s->sp_intelligence = 0;
	s->sp_aggression = 0;
	s->sp_height = 0;
	s->sp_volume = 0;
	s->sp_body_build = 0;
	s->sp_head_colour = "";
	s->sp_head_shade = "";
	s->sp_head_form = "";
	s->sp_head_build = "";
	s->sp_head_sizeword = "";
	s->sp_weapon_colour = "";
	s->sp_weapon_shade = "";
	s->sp_weapon_form = "";
	s->sp_weapon_build = "";
	s->sp_weapon_sizeword = "";
	s->sp_flight_colour = "";
	s->sp_flight_shade = "";
	s->sp_flight_form = "";
	s->sp_flight_build = "";
	s->sp_flight_sizeword = "";
	s->sp_limb_colour = "";
	s->sp_limb_shade = "";
	s->sp_limb_form = "";
	s->sp_limb_build = "";
	s->sp_limb_sizeword = "";
	s->sp_body_colour = "";
	s->sp_body_shade = "";
	s->sp_icon = 0;
	s->sp_body = "";
	s->sp_body_sizeword = "";
	s->sp_generated = 0;
}
