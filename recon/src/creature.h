/*
 * creature.h - the records of the overlay O2 creature / ecology / planet population code (O2:53A8..C3C0).
 * Layouts are inferred from the offsets the code uses.  Merged from the headers of the two workers who reconstructed this code:
 * w19 (ecology, population, O2:53A8..A688: w19_creature.h) and w20 (the creature description generator, O2:A886..C3C0:
 * w20_creature.h, which named w19's species fields by macros).  Field names are role names where the code shows the role, else
 * <prefix>_<hex offset>.  See notes/w19.md, notes/w20.md.
 */
#ifndef CREATURE_H
#define CREATURE_H
#include "sf.h"
#include "planet.h"			/* struct planet, struct star, struct acreobj */

/* the species record, 0xB6 bytes, kept by the resident program (game_085b6(i) returns a pointer to species i).
   The pointer fields are text words for the description (all reset to "" by creature_species_record_clear). */
struct species {
	BYTE sp_00;
	BYTE sp_01;
	BYTE *sp_shape;		/* +02 symmetry word ("bilateral", "radial" ...) */
	BYTE *sp_cover;		/* +06 covering ("scales", "feathery", "fur", "mucousy", "skin" ...) */
	UBYTE sp_zone;		/* +0A latitude zone the species lives in */
	UBYTE sp_size;		/* +0B size class */
	BYTE sp_niche;		/* +0C niche bits (plant 1/2, animal ...) */
	BYTE sp_col_lo;		/* +0D colour index, lower */
	BYTE sp_col_hi;		/* +0E colour index, upper */
	UBYTE sp_armed;		/* +0F 1 when the weapon organ is a real weapon (w19 read it as the number of parts of the fourth kind) */
	BYTE *sp_pattern;	/* +10 surface pattern word ("soft", "waxy" ...) */
	BYTE *sp_weapon;	/* +14 weapon organ word */
	BYTE *sp_head;		/* +18 head / body part word */
	BYTE *sp_flight;	/* +1C wing / float sac word */
	UBYTE sp_headn;		/* +20 symmetry index / count of the head part +18 */
	UBYTE sp_flyclass;	/* +21 flying class (count of the part +1C) */
	BYTE *sp_limb;		/* +22 limb word ("leg", "feet", "tentacle", "pseudopod", "cilia" ...) */
	BYTE *sp_loco;		/* +26 locomotion word ("mobile", "sessile", "walking" ...) */
	BYTE *sp_flying;	/* +2A movement words (" flying", " floating") */
	UBYTE sp_feet;		/* +2E symmetry index of the feet / count of the limbs +22, 0 = none */
	BYTE sp_2f;
	UBYTE sp_30;		/* +30 variant index (non-zero: variant of the previous base species) */
	BYTE sp_speed;		/* +31 movement class (0 sessile, 1 oozing ... 7 walking, 10 leaping) */
	BYTE sp_32;
	UBYTE sp_33;		/* +33 stamina */
	UBYTE sp_34;		/* +34 hit points */
	UBYTE sp_35;		/* +35 intelligence */
	UBYTE sp_36;		/* +36 aggression */
	UBYTE sp_37;
	BYTE sp_38;
	WORD sp_3a;
	BYTE sp_3c;		/* +3C set once the fields are generated */
	BYTE sp_3d;
	BYTE *sp_3e;		/* +3E build word ("thick", "squat" ...) */
	BYTE *sp_42;
	BYTE *sp_46;
	BYTE sp_4a[4];
	BYTE *sp_4e;
	BYTE *sp_52;
	BYTE *sp_56;
	BYTE *sp_5a;
	BYTE *sp_5e;
	BYTE sp_62[4];
	BYTE *sp_66;
	BYTE *sp_6a;
	BYTE *sp_6e;
	BYTE *sp_72;
	BYTE *sp_76;
	BYTE sp_7a[4];
	BYTE *sp_7e;
	BYTE *sp_82;
	BYTE *sp_86;
	BYTE *sp_8a;
	BYTE *sp_8e;
	BYTE sp_92[4];
	BYTE *sp_96;
	BYTE *sp_9a;
	BYTE *sp_9e;
	BYTE *sp_a2;
	BYTE *sp_a6;
	BYTE sp_aa[4];
	BYTE *sp_body;		/* +AE chosen body word */
	BYTE *sp_name;		/* +B2 species name */
};

/* per latitude zone ("level") record of the ecology, creature_class_ptr(i), 0x1C bytes */
struct zlife {
	WORD zl_pop;		/* +00 base niche quality of the zone (> 0: the zone is inhabited) */
	BYTE zl_slot[8];	/* +02 niche id of each slot (0 = free) */
	BYTE zl_fa;		/* +0A */
	BYTE zl_fb;		/* +0B */
	BYTE zl_fc;		/* +0C */
	BYTE zl_fd;		/* +0D */
	UBYTE zl_tote;		/* +0E */
	UBYTE zl_totf;		/* +0F */
	BYTE zl_tot10;		/* +10 */
	BYTE zl_tot11;		/* +11 */
	BYTE zl_cnt[8];		/* +12 count of species per slot */
	UBYTE zl_nspec;		/* +1A number of individuals scale of the zone */
};

/* per zone capacity record, creature_class_aux_ptr(i) */
struct zenv {
	BYTE ze_00[8];
	WORD ze_cap;		/* +08 population capacity */
	BYTE ze_id;		/* +0A zone id */
};

/* globals of the creature / TV shot state (data hunk); see notes/w19_data.csv */

#endif
