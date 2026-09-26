#include "sf.h"
#include "w8_cargo.h"


extern BYTE *creature_tname[];
extern UBYTE gs_pods;		/* D:A1DA number of cargo pods */
extern BYTE *gsptr();		/* C:6D08 pointer into the game state block */
extern VOID memset_n();

BYTE *creature_type_name(n)
WORD n;
{
	return creature_tname[n];
}

VOID cargo_init_holds()
{
	cargo_inv[0] = (WORD *) gsptr(0x5ec);
	cargo_inv[1] = (WORD *) gsptr(0x56c);
}

VOID cargo_init_buffers(bufa, sizea, bufb, sizeb)
WORD *bufa;
UWORD sizea;
WORD *bufb;
UWORD sizeb;
{
	cargo_inv[2] = bufa;
	memset_n(bufa, sizea, 0);
	bufa[0] = (sizea - 6) >> 1;
	bufa[1] = 0;
	bufa[2] = 0;
	cargo_inv[3] = bufb;
	memset_n(bufb, sizeb, 0);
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


extern WORD artifact_attr();	/* item, attribute */
extern WORD mineral_value();	/* item, 0 (C:2914) */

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
		return mineral_value(cargo_cur_item(), 0);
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

VOID cargo_set_flag_1285(v)
BYTE v;
{
	cargo_merge = v;
}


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
