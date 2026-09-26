/*
 * w20_creature.h - role names for the species record in the creature description generator (worker w20, O02.OVL O2:A886..C3C0).
 *
 * The record itself is worker w19's struct species (w19_creature.h; it needs sf.h first).  The generator picks descriptive words
 * ("creature type" strings, each starting with a blank) by random rolls that depend on the niche value (+0xC), the star and the
 * planet; here the fields it fills get their role names.
 */
#ifndef W20_CREATURE_H
#define W20_CREATURE_H
#include "sf.h"
#include "w19_creature.h"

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

#define sp_col_lo	sp_0d		/* colour index, lower */
#define sp_col_hi	sp_0e		/* colour index, upper */
#define sp_armed	sp_0f		/* 1 when the weapon organ is a real weapon */
#define sp_pattern	sp_10		/* surface pattern word (soft, waxy, ...) */
#define sp_weapon	sp_14		/* weapon organ word */
#define sp_head		sp_18		/* head / body part word */
#define sp_flight	sp_1c		/* wing / float sac */
#define sp_headn	sp_20		/* symmetry index / count of the head part */
#define sp_flyclass	sp_21		/* flying class */
#define sp_limb		sp_22		/* limb word: leg tentacle pseudopod cilia */
#define sp_loco		sp_26		/* mobility word: mobile / sessile / walking ... */
#define sp_flying	sp_2a		/* flying / floating word */
#define sp_feet		sp_2e		/* symmetry index of the feet, 0 = none */
#define sp_speed	sp_31		/* movement class (0 sessile, 1 oozing ... 7 walking, 10 leaping) */
#endif
