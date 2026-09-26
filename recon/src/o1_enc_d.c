/*
 * o1_enc_d.c - the ships of the current encounter: spawn them, reduce the population, and the accessors of the encounter row.
 *
 * Original: O01.OVL (unit O1), 0x253E..0x28C0.  This file keeps its string inline in the code (no +Q).
 * An encounter instance word: bit 15 active, bits 11..14 the population of that encounter (number of ships it stands for);
 * the type record word (enctypes[], D:BDCC): bits 0..3 race, 0x10/0x20/0x40/0x80 kind flags (selects the vessel type used
 * for the ships), 0x700 size class (see enc_size_class_range), 0x800 another flag.  The ship slots are D:D0AA (24 bytes each,
 * slot 0 the player); D:D35A is the number of alien slots in use, D:5274 the number of ships still to spawn.
 *
 *   O1:253E  enc_spawn_ships          create alien ship slots (enc_create_ship) for the current encounter; true if ships remain
 *   O1:26A8  enc_reduce_population    subtract n from the population; clears the active bit when it is used up (returns that)
 *   O1:2754  enc_ship_count           number of ships still to spawn for the current encounter
 *   O1:27B8  enc_get_race             race nibble of the current encounter type (0 if none)
 *   O1:27E0  enc_get_flags            the four kind flag bits of the current type
 *   O1:2858  enc_row_flag_800         bit 0x800 of the current type row (0 or 8)
 *   O1:2884  enc_print_motion_detected  "Motion detected at %dX, %dY."
 */
#include "sf.h"
#include "w14_enc.h"

extern struct encinst *encinst;		/* D:BE98 */
extern struct enctype enctypes[];	/* D:BDCC */
extern struct eslot eslots[];		/* D:D0AA */
extern struct vessel vessels[];		/* D:D302 */
extern WORD enc_cur_type;		/* D:BE9C */
extern WORD enc_cur_inst;		/* D:BE9E */
extern WORD enc_nalien;			/* D:D35A */
extern WORD enc_to_spawn;		/* D:5274 */
extern VOID enc_size_class_range(), enc_create_ship(), game_02142(), msg_printf(), enc_get_flags();
extern WORD min16();

BYTE enc_spawn_ships()
{
	WORD min, max, save, s, n;
	UWORD pop, w;
	struct vessel *tbl;
	BYTE f80, f40, f20, f10;

	if (enc_cur_inst < 0)
		return 0;
	w = encinst[enc_cur_inst].ei_flags;
	pop = (w & 0x7800) >> 11;
	enc_size_class_range(&min, &max);
	save = enc_to_spawn;
	enc_to_spawn = min16(max, min - pop);
	enc_get_flags(&f80, &f40, &f20, &f10);
	if (f10)
		tbl = &vessels[3];
	else if (f40)
		tbl = &vessels[2];
	else if (f80)
		tbl = &vessels[1];
	else
		tbl = &vessels[0];
	for (s = enc_nalien + 1; s <= enc_nalien + enc_to_spawn - save && s < 25; s++)
		enc_create_ship(s, tbl, -1);
	enc_nalien += enc_to_spawn - save;
	if (s >= 25) {
		s = 1;
		n = 1;
		for (; n <= enc_nalien - 24 && s < 25; s++) {
			if (eslots[s].es_hp <= 0) {
				enc_create_ship(s, tbl, -1);
				n++;
			}
		}
		enc_nalien = 24;
	}
	return (enc_to_spawn > save) ? 1 : 0;
}

BYTE enc_reduce_population(n)
WORD n;
{
	UWORD min, max, pop;
	struct encinst *p;
	BYTE dead;

	dead = 0;
	if (enc_cur_inst < 0)
		return 0;
	p = encinst + enc_cur_inst;
	pop = (p->ei_flags & 0x7800) >> 11;
	enc_size_class_range(&min, &max);
	pop += n;
	enc_to_spawn -= n;
	if (pop >= min)
		dead = -1;
	else if (pop >= max && min == 0x7fff)
		pop = 0;
	if (dead)
		p->ei_flags &= 0x7fff;
	else {
		p->ei_flags &= 0x87ff;
		p->ei_flags |= pop << 11;
	}
	return dead;
}

WORD enc_ship_count()
{
	UWORD min, max, pop;

	if (enc_cur_type < 0)
		return -1;
	enc_size_class_range(&min, &max);
	pop = (encinst[enc_cur_inst].ei_flags & 0x7800) >> 11;
	if (pop < max)
		return max - pop;
	return min16(max, min - pop);
}

WORD enc_get_race()
{
	if (enc_cur_type < 0)
		return 0;
	return enctypes[enc_cur_type].et_flags & 0xf;
}

VOID enc_get_flags(p80, p40, p20, p10)
BYTE *p80, *p40, *p20, *p10;
{
	if (enc_cur_type < 0)
		return;
	*p80 = enctypes[enc_cur_type].et_flags & 0x80;
	*p40 = enctypes[enc_cur_type].et_flags & 0x40;
	*p20 = enctypes[enc_cur_type].et_flags & 0x20;
	*p10 = enctypes[enc_cur_type].et_flags & 0x10;
}

BYTE enc_row_flag_800()
{
	if (enc_cur_type < 0)
		return 0;
	return (enctypes[enc_cur_type].et_flags & 0x800) >> 8;
}

VOID enc_print_motion_detected(x, y)
WORD x, y;
{
	game_02142();
	msg_printf("Motion detected at %dX, %dY.\n", x, y);
}
