/* artifact.h - one entry of the artifact placement table in the game state block (GS_ARTIFACTS .. GS_ARTIFACTS_END, 8 bytes
 * each): an object lying on a planet -- where the story placed it, or where the player put it down.  A zero galaxy y ends the
 * table.  Users: artifact_table.c, the planet's population (o2_pln_pop.c), putting objects down (o2_planet_obj.c). */
#ifndef ARTIFACT_H
#define ARTIFACT_H
struct artrec {
	UBYTE ar_gy;		/* +0  the star's galaxy y; 0 = end of table */
	UBYTE ar_gx;		/* +1  its galaxy x */
	UBYTE ar_orbit;		/* +2  the planet's orbit */
	UBYTE ar_box;		/* +3  the object-database box (its low 8 bits) */
	BYTE ar_oy;		/* +4  the object's ao_y in the box */
	BYTE ar_ox;		/* +5  low 6 bits: the object's ao_x; AR_BOX8: bit 8 of the box */
	BYTE ar_type;		/* +6  the object's type (OBJ_*) */
	BYTE ar_kind;		/* +7  its kind; + AR_DROPPED for an object the player put down */
};
#define AR_OX		0x3f		/* ar_ox: the object's ao_x */
#define AR_BOX8		0x40		/* ar_ox: bit 8 of the box (AR_BOX8 << 2 = 0x100) */
#define ARTIFAX_RECS	82		/* records in ARTIFAX.DAT */
#define ARTIFACT_SLOTS	87		/* the table in the saved game (gs.artifacts) has room for this many */
#define AR_DROPPED	0x33		/* ar_kind above this: put down by the player (kind + AR_DROPPED), no ruin next to it */

/* functions (moved here from the declarations repeated in the C sources) */
/* artifact_table.c */
extern VOID artifact_table_add(), artifact_table_rewind(), artifact_table_remove();
extern BYTE artifact_table_find_simple();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (globals.c) */
extern struct artrec *artifact_iter;	/* D:92CC */

#endif
