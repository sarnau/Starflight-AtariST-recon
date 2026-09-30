/*
 * creature.h - the records of the overlay O2 creature / ecology / planet population code (O2:53A8..C3C0).
 * Layouts are inferred from the offsets the code uses: the ecology and population (O2:53A8..A688) and the creature
 * description generator (O2:A886..C3C0).  Field names are role names where the code shows the role, else <prefix>_<hex offset>.
 */
#ifndef CREATURE_H
#define CREATURE_H
#include "sf.h"
#include "planet.h"			/* struct planet, struct star, struct boxobj */

/* the species record, 0xB6 bytes, kept by the resident program (creature_species_ptr(i) returns a pointer to species i).
   The pointer fields are text words for the description (all reset to "" by creature_species_record_clear). */
struct species {
	BYTE sp_group_first;	/* +00 index of the first species of its group (shape and covering are shared across the group) */
	BYTE sp_group_last;	/* +01 index of the last species of the group */
	BYTE *sp_shape;		/* +02 symmetry word ("bilateral", "radial" ...) */
	BYTE *sp_cover;		/* +06 covering ("scales", "feathery", "fur", "mucousy", "skin" ...) */
	UBYTE sp_zone;		/* +0A latitude zone the species lives in */
	UBYTE sp_size;		/* +0B size class */
	BYTE sp_niche;		/* +0C niche, NICHE_* bits (nichetbl[niche >> 1]); NICHE_PRODUCER: a plant */
	BYTE sp_col_lo;		/* +0D colour index, lower */
	BYTE sp_col_hi;		/* +0E colour index, upper */
	UBYTE sp_weaponn;	/* +0F how many of the weapon organ the description names: 1 ("a stinger"), 0 an
				   uncounted plural ("claws") */
	BYTE *sp_pattern;	/* +10 surface pattern word ("soft", "waxy" ...) */
	BYTE *sp_weapon;	/* +14 weapon organ word */
	BYTE *sp_head;		/* +18 head / body part word */
	BYTE *sp_flight;	/* +1C wing / float sac word */
	UBYTE sp_headn;		/* +20 how many of the head part +18 (pick_part_count; 255 "many") */
	UBYTE sp_flightn;	/* +21 how many of the flight organ +1C (2 or 4 wings, 1 float sac) */
	BYTE *sp_limb;		/* +22 limb word ("leg", "feet", "tentacle", "pseudopod", "cilia" ...) */
	BYTE *sp_loco;		/* +26 locomotion word ("mobile", "sessile", "walking" ...) */
	BYTE *sp_flying;	/* +2A movement words (" flying", " floating") */
	UBYTE sp_limbn;		/* +2E how many of the limb +22 (pick_part_count; 255 "many"), 0 none */
	BYTE sp_variant_first;	/* +2F own index at the start of its variant run (never read) */
	UBYTE sp_variant_last;	/* +30 last species index of this base's variant run (0 on variant records) */
	BYTE sp_speed;		/* +31 movement class, GAIT_* (GAIT_SESSILE: never moves) */
	BYTE sp_air_rating;	/* +32 5 floating, 10 flying, 0 none (never read) */
	UBYTE sp_stamina;	/* +33 stamina (regeneration cap of ao_stamina) */
	UBYTE sp_hit_points;	/* +34 hit points */
	UBYTE sp_intelligence;	/* +35 "INTELLIGENCE ANALOG" */
	UBYTE sp_aggression;	/* +36 aggression (the object's ao_aggression) */
	UBYTE sp_volume;	/* +37 build index, then max(1, height / build): the specimen's cargo volume */
	BYTE sp_icon;		/* +38 its icon in ICONS.TLB, IC_PLANT_LARGE .. IC_IRREGULAR_LIMBS (tiles.h) */
	WORD sp_height;		/* +3A height in cm */
	BYTE sp_generated;	/* +3C set once the fields are generated */
	BYTE sp_pad_generated;	/* +3D alignment */
	BYTE *sp_body_build;	/* +3E whole-body build word (" flattened" .. " delicate") */
	/* +42..+B6: five repeats of a 0x18-byte group of description words for the head part, the weapon, the flight organ, the
	   limbs and the body: colour, shade (or glow), 4 spare bytes, form, build, size word; a description prints size word,
	   build, shade, colour, form, then the part word itself (the body's form is sp_body) */
	BYTE *sp_head_colour;	/* +42 */
	BYTE *sp_head_shade;
	BYTE sp_spare_head[4];
	BYTE *sp_head_form;
	BYTE *sp_head_build;
	BYTE *sp_head_sizeword;
	BYTE *sp_weapon_colour;	/* +5A */
	BYTE *sp_weapon_shade;
	BYTE sp_spare_weapon[4];
	BYTE *sp_weapon_form;
	BYTE *sp_weapon_build;
	BYTE *sp_weapon_sizeword;
	BYTE *sp_flight_colour;	/* +72 */
	BYTE *sp_flight_shade;
	BYTE sp_spare_flight[4];
	BYTE *sp_flight_form;
	BYTE *sp_flight_build;	/* +82 only ever cleared to "" (no build word for the flight organ) */
	BYTE *sp_flight_sizeword;
	BYTE *sp_limb_colour;	/* +8A */
	BYTE *sp_limb_shade;
	BYTE sp_spare_limb[4];
	BYTE *sp_limb_form;
	BYTE *sp_limb_build;
	BYTE *sp_limb_sizeword;
	BYTE *sp_body_colour;	/* +A2 cg_colour[sp_col_lo..sp_col_hi] */
	BYTE *sp_body_shade;
	BYTE sp_spare_body[4];
	BYTE *sp_body;		/* +AE chosen body word */
	BYTE *sp_body_sizeword;	/* +B2 the size word of the description (" tiny" .. " gargantuan") */
};

#define NSLOTS		8		/* the niche slots of a latitude zone (zl_slot, zl_cnt) */
#define NZONES		6		/* latitude zone records in the arena (struct zlife, struct zenv) */
#define NSPECIES	79		/* species records in the arena */

/* creaturename[] (names.c): the body type of a creature, specimen or bio data record (cc_species; o2_creature_idx.c) */
#define CT_NOTHING	0	/* also the result of an unknown word */
#define CT_AMORPHOUS	1
#define CT_IRREGULAR	2
#define CT_SPHERICAL	3
#define CT_RADIAL	4
#define CT_BILATERAL	5
#define CT_AMOEBOID	6	/* never produced */
#define CT_TREE		7
#define CT_BALLOON	8
#define CT_ANTELOPE	9
#define CT_BIRD		10
#define CT_DINOSAUR	11
#define CT_HUMANOID	12
#define CT_INSECTOID	13
#define CT_PLANT	14	/* also every bilateral plant */
#define CT_BEAR		15
#define CT_REPTILIAN	16
#define CT_RODENT	17
#define CT_SLUG		18
#define CT_SNAIL	19
#define CT_SNAKE	20
#define CT_SPIDER	21
#define CT_TURTLE	22
#define CT_ROCK		23
#define CT_FUNGOID	24
#define CT_EWOK		25	/* "Ewok-like": never produced */
#define CT_STARFISH	26
#define CT_ANEMONE	27

#define BOX_UNIT_BYTES	6		/* the unit of the object records: a record takes one, a creature two (struct boxobj) */
#define BOX_BITMAP_BYTES (NBOXES / 8)	/* box_bitmap: a bit per box */
#define BOX_UNITS	2000		/* the object records' area in 6-byte units; a creature takes two, so it is full from
					   BOX_UNITS - 1 units on */
#define DESCTEXT_SIZE	500		/* desctext, the description buffer after the species */

/* niches (sp_niche, zl_slot): bit sets.  A species' niche is even; nichetbl[niche >> 1] names it */
#define NICHE_CARPET	1		/* a zone slot's bit 0: the carpet lifeform (species niches have it cleared) */
#define NICHE_PRODUCER	2		/* the plant bit */
#define NICHE_HERBIVORE	4
#define NICHE_HERB_PRODUCER 6		/* " herbivorous producer" (producer | herbivore) */
#define NICHE_CARNIVORE	8
#define NICHE_CARN_PRODUCER 10		/* " carnivorous producer" (producer | carnivore) */
#define NICHE_OMNIVORE	12		/* herbivore | carnivore */
#define NICHE_OMNI_PRODUCER 14		/* " omnivorous producer" (all three) */
#define NICHE_SPECIES	(NICHE_PRODUCER | NICHE_HERBIVORE | NICHE_CARNIVORE)	/* the bits of a species' niche (not
										   NICHE_CARPET) */

/* sp_speed, the movement class; each goes with the locomotion word sp_loco (o2_cg_gait.c).  0 never moves */
#define GAIT_SESSILE		0
#define GAIT_OOZING		1
#define GAIT_CREEPING	2
#define GAIT_SLITHERING	3
#define GAIT_CRAWLING	4
#define GAIT_ROLLING		5
#define GAIT_MOVING		6
#define GAIT_WALKING		7
#define GAIT_HOPPING		8
#define GAIT_JUMPING		9
#define GAIT_LEAPING		10

/* the thresholds of the creature AI on sp_intelligence and on the current aggression (0..99, the scan's ANALOG values) */
#define INT_DUMB	31		/* intelligence up to this: does not notice a nearby laser shot */
#define INT_SMART	46		/* from this: notices the TV within 5 cells and walks around water */
#define AGGR_FEARFUL	30		/* aggression up to this: flees */
#define AGGR_HOSTILE	46		/* from this: attacks, and cannot be captured unless stunned */
#define AGGR_ENRAGED	86		/* from this: enraged, up to three attack rounds */

/* per latitude zone ("level") record of the ecology, creature_zone_ptr(i), 0x1C bytes */
struct zlife {
	WORD zl_habitability;	/* +00 habitability by temperature (-100 subfreezing .. 70 .. -100 furnace); > 0 inhabited */
	BYTE zl_slot[NSLOTS];	/* +02 niche id of each slot (0 = free) */
	BYTE zl_has_carpet;	/* +0A niche bit 1: a carpet lifeform (always when the capacity is below 15) */
	BYTE zl_has_producers;	/* +0B niche bit 2 */
	BYTE zl_has_herbivores;	/* +0C niche bit 4 */
	BYTE zl_has_carnivores;	/* +0D niche bit 8, only with herbivores */
	UBYTE zl_producer_total;		/* +0E */
	UBYTE zl_consumer_total;		/* +0F */
	BYTE zl_producers_left;	/* +10 producer slots still to fill (counts down) */
	BYTE zl_consumers_left;	/* +11 consumer slots still to fill (counts down) */
	BYTE zl_cnt[NSLOTS];	/* +12 count of species per slot */
	UBYTE zl_abundance;	/* +1A variants per slot, then how many creatures spawn: rand(3n + 1) per species and box */
};

/* per zone capacity record, creature_zone_env_ptr(i) */
struct zenv {
	BYTE ze_spare[8];	/* +00 never used */
	WORD ze_cap;		/* +08 population capacity */
	BYTE ze_temp;		/* +0A temperature class of the zone (tempname_planet[]): pl_temp_hot - i */
};

/* globals of the creature / TV shot state (data hunk); see notes/w19_data.csv */


/* functions (moved here from the declarations repeated in the C sources) */
/* creature_db.c */
extern VOID creature_record_delete(), creature_box_to_xy(), creature_box_mark();
extern struct boxobj *creature_record_alloc(), *creature_box_first(), *creature_record_next();
extern BYTE creature_box_more(), creature_box_is_marked();
extern BYTE creature_box_from_xy();
extern struct species *creature_species_ptr();
extern struct zlife *creature_zone_ptr();
extern struct zenv *creature_zone_env_ptr();
/* o2_ai_act.c */
extern BYTE creature_in_active_range();
extern VOID creature_apply_weapon_effects(), creature_ai_update();
/* o2_ai_move.c */
extern WORD creature_attack_rounds(), creature_attack_strength();
extern VOID creature_hp_decrease(), creature_stamina_decrease(), creature_stamina_regen(), creature_flee_step(),
	creature_approach_step(), creature_wander_step();
extern BYTE creature_attack_hit_test();
/* o2_ai_pred.c */
extern VOID creature_obj_clear_moved(), creature_kill(), creature_provoke(), creature_calm(), creature_set_walking(),
	creature_set_flying(), creature_set_floating(), creature_obj_set_moved(), tv_set_target_cell(), tv_set_shot_flags();
extern BYTE creature_obj_walks(), creature_is_enraged(), creature_adjacent_to_tv(), creature_has_hp(), creature_near_shot(),
	creature_hit_by_laser(), creature_hit_by_stunner(), creature_has_hp_b(), creature_has_stamina(), creature_is_fearful(),
	creature_is_hostile(), creature_species_smart(), creature_species_speed(), creature_stamina_depleted(),
	creature_species_can_fly(), creature_species_can_float(), creature_species_is_plant(), creature_roll_take_off(),
	creature_roll_take_off_b(), creature_obj_attacking_b(), creature_roll_10pct(), creature_roll_10pct_b(),
	creature_notices_tv(), creature_within3_of_tv(), creature_species_aggressive(), tv_shot_is_laser(),
	creature_obj_attacking(), creature_obj_wandering(), creature_obj_moved();
/* o2_cg_body.c */
extern BYTE niche_is_plant();
extern BYTE *pick_body_shape(), *pick_covering();
/* o2_cg_descr.c */
extern VOID creature_gen_part_descriptors();
/* o2_cg_gait.c */
extern VOID gen_locomotion();
/* o2_cg_gen.c */
extern BYTE creature_gen_body_build();
extern VOID creature_gen_hit_points(), creature_gen_aggression(), creature_gen_stamina(), creature_gen_icon(),
	creature_gen_float_rating(), creature_gen_part_builds(), creature_gen_part_colours(), creature_gen_body_colour();
/* o2_cg_height.c */
extern VOID creature_gen_body_sizeword(), creature_gen_height(), creature_gen_intelligence(), creature_gen_part_size_words();
/* o2_cg_limbs.c */
extern VOID pick_flight_organ(), pick_mobility(), pick_limb_type();
/* o2_cg_pick.c */
extern BYTE *creature_pick_plant_body(), *creature_pick_animal_body();
/* o2_cg_size.c */
extern VOID gen_size_class(), gen_colour_range();
/* o2_cg_surface.c */
extern VOID gen_limb_count(), pick_surface_pattern();
/* o2_creature_ai.c */
extern BYTE creature_ai_tick_neighbourhood();
extern VOID tv_resolve_shot_at_target();
/* o2_creature_cd.c */
extern VOID roll_flyer(), pick_weapon_organ(), gen_head_count();
extern WORD pick_part_count();
#define PARTS_MANY	0x7fff		/* pick_part_count: "many" (255 in the UBYTE sp_headn / sp_limbn) */
extern BYTE *pick_head_part();
/* o2_creature_idx.c */
extern WORD creature_specimen_mass(), creature_species_kind_index();
/* o2_crt_cover.c */
extern BYTE *creature_pick_animal_likeness();
/* o2_crt_life.c */
extern VOID creature_spawn_for_box();
extern BYTE creature_obj_mode_zero();
extern BYTE creature_obj_collectable();
/* o2_desc_life.c */
extern VOID creature_print_life_summary();
/* o2_desc_look.c */
extern VOID creature_msg_attacking(), creature_msg_misses(), tv_scan_describe(), tv_look_describe();
/* o2_desc_species.c */
extern BYTE *creature_describe_species();
/* o2_desc_words.c */
extern BYTE creature_part_needs_no_s(), creature_weapon_uncounted(), creature_part_is_single(), creature_cover_is_mass_noun();
extern VOID desc_append_plural_s(), desc_append_separator(), desc_append_part(), desc_append_count(), desc_article_upper(),
	desc_article_lower();
/* o2_eco_clear.c */
extern VOID creature_species_record_clear();
/* o2_eco_gen.c */
extern WORD eco_generate_planet_life();
/* o2_eco_slots.c */
extern VOID eco_build_food_web(), eco_calc_group_sizes(), eco_assign_species_niche();
/* o2_eco_species.c */
extern VOID eco_generate_species();
/* o2_eco_zones.c */
extern VOID eco_reset_levels(), eco_seed_capacity(), eco_roll_flags_all(), eco_assign_all_levels();

/* variables (moved here from the declarations repeated in the C sources) */
/* o2_cg_gen.c */
extern BYTE *cg_sizeword[];		/* D:666C */
/* o2_crt_life.c */
extern UBYTE ndeposits;
/* o2_desc_look.c */
extern BYTE *nichetbl[];
/* o2_desc_words.c */
#define NADJ		20		/* the slang adjectives of adjtbl[] */
extern BYTE *adjtbl[NADJ];
/* o2_eco_zones.c */
extern WORD eco_consumer_group_size;
extern WORD eco_consumer_groups;
extern WORD eco_consumer_niches;
extern WORD eco_producer_group_size;
extern WORD eco_producer_groups;
extern WORD eco_producer_niches;
extern WORD nspecies;
/* uninitialised (globals.c) */
extern WORD crr;
extern WORD crc;
extern WORD cur_box;		/* D:A15C */
extern struct boxobj *curobj;		/* D:A15E */
extern struct species *cursp;		/* D:A162 */
extern BYTE *desctext;		/* D:BEAA */
extern WORD nbbox1;
extern WORD nbbox2;
extern WORD nbbox3;
extern WORD nbleft1;
extern WORD nbleft2;
extern WORD nbleft3;
extern WORD shotr;
extern WORD shotc;
extern WORD tvr;
extern WORD tvc;
extern UBYTE *creature_zone_tab;	/* D:92D2 */
extern UBYTE *creature_zone_env_tab;		/* D:92D6 */
extern UBYTE *creature_species;		/* D:92DA */
extern BYTE *box_bitmap;		/* D:92DE */
extern WORD *box_index;			/* D:92E2 */
extern UBYTE *box_records;		/* D:92E6 */
extern UBYTE *box_end;			/* D:92EA */
extern WORD nbbox0;

#endif
