/*
 * o2_eco_c.c - clear a species record.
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
	s->sp_00 = 0;
	s->sp_01 = 0;
	s->sp_shape = "";
	s->sp_cover = "";
	s->sp_zone = 0;
	s->sp_size = 0;
	s->sp_niche = 0;
	s->sp_col_lo = 0;
	s->sp_col_hi = 0;
	s->sp_pattern = "";
	s->sp_weapon = "";
	s->sp_armed = 0;
	s->sp_head = "";
	s->sp_headn = 0;
	s->sp_flight = "";
	s->sp_flyclass = 0;
	s->sp_limb = "";
	s->sp_feet = 0;
	s->sp_loco = "";
	s->sp_flying = "";
	s->sp_2f = 0;
	s->sp_30 = 0;
	s->sp_speed = 0;
	s->sp_32 = 0;
	s->sp_33 = 0;
	s->sp_34 = 0;
	s->sp_35 = 0;
	s->sp_36 = 0;
	s->sp_3a = 0;
	s->sp_37 = 0;
	s->sp_3e = 0;
	s->sp_42 = "";
	s->sp_46 = "";
	s->sp_4e = "";
	s->sp_52 = "";
	s->sp_56 = "";
	s->sp_5a = "";
	s->sp_5e = "";
	s->sp_66 = "";
	s->sp_6a = "";
	s->sp_6e = "";
	s->sp_72 = "";
	s->sp_76 = "";
	s->sp_7e = "";
	s->sp_82 = "";
	s->sp_86 = "";
	s->sp_8a = "";
	s->sp_8e = "";
	s->sp_96 = "";
	s->sp_9a = "";
	s->sp_9e = "";
	s->sp_a2 = "";
	s->sp_a6 = "";
	s->sp_38 = 0;
	s->sp_body = "";
	s->sp_name = "";
	s->sp_3c = 0;
}
