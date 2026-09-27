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

/* an object of an acre (mineral deposit, item, message, ruin, creature ...), 12 bytes, handed out by game_0834c(acre, flag) */
struct aobj {
	BYTE ao_type;		/* 1 mineral, 2 item, 4 special, 5 ruin, 6 creature */
	UBYTE ao_kind;		/* +01 kind / item id / species number */
	UBYTE ao_y;		/* +02 row in the acre (0..47) */
	UBYTE ao_x;		/* +03 column in the acre (0..95) */
	WORD ao_w4;		/* +04 quantity / creature energy */
	BYTE ao_06;
	UBYTE ao_hp;		/* +07 creature hit points */
	BYTE ao_mode;		/* +08 creature mode 0 idle 1 chase 2 flee */
	BYTE ao_stamina;	/* +09 */
	UBYTE ao_mood;		/* +0A */
	UBYTE ao_flags;		/* +0B bit0 attacking, bit2 edge, bit4 busy, bit5 hit, bit6 aware */
};

/* the current planet record (D:A1AC) as O2 sees it */
struct oplan {
	BYTE op_00;
	UBYTE op_01;
	WORD op_02;
	BYTE op_04[4];
	UBYTE op_08;		/* +08 non-zero: the planet can bear life (ecology is generated) */
	UBYTE op_minerals;	/* +09 mineral richness 0..9 */
	UBYTE op_ruinchance;	/* +0A chance of ruins (of the ancient kind) */
	UBYTE op_specchance;	/* +0B chance of special objects */
	BYTE op_0c;
	UBYTE op_comp0;		/* +0D three materials (1..0x16, never 6 unless forced) */
	UBYTE op_comp1;		/* +0E */
	UBYTE op_comp2;		/* +0F */
	BYTE op_zone1;		/* +10 first latitude zone of the planet */
	BYTE op_zone2;		/* +11 last latitude zone */
	BYTE op_12[2];
	WORD op_nspecies;	/* +14 number of species of this planet */
	BYTE op_16[4];
	BYTE op_1a;
	BYTE op_1b;
	BYTE op_orbit;		/* +1C orbit slot */
};

struct ostar {
	UBYTE os_x;
	UBYTE os_y;
};

/* per latitude zone ("level") record of the ecology, game_085ca(i), 0x1C bytes */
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

/* per zone capacity record, game_085e2(i) */
struct zenv {
	BYTE ze_00[8];
	WORD ze_cap;		/* +08 population capacity */
	BYTE ze_id;		/* +0A zone id */
};

/* globals of the creature / TV shot state (data hunk); see notes/w19_data.csv */

/* the current planet record (D:A1AC "curplanet") as the O2 code of w20 uses it; same record as struct planet (w12) / oplan (w19) */
struct wplanet {
	BYTE wp_00;
	UBYTE wp_01;
	WORD wp_temp;		/* +02 temperature basis (orbit distance): /15 and /100 are used for size and flying rolls */
	WORD wp_seed;		/* +04 seed of the private random sequence */
	BYTE wp_06[10];
	UBYTE wp_type;		/* +10 */
	BYTE wp_11;
	BYTE wp_12;
	UBYTE wp_size;		/* +13 size class 1..5 */
	WORD wp_nspecies;	/* +14 number of species */
	BYTE wp_zone;		/* +16 life zone (-1 = none) */
	BYTE wp_17;
	BYTE wp_18;
	BYTE wp_19;
	BYTE wp_1a;
	BYTE wp_1b;
	BYTE wp_orbit;		/* +1C */
};

/* the current star record (D:A1A8 "curstar"): colour letter A B F G K M O at +2 */
struct wstar {
	UBYTE ws_x;
	UBYTE ws_y;
	BYTE ws_color;
};
#endif
