/*
 * cargo_name.c - the display name of the current cargo record, and the names of the four inventories.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x370C..0x382A (data: invname[] at D:0FFA, its strings follow the function).
 *
 *   C:0370C  cargo_cur_name  mineral / artifact name; message: its date as dd-mm-yy; creature, specimen, bio data: the body-type name
 *                            (Ghidra: cargo_cur_name)
 */
#include "sf.h"
#include "w8_cargo.h"

extern BYTE *mineral_name();	/* C:28FA */
extern BYTE *artifact_name();	/* C:2C6E */
extern VOID date_decode();	/* C:12A2 game_date_decode: day number -> year, month, day */
extern BYTE cargo_cur_type(), cargo_cur_item();
extern WORD cargo_cur_shape();
extern BYTE *creature_type_name();
extern WORD sprintf();
extern BYTE cargo_datebuf[];	/* D:9284 */

BYTE *cargo_cur_name()
{
	WORD year, month, day;

	switch (cargo_cur_type()) {
	case 1:
		return mineral_name(cargo_cur_item());
	case 2:
		return artifact_name(cargo_cur_item());
	case 3:
		date_decode(cargo_cursor[1], &year, &month, &day);
		sprintf(cargo_datebuf, "%02d-%02d-%2d", day, month, year);
		return cargo_datebuf;
	case 8:
		return creature_type_name(cargo_cur_shape());
	case 6:
		return creature_type_name(cargo_cur_shape());
	case 9:
		return creature_type_name(cargo_cur_shape());
	default:
		return "Unknown";
	}
}

BYTE *invname[] = {
	"Ship's Hold", "Starport", "Debris", "Terrain Vehicle", "Planet Surface"
};
