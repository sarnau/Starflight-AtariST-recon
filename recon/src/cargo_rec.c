/*
 * cargo_rec.c - the current record of the current inventory: type, item, volume, value, and moving the cursor.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x3054..0x343A.  The record cursor is a WORD pointer (the compiled code scales by 2 and the
 * pointer differences are divided by 2), records are packed: type byte, item byte, then per type
 *   1 mineral (2 words: volume), 2 artifact (1 word), 3 message (2 words: date word), 6 creature / 9 specimen (8 words), 8 bio data (7 words).
 *
 *   C:03054  cargo_cur_type       type byte of the current record                          (Ghidra: cargo_cur_type)
 *   C:03064  cargo_type_name      name of the current record's type                        (cargo_type_name)
 *   C:030FE  cargo_cur_item       item byte                                                (cargo_cur_item)
 *   C:03110  cargo_cur_shape      byte +12 for the creature types 6/8/9                    (cargo_cur_shape)
 *   C:03158  cargo_cur_volume     volume in tenths of m^3                                  (cargo_cur_volume)
 *   C:031B2  cargo_cur_value      unit value                                               (cargo_cur_value)
 *   C:03232  cargo_record_end     address after a record of the given type at the cursor   (cargo_record_end)
 *   C:032A4  cargo_set_cursor / C:032B2 cargo_get_cursor / C:032C2 cargo_next / C:032EC cargo_skip_cur / C:03312 cargo_has_more
 *   C:0332C  cargo_find           position the cursor at (type,item) of the sorted list; true on an exact match
 *   C:033B4  cargo_hold_amount    volume of a mineral in the ship's hold, -1 for a non-mineral present, 0 if absent
 *   C:033F0  cargo_prev           step back one record
 *   C:0342C  cargo_set_no_merge  (setter of cargo_merge)
 *
 * Evidence of one source file: cargo_type_name -> cargo_cur_type and cargo_find -> cargo_skip_cur are `bsr.b`.
 */
#include "sf.h"
#include "cargo.h"

extern WORD artifact_attr();	/* item, attribute */
extern WORD mineral_price();	/* item, 0 (C:2914) */
extern VOID cargo_select();

BYTE cargo_cur_type()
{
	return *(BYTE *) cargo_cursor;
}

BYTE *cargo_type_name()
{
	switch (cargo_cur_type()) {
	case 1:
		return "Mineral";
	case 2:
		return "Artifact";
	case 3:
		return "Message";
	case 8:
		return "Bio_Data";
	case 9:
		return "Specimen";
	case 6:
		return "Creature";
	}
}

BYTE cargo_cur_item()
{
	return *((BYTE *) cargo_cursor + 1);
}

WORD cargo_cur_shape()
{
	switch (cargo_cur_type()) {
	case 6:
		return *((BYTE *) cargo_cursor + 12);
	case 9:
		return *((BYTE *) cargo_cursor + 12);
	case 8:
		return *((BYTE *) cargo_cursor + 12);
	default:
		return 0;
	}
}

WORD cargo_cur_volume()
{
	switch (cargo_cur_type()) {
	case 1:
		return cargo_cursor[1];
	case 6:
		return cargo_cursor[7];
	case 9:
		return cargo_cursor[7];
	case 2:
		return artifact_attr(cargo_cur_item(), 1);
	default:
		return 0;
	}
}

WORD cargo_cur_value()
{
	switch (cargo_cur_type()) {
	case 1:
		return mineral_price(cargo_cur_item(), 0);
	case 2:
		return artifact_attr(cargo_cur_item(), 2);
	case 8:
		return cargo_cursor[5];
	case 6:
		return cargo_cursor[5];
	case 9:
		return cargo_cursor[5];
	default:
		return 0;
	}
}

WORD *cargo_record_end(type)
WORD type;
{
	switch (type) {
	case 1:
		return cargo_cursor + 2;
	case 2:
		return cargo_cursor + 1;
	case 3:
		return cargo_cursor + 2;
	case 8:
		return cargo_cursor + 7;
	case 9:
		return cargo_cursor + 8;
	case 6:
		return cargo_cursor + 8;
	}
}

VOID cargo_set_cursor(p)
WORD *p;
{
	cargo_cursor = p;
}

VOID cargo_get_cursor(pp)
WORD **pp;
{
	*pp = cargo_cursor;
}

BYTE cargo_next()
{
	if (cargo_cursor < cargo_end) {
		cargo_cursor = cargo_record_end(cargo_cur_type());
		return -1;
	}
	return 0;
}

VOID cargo_skip_cur()
{
	if (cargo_cursor < cargo_end)
		cargo_cursor = cargo_record_end(*(BYTE *) cargo_cursor);
}

BYTE cargo_has_more()
{
	return cargo_cursor < cargo_end;
}

BYTE cargo_find(type, item)
BYTE type, item;
{
	cargo_rewind();
	while (cargo_cursor < cargo_end && *(BYTE *) cargo_cursor < type)
		cargo_skip_cur();
	if (cargo_cursor >= cargo_end)
		return 0;
	while (cargo_cursor < cargo_end && *((BYTE *) cargo_cursor + 1) < item && *(BYTE *) cargo_cursor == type)
		cargo_skip_cur();
	if (!(cargo_cursor < cargo_end && *(BYTE *) cargo_cursor == type && *((BYTE *) cargo_cursor + 1) <= item))
		return 0;
	return -1;
}

WORD cargo_hold_amount(type, item)
BYTE type, item;
{
	cargo_select(0);
	if (cargo_find(type, item)) {
		if (type == 1)
			return cargo_cur_volume();
		return -1;
	}
	return 0;
}

BYTE cargo_prev()
{
	WORD *old;

	old = cargo_cursor;
	cargo_rewind();
	if (cargo_cursor < old) {
		while (cargo_record_end(cargo_cur_type()) < old)
			cargo_next();
		return -1;
	}
	return 0;
}

VOID cargo_set_no_merge(v)
BYTE v;
{
	cargo_no_merge = v;
}
