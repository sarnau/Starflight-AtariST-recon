/*
 * cargo_move.c - moving a creature-derived record to another inventory.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x5B88..0x5CB4.
 *
 *   C:05B88  cargo_move_record  cargo_move_record(from, to, type, item): copy the current record's fields (star location, orbit, position,
 *                               date, value, creature type; the volume word for types other than 8) into a temporary, add a
 *                               record (type, item) to inventory `to` (which sorts it into place), fill its fields from the
 *                               temporary, then delete the original from inventory `from`          (Ghidra: cargo_move_record)
 */
#include "sf.h"
#include "w8_cargo.h"

extern VOID cargo_get_cursor(), cargo_set_cursor(), cargo_select(), cargo_remove_cur();
extern BYTE cargo_add();

VOID cargo_move_record(from, to, type, item)
BYTE from, to, type, item;
{
	struct crec *rec;
	WORD *saved;
	struct crec tmp;
	WORD extra;

	extra = 0;
	cargo_get_cursor(&saved);
	cargo_get_cursor(&rec);
	tmp.f3 = rec->f3;
	tmp.f2 = rec->f2;
	tmp.f4 = rec->f4;
	tmp.f5 = rec->f5;
	tmp.f7 = rec->f7;
	tmp.f6 = rec->f6;
	tmp.f8 = rec->f8;
	tmp.fa = rec->fa;
	tmp.fc = rec->fc;
	if (type != 8)
		extra = rec->fe;
	cargo_select(to);
	cargo_add(type, item, extra);
	cargo_get_cursor(&rec);
	rec->f3 = tmp.f3;
	rec->f2 = tmp.f2;
	rec->f4 = tmp.f4;
	rec->f5 = tmp.f5;
	rec->f7 = tmp.f7;
	rec->f6 = tmp.f6;
	rec->f8 = tmp.f8;
	rec->fa = tmp.fa;
	rec->fc = tmp.fc;
	cargo_select(from);
	cargo_set_cursor(saved);
	cargo_remove_cur();
}
