/*
 * o2_planet_life.c - generating the life of a planet: parts of all species, ecosystem, the latitude listing.
 *
 * Original: O02.OVL code, O2:0xC33A..0xC6AC (882 bytes, string constants in the data segment: +S).  bsr.b: gen_carpet_lifeform ->
 * zone_has_carpet and generate_life -> gen_descriptions, so these functions are one file.
 *
 *   O2:0C33A  zone_has_carpet       a level of the current latitude record has the carpet niche (bit 0)(Ghidra: eco_any_level_flag)
 *   O2:0C394  gen_carpet_lifeform   pl_carpet = rand2(8) (lifeword[]) if a level has the carpet, else -1(planet_set_life_zone)
 *   O2:0C3C0  gen_species_parts    all descriptive parts of one species                                (creature_gen_species_parts)
 *   O2:0C42C  gen_all_species      gen_species_parts for each run of variants (sp_variant_last + 1)    (creature_gen_all_species)
 *   O2:0C47A  gen_shapes_covering  body shape and covering per species group, copied to its variants   (creature_gen_shapes_and_covering)
 *   O2:0C566  gen_descriptions     shapes then parts for all species of the planet   (planet_generate_creature_descriptions)
 *   O2:0C588  generate_life        ecosystem, life zone, message "Auto Sampling Devices Activated."     (planet_generate_life)
 *   O2:0C5B6  list_life_at_latitude  list the species living at the given latitude (5 per page)  ENTRY   (creature_list_life_at_latitude)
 *   O2:0C682  planet_scan_init     "Standby, scanning planet...", seed from the planet, generate life   ENTRY   (planet_scan_init)
 */
#include "creature.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"

extern WORD eco_generate_planet_life();
extern VOID planet_reset_special_count(), creature_print_life_summary();
extern BYTE zone_has_carpet();
extern VOID gen_carpet_lifeform(), gen_species_parts(), gen_all_species(), gen_shapes_covering(), gen_descriptions();
extern VOID gen_size_class(), gen_colour_range(), pick_weapon_organ(), gen_head_count(), pick_flight_organ(), pick_mobility();
extern VOID pick_locomotion(), gen_limb_count(), gen_locomotion(), pick_surface_pattern();
extern char *pick_head_part(), *pick_body_shape(), *pick_covering();

BYTE zone_has_carpet()
{
	BYTE flag;
	WORD n;
	WORD i;
	struct zlife *p;

	flag = 0;
	n = planet_lat_zone();
	p = creature_zone_ptr(n);
	for (i = 0; i < 8; i++)
		flag = ((UBYTE) p->zl_slot[i] & 1) | flag;
	return flag;
}

VOID gen_carpet_lifeform()
{
	if (zone_has_carpet())
		curplanet->pl_carpet = rand2(8);
	else
		curplanet->pl_carpet = -1;
}

VOID gen_species_parts(sp)
struct species *sp;
{
	gen_size_class(sp);
	gen_colour_range(sp);
	pick_weapon_organ(sp);
	sp->sp_head = pick_head_part(sp);
	gen_head_count(sp);
	pick_flight_organ(sp);
	pick_mobility(sp);
	pick_locomotion(sp);
	gen_limb_count(sp);
	gen_locomotion(sp);
	pick_surface_pattern(sp);
}

VOID gen_all_species(n)
WORD n;
{
	struct species *sp;
	WORD save;
	WORD i;

	i = 0;
	while (i <= n) {
		save = i;
		sp = creature_species_ptr(i);
		gen_species_parts(sp);
		i = sp->sp_variant_last + 1;
		if (save == i)
			break;
	}
}

VOID gen_shapes_covering(n)
WORD n;
{
	struct species *sp;
	char *shape;
	char *cover;
	WORD i;
	BYTE k;
	BYTE cnt;

	i = 0;
	while (i <= n) {
		sp = creature_species_ptr(i);
		sp->sp_shape = pick_body_shape(sp->sp_niche);
		sp->sp_cover = pick_covering(sp->sp_niche, sp->sp_shape);
		shape = sp->sp_shape;
		cover = sp->sp_cover;
		cnt = (UBYTE) sp->sp_group_last - (UBYTE) sp->sp_group_first + 1;
		for (k = 1; k <= cnt && k + i < 79; k++) {
			sp = creature_species_ptr(k + i);
			sp->sp_cover = cover;
			sp->sp_shape = shape;
		}
		i += k;
	}
}

VOID gen_descriptions()
{
	gen_shapes_covering(curplanet->pl_nspecies);
	gen_all_species(curplanet->pl_nspecies);
}

VOID generate_life()
{
	curplanet->pl_nspecies = eco_generate_planet_life();
	gen_carpet_lifeform();
	tw_printf("Auto Sampling Devices Activated.\n");
	if (curplanet->pl_nspecies)
		gen_descriptions();
}

VOID list_life_at_latitude(lat)
WORD lat;
{
	struct species *sp;
	struct zlife *p;
	WORD i;
	BYTE shown;
	WORD col;

	p = creature_zone_ptr(lat);
	if (p->zl_habitability > 0) {
		shown = 0;
		i = 0;
		col = 0;
		while (i < curplanet->pl_nspecies) {
			sp = creature_species_ptr(i);
			if (sp->sp_zone == lat) {
				if (!shown) {
					tw_printf("The following types of life exist at this latitude:\n");
					shown = -1;
				}
				if (col >= 5) {
					tw_more();
					tw_clear();
					tw_reset_line_count();
					col = 0;
				}
				tw_printf("\n* ");
				creature_print_life_summary(sp);
				col++;
			}
			i = sp->sp_variant_last + 1;
		}
		if (!shown)
			tw_printf("There is no life on the planet at this latitude.\n");
	} else
		tw_printf("There is no life on the planet at this latitude.\n");
}

VOID planet_scan_init()
{
	tw_printf("Standby, scanning planet...\n");
	timrd();
	rand2seed(curplanet->pl_seed);
	generate_life();
	planet_reset_special_count();
}
