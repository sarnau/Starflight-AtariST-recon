/* artifact.h - one entry of the artifact placement table in the game state block (gamestate+0x2a2 .. 0x55a, 8 bytes each,
 * a zero kind byte ends the table).  Users: artifact_table.c.  (Worker w9, formerly w9_artrec.h.) */
#ifndef ARTIFACT_H
#define ARTIFACT_H
struct artrec {
	UBYTE ar_kind;		/* +0  0 = end of table */
	UBYTE ar_x;		/* +1  */
	UBYTE ar_y;		/* +2  */
	UBYTE ar_sub;		/* +3  */
	BYTE ar_obj_y;		/* +4  */
	BYTE ar_flags;		/* +5  bit 6 = high bit of the +3 key (0x100), low 6 bits = an output value */
	BYTE ar_type;		/* +6  */
	BYTE ar_obj_kind;		/* +7  */
};

/* functions (moved here from the declarations repeated in the C sources) */
/* artifact_table.c */
extern VOID artifact_table_add(), artifact_table_rewind();

#endif
