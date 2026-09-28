/*
 * cargo.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: cargo_inv, cargo_rec, cargo_edit, cargo_name.
 */
#include "sf.h"
#include "cargo.h"
#include "gs.h"
#include "sys.h"

/*
 * cargo_inv: the cargo inventory buffers: creation, selection and the sizes.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x2ECA..0x3054.
 *
 *   C:02ECA  creature_type_name   body-type name of a creature type (table D:0F8A)   (Ghidra: creature_type_name)
 *   C:02EE4  cargo_init_holds     allocate the ship-hold (0x5EC) and starport-depot (0x56C) buffers in the game state (cargo_init_holds)
 *   C:02F06  cargo_init_buffers   set up inventories 2 and 3 in caller buffers (ptr, size, ptr, size)                  (cargo_init_buffers)
 *   C:02F76  game_noop_hook       empty                                                                                (game_noop_hook_2f76)
 *   C:02F7E  cargo_rewind         cursor to the first record of the current inventory                                  (cargo_rewind)
 *   C:02F9E  cargo_select         make an (allocated) inventory the current one, cursor and end pointer                (cargo_select)
 *   C:02FE6  cargo_used_volume_cur  used volume of the current inventory                                               (cargo_used_volume_cur)
 *   C:03004  cargo_used_volume    used volume of inventory n                                                           (cargo_used_volume)
 *   C:03022  cargo_free_ship_hold free volume of the ship's hold: 500 per pod + 500                                    (cargo_free_ship_hold)
 *   C:03040  cargo_free_tv        free volume of the terrain vehicle: 500                                              (cargo_free_tv)
 *
 * Layout of the inventories: cargo.h.  cargo_rewind is reached from cargo_select with `bsr.b`: same source file.
 */
extern BYTE *creaturename[];

BYTE *creature_type_name(n)
WORD n;
{
	return creaturename[n];
}

VOID cargo_init_holds()
{
	cargo_inv[INV_HOLD] = (WORD *) game_state_ptr(GS_HOLD);
	cargo_inv[INV_DEPOT] = (WORD *) game_state_ptr(GS_DEPOT);
}

VOID cargo_init_buffers(bufa, sizea, bufb, sizeb)
WORD *bufa;
UWORD sizea;
WORD *bufb;
UWORD sizeb;
{
	cargo_inv[INV_TV] = bufa;
	memset(bufa, sizea, 0);
	bufa[0] = (sizea - 6) >> 1;
	bufa[1] = 0;
	bufa[2] = 0;
	cargo_inv[INV_GROUND] = bufb;
	memset(bufb, sizeb, 0);
	bufb[0] = (sizeb - 6) >> 1;
	bufb[1] = 0;
	bufb[2] = 0;
}

VOID game_noop_hook()
{
}

VOID cargo_rewind()
{
	cargo_cursor = cargo_inv[cargo_cur] + 3;
}

VOID cargo_select(n)
BYTE n;
{
	if (!cargo_inv[n])
		return;
	cargo_cur = n;
	cargo_rewind();
	cargo_end = cargo_cursor + cargo_inv[cargo_cur][1];
}

WORD cargo_used_volume_cur()
{
	return cargo_inv[cargo_cur][2];
}

WORD cargo_used_volume(n)
BYTE n;
{
	return cargo_inv[n][2];
}

WORD cargo_free_ship_hold()
{
	return gs_pods * 500 + 500 - cargo_inv[0][2];
}

WORD cargo_free_tv()
{
	return 500 - cargo_inv[2][2];
}

/*
 * cargo_rec: the current record of the current inventory: type, item, volume, value, and moving the cursor.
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
 *   C:0342C  cargo_set_no_merge  (setter of cargo_no_merge)
 *
 * Evidence of one source file: cargo_type_name -> cargo_cur_type and cargo_find -> cargo_skip_cur are `bsr.b`.
 */
BYTE cargo_cur_type()
{
	return *(BYTE *) cargo_cursor;
}

BYTE *cargo_type_name()
{
	switch (cargo_cur_type()) {
	case OBJ_MINERAL:
		return "Mineral";
	case OBJ_ARTIFACT:
		return "Artifact";
	case OBJ_MESSAGE:
		return "Message";
	case OBJ_BIODATA:
		return "Bio_Data";
	case OBJ_SPECIMEN:
		return "Specimen";
	case OBJ_CREATURE:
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
	case OBJ_CREATURE:
		return *((BYTE *) cargo_cursor + 12);
	case OBJ_SPECIMEN:
		return *((BYTE *) cargo_cursor + 12);
	case OBJ_BIODATA:
		return *((BYTE *) cargo_cursor + 12);
	default:
		return 0;
	}
}

WORD cargo_cur_volume()
{
	switch (cargo_cur_type()) {
	case OBJ_MINERAL:
		return cargo_cursor[1];
	case OBJ_CREATURE:
		return cargo_cursor[7];
	case OBJ_SPECIMEN:
		return cargo_cursor[7];
	case OBJ_ARTIFACT:
		return artifact_attr(cargo_cur_item(), 1);
	default:
		return 0;
	}
}

WORD cargo_cur_value()
{
	switch (cargo_cur_type()) {
	case OBJ_MINERAL:
		return mineral_price(cargo_cur_item(), 0);
	case OBJ_ARTIFACT:
		return artifact_attr(cargo_cur_item(), 2);
	case OBJ_BIODATA:
		return cargo_cursor[5];
	case OBJ_CREATURE:
		return cargo_cursor[5];
	case OBJ_SPECIMEN:
		return cargo_cursor[5];
	default:
		return 0;
	}
}

WORD *cargo_record_end(type)
WORD type;
{
	switch (type) {
	case OBJ_MINERAL:
		return cargo_cursor + 2;
	case OBJ_ARTIFACT:
		return cargo_cursor + 1;
	case OBJ_MESSAGE:
		return cargo_cursor + 2;
	case OBJ_BIODATA:
		return cargo_cursor + 7;
	case OBJ_SPECIMEN:
		return cargo_cursor + 8;
	case OBJ_CREATURE:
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
	cargo_select(INV_HOLD);
	if (cargo_find(type, item)) {
		if (type == OBJ_MINERAL)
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

/*
 * cargo_edit: inserting and deleting records of the current inventory.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x343A..0x370C.
 *
 *   C:0343A  cargo_get_no_merge  the flag cargo_add consults for minerals (whether a new mineral record is made instead of merging)  (Ghidra: same)
 *   C:03448  cargo_add            add (type, item, qty) to the current inventory: merge into an existing mineral record or insert
 *                                 a new one in sorted place; fails (0) when the buffer is full; returns -1                          (cargo_add)
 *   C:0360C  cargo_remove_cur     delete the current record, close the gap, subtract its volume                                      (cargo_remove_cur)
 *   C:036C0  cargo_remove_volume  take a volume from the current mineral record; the record goes when all is taken                   (cargo_remove_volume)
 *
 * cargo_add -> cargo_get_no_merge is a `bsr.b` (same file as its caller).
 */
extern WORD *cargo_record_end();

BYTE cargo_get_no_merge()
{
	return cargo_no_merge;
}

BYTE cargo_add(type, item, qty)
BYTE type, item;
WORD qty;
{
	WORD vol, n;

	if (type == OBJ_MINERAL && qty == 0 && cargo_cur != INV_DEPOT)
		return 0;
	vol = 0;
	if (!cargo_find(type, item) || (type != OBJ_MINERAL && type != OBJ_MESSAGE) || (type == OBJ_MINERAL && cargo_get_no_merge())) {
		n = cargo_record_end(type) - cargo_cursor;
		if (cargo_end + n > cargo_inv[cargo_cur] + *cargo_inv[cargo_cur] + 3)
			return 0;
		memmove_src2dest(cargo_cursor, cargo_record_end(type), (cargo_end - cargo_cursor) * 2);
		*(BYTE *) cargo_cursor = type;
		*((BYTE *) cargo_cursor + 1) = item;
		switch (cargo_cur_type()) {
		case OBJ_MINERAL:
			vol = qty;
			cargo_cursor[1] = qty;
			break;
		case OBJ_ARTIFACT:
			vol = artifact_attr(item, 1);
			break;
		case OBJ_MESSAGE:
			cargo_cursor[1] = qty;
			break;
		case OBJ_SPECIMEN:
			vol = qty;
			cargo_cursor[7] = qty;
			break;
		}
		cargo_end += n;
		cargo_inv[cargo_cur][1] += n;
	} else {
		if (type == OBJ_MINERAL)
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

/*
 * cargo_name: the display name of the current cargo record, and the names of the four inventories.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x370C..0x382A (data: invname[] at D:0FFA, its strings follow the function).
 *
 *   C:0370C  cargo_cur_name  mineral / artifact name; message: its date as dd-mm-yy; creature, specimen, bio data: the body-type name
 *                            (Ghidra: cargo_cur_name)
 */
extern BYTE *creature_type_name();
extern BYTE cargo_datebuf[];	/* D:9284 */

BYTE *cargo_cur_name()
{
	WORD year, month, day;

	switch (cargo_cur_type()) {
	case OBJ_MINERAL:
		return mineral_name(cargo_cur_item());
	case OBJ_ARTIFACT:
		return artifact_name(cargo_cur_item());
	case OBJ_MESSAGE:
		date_decode(cargo_cursor[1], &year, &month, &day);
		sprintf(cargo_datebuf, "%02d-%02d-%2d", day, month, year);
		return cargo_datebuf;
	case OBJ_BIODATA:
		return creature_type_name(cargo_cur_shape());
	case OBJ_CREATURE:
		return creature_type_name(cargo_cur_shape());
	case OBJ_SPECIMEN:
		return creature_type_name(cargo_cur_shape());
	default:
		return "Unknown";
	}
}

BYTE *invname[] = {
	"Ship's Hold", "Starport", "Debris", "Terrain Vehicle", "Planet Surface"
};
