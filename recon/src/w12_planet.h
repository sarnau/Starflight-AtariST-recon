/*
 * w12_planet.h - shared structures of the procedural planet generator (worker w12, C:0xEECC..0x11582).
 *
 * struct planet: the planet record the generator fills in (the game keeps a pointer to the current one in D:A1AC, "curplanet").
 * Offsets are the record offsets used by the code; names come from what the generator does with the fields (see the notes
 * recon/notes/w12.md).  Only the fields the generator touches are named.
 * struct star: the star record (D:A1A8, "curstar"); only the colour letter (A B F G K M O) is used here.
 */
struct planet {
	UBYTE pl_kind;		/* +00 star colour class of the orbit (index of the temperature tables) */
	UBYTE pl_class;		/* +01 planet class 0..5 (selects the atmosphere / hydrosphere rules) */
	WORD pl_temp;		/* +02 temperature; /70 gives the size class base */
	WORD pl_seed;		/* +04 seed of the private random sequence (star position, orbit) */
	WORD pl_key;		/* +06 random non-zero word */
	BYTE pl_moon;		/* +08 non-zero: the world is special (forces a minimum) */
	BYTE pl_mass;		/* +09 rand2(225)+30 */
	BYTE pl_0a;		/* +0A cleared */
	BYTE pl_0b;		/* +0B cleared */
	UBYTE pl_type;		/* +0C planet type 0x12..0x38 */
	BYTE pl_comp0;		/* +0D three material numbers (1..0x16, never 6) */
	BYTE pl_comp1;		/* +0E */
	BYTE pl_comp2;		/* +0F */
	BYTE pl_zone1;		/* +10 temperature/zone class from the star colour and the orbit slot */
	BYTE pl_zone2;		/* +11 second zone class */
	BYTE pl_dens;		/* +12 */
	BYTE pl_size;		/* +13 */
	BYTE pl_14[3];
	BYTE pl_atmos;		/* +17 */
	BYTE pl_hydro;		/* +18 */
	BYTE pl_hydro2;		/* +19 */
	BYTE pl_life;		/* +1A */
	BYTE pl_special;	/* +1B */
	BYTE pl_slot;		/* +1C orbit slot */
};

struct star {
	UBYTE st_x;		/* +00 star position byte (seed) */
	BYTE st_01;
	BYTE st_color;		/* +02 colour letter */
};
