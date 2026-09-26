/*
 * cargo_edit.c - inserting and deleting records of the current inventory.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x343A..0x370C.
 *
 *   C:0343A  cargo_get_flag_1285  the flag cargo_add consults for minerals (whether a new mineral record is made instead of merging)  (Ghidra: same)
 *   C:03448  cargo_add            add (type, item, qty) to the current inventory: merge into an existing mineral record or insert
 *                                 a new one in sorted place; fails (0) when the buffer is full; returns -1                          (cargo_add)
 *   C:0360C  cargo_remove_cur     delete the current record, close the gap, subtract its volume                                      (cargo_remove_cur)
 *   C:036C0  cargo_remove_volume  take a volume from the current mineral record; the record goes when all is taken                   (cargo_remove_volume)
 *
 * cargo_add -> cargo_get_flag_1285 is a `bsr.b` (same file as its caller).
 */
#include "sf.h"
#include "w8_cargo.h"

extern BYTE cargo_cur_type();
extern WORD cargo_cur_volume();
extern WORD artifact_attr();
extern BYTE cargo_find();
extern WORD *cargo_record_end();
extern VOID cargo_get_cursor(), memmove_src2dest();

BYTE cargo_get_flag_1285()
{
	return cargo_merge;
}

BYTE cargo_add(type, item, qty)
BYTE type, item;
WORD qty;
{
	WORD vol, n;

	if (type == 1 && qty == 0 && cargo_cur != 1)
		return 0;
	vol = 0;
	if (!cargo_find(type, item) || (type != 1 && type != 3) || (type == 1 && cargo_get_flag_1285())) {
		n = cargo_record_end(type) - cargo_cursor;
		if (cargo_end + n > cargo_inv[cargo_cur] + *cargo_inv[cargo_cur] + 3)
			return 0;
		memmove_src2dest(cargo_cursor, cargo_record_end(type), (cargo_end - cargo_cursor) * 2);
		*(BYTE *) cargo_cursor = type;
		*((BYTE *) cargo_cursor + 1) = item;
		switch (cargo_cur_type()) {
		case 1:
			vol = qty;
			cargo_cursor[1] = qty;
			break;
		case 2:
			vol = artifact_attr(item, 1);
			break;
		case 3:
			cargo_cursor[1] = qty;
			break;
		case 9:
			vol = qty;
			cargo_cursor[7] = qty;
			break;
		}
		cargo_end += n;
		cargo_inv[cargo_cur][1] += n;
	} else {
		if (type == 1)
			cargo_cursor[1] += vol = qty;
	}
	cargo_inv[cargo_cur][2] += vol;
	return -1;
}

VOID cargo_remove_cur()
{
	cargo_inv[cargo_cur][2] -= cargo_cur_volume();
	cargo_end += cargo_cursor - cargo_record_end(cargo_cur_type());
	cargo_inv[cargo_cur][1] += cargo_cursor - cargo_record_end(cargo_cur_type());
	memmove_src2dest(cargo_record_end(cargo_cur_type()), cargo_cursor, (cargo_end - cargo_cursor) * 2);
}

VOID cargo_remove_volume(vol)
WORD vol;
{
	WORD *p;

	cargo_get_cursor(&p);
	if (vol >= p[1])
		cargo_remove_cur();
	else {
		p[1] -= vol;
		cargo_inv[cargo_cur][2] -= vol;
	}
}
