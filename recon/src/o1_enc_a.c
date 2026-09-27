/*
 * o1_enc_a.c - encounter bookkeeping: clear a race, leave an encounter, scatter the sub-cell positions, fixed rows.
 *
 * Original: O01.OVL (unit O1), 0x1BDE..0x1F18.  No strings, so +Q (strings in the data hunk, as in every module from 0x0000 to
 * here) cannot be told from plain +x3; the next module (0x1F18) is the first with inline strings.
 * The encounter instances (ENCNTRS.DAT: 4 bytes each, 318 of them, base pointer D:BE98) are grouped by type; the type records
 * (D:BDCC, 4 bytes each) hold the number of instances per type.  Types 0..0x1A own the instances from 0, types 0x1B..0x26
 * the instances from 0xB1 (byte offset 0x2C4).  D:BE9C is the "current type" and D:BE9E the "current instance" of the
 * encounter code (enc_get_race reads them); the loops here borrow D:BE9C as their loop variable and restore it.
 *
 *   O1:1BDE  enc_clear_race            clear the active bit of every encounter of the race of a destroyed planet (0x22 -> 5, 0x28 -> 7)
 *   O1:1D2E  enc_end                   leaving an encounter: comm finish, clear the combat state, top up the shield energy
 *   O1:1D76  enc_scatter_at_star       new random sub-cell position for the active zone-B encounters at the current star
 *   O1:1E5E  enc_fixed_row_orbit_match true if the current orbit equals the orbit of fixed encounter row 0x27..0x32
 */
#include "sf.h"
#include "w14_enc.h"

extern struct encinst *encinst;		/* D:BE98 */
extern struct enctype enctypes[];	/* D:BDCC */
extern WORD enc_cur_type;		/* D:BE9C */
extern WORD enc_cur_inst;		/* D:BE9E */
extern UBYTE gal_x;			/* D:A730 */
extern UBYTE gal_y;			/* D:A731 */
extern UBYTE planet_orbit;			/* D:AD25 */
extern UBYTE gs_shield;		/* D:A1D2 */
extern WORD shield_energy;		/* D:A734 */
extern BYTE shield_off;		/* D:BC2D */
extern VOID comm_finish(), enc_clear_combat_state(), bridgedirty_clear(), game_state_set_word();
extern WORD enc_get_race(), rand();

VOID enc_clear_race(what)
WORD what;
{
	BYTE race;
	struct enctype *q;
	struct encinst *p;
	WORD save_type, save_inst, i, lim, cnt;

	switch (what) {
	case 0x22:
		race = 5;
		break;
	case 0x28:
		race = 7;
		break;
	default:
		return;
	}
	save_type = enc_cur_type;
	save_inst = enc_cur_inst;
	enc_cur_type = -1;
	enc_cur_inst = -1;
	p = encinst;
	cnt = 0;
	i = 0;
	q = enctypes;
	enc_cur_type = 0;
	lim = 0x1b;
	for (; enc_cur_type < lim; enc_cur_type++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			if (enc_get_race() == race)
				p->ei_flags = p->ei_flags & 0x7fff;
		}
	}
	enc_cur_type = -1;
	enc_cur_inst = -1;
	p = (struct encinst *) ((BYTE *) encinst + 0x2c4);
	cnt = 0xb1;
	i = 0xb1;
	q = &enctypes[0x1b];
	enc_cur_type = 0x1b;
	lim = 0x27;
	for (; enc_cur_type < lim; enc_cur_type++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			if (enc_get_race() == race)
				p->ei_flags = p->ei_flags & 0x7fff;
		}
	}
	enc_cur_type = save_type;
	enc_cur_inst = save_inst;
}

VOID enc_end()
{
	WORD cap;

	comm_finish();
	enc_clear_combat_state();
	bridgedirty_clear();
	cap = gs_shield * gs_shield * 500;
	if (shield_energy < cap && !shield_off)
		game_state_set_word(0x568, cap);
}

VOID enc_scatter_at_star()
{
	struct enctype *q;
	struct encinst *p;
	WORD idx, i, lim, cnt, sx, sy;

	sy = gal_y;
	sx = gal_x;
	p = (struct encinst *) ((BYTE *) encinst + 0x2c4);
	cnt = 0xb1;
	i = 0xb1;
	q = &enctypes[0x1b];
	idx = 0x1b;
	lim = 0x27;
	for (; idx < lim; idx++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			enc_cur_type = idx;
			if ((p->ei_flags & 0x8000) && p->ei_x == sx && p->ei_y == sy) {
				p->ei_flags &= 0xf81f;
				p->ei_flags |= rand(8) << 8;
				p->ei_flags |= rand(8) << 5;
			}
		}
	}
}

BYTE enc_fixed_row_orbit_match(row)
WORD row;
{
	BYTE orb;

	switch (row - 0x26) {
	case 1:
		orb = 1;
		break;
	case 2:
		orb = 5;
		break;
	case 3:
		orb = 1;
		break;
	case 4:
		orb = 4;
		break;
	case 5:
		orb = 5;
		break;
	case 6:
		orb = 3;
		break;
	case 7:
		orb = 4;
		break;
	case 8:
		orb = 4;
		break;
	case 9:
		orb = 6;
		break;
	case 10:
		orb = 4;
		break;
	case 11:
		orb = 1;
		break;
	case 12:
		orb = 3;
		break;
	}
	return (planet_orbit == orb) ? 1 : 0;
}
