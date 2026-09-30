/*
 * o1_enc.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_enc_a, o1_enc_b, o1_enc_c, o1_enc_d, o1_enc_e.
 */
#include "sf.h"
#include "enc.h"
#include "gs.h"
#include "sys.h"
#include "bridge.h"
#include "gfx.h"
#include "txt.h"
#include "comm.h"
#include "snd.h"
#include "colours.h"
#include "race.h"

/*
 * o1_enc_a: encounter bookkeeping: clear a race, leave an encounter, scatter the sub-cell positions, fixed rows.
 *
 * Original: O01.OVL (unit O1), 0x1BDE..0x1F18.  No strings, so +Q (strings in the data hunk, as in every module from 0x0000 to
 * here) cannot be told from plain +x3; the next module (0x1F18) is the first with inline strings.
 * The encounter instances (ENCNTRS.DAT: 4 bytes each, 318 of them, base pointer encinst, D:BE98) are grouped by type;
 * the type records
 * (enctypes, D:BDCC, 4 bytes each) hold the number of instances per type.  Types 0..0x1A own the instances from 0,
 * types 0x1B..0x26
 * the instances from 0xB1 (byte offset 0x2C4).  enc_cur_type (D:BE9C) is the "current type" and enc_cur_inst (D:BE9E)
 * the "current instance" of the
 * encounter code (enc_get_race reads them); the loops here borrow enc_cur_type (D:BE9C) as their loop variable and restore it.
 *
 *   O1:1BDE  enc_clear_race            clear the active bit of every encounter of the race of a destroyed planet
 *                                      (PLANET_HEAVEN: Mechan, PLANET_UHLEK_BRAIN: Uhlek)
 *   O1:1D2E  enc_end                   leaving an encounter: comm finish, clear the combat state, top up the shield energy
 *   O1:1D76  enc_scatter_at_star       new random sub-cell position for the active zone-B encounters at the current star
 *   O1:1E5E  enc_fixed_row_orbit_match true if the current orbit equals the orbit of fixed encounter type 39..50 (ET_FIXED..)
 */

VOID enc_clear_race(what)
WORD what;
{
	BYTE race;
	struct enctype *q;
	struct encinst *p;
	WORD save_type, save_inst, i, lim, cnt;

	switch (what) {
	case PLANET_HEAVEN:
		race = RACE_MECHAN;
		break;
	case PLANET_UHLEK_BRAIN:
		race = RACE_UHLEK;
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
	lim = ET_SYSTEM;
	for (; enc_cur_type < lim; enc_cur_type++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			if (enc_get_race() == race)
				p->ei_flags = p->ei_flags & ~EIF_ACTIVE;
		}
	}
	enc_cur_type = -1;
	enc_cur_inst = -1;
	p = encinst + EI_SYSTEM;
	cnt = EI_SYSTEM;
	i = EI_SYSTEM;
	q = &enctypes[ET_SYSTEM];
	enc_cur_type = ET_SYSTEM;
	lim = ET_FIXED;
	for (; enc_cur_type < lim; enc_cur_type++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			if (enc_get_race() == race)
				p->ei_flags = p->ei_flags & ~EIF_ACTIVE;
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
	cap = SHIELD_ENERGY(gs.shield_class);
	if (gs.shield_energy < cap && !gs.shield_off)
		game_state_set_word(GS_SHIELDEN, cap);
}

VOID enc_scatter_at_star()
{
	struct enctype *q;
	struct encinst *p;
	WORD idx, i, lim, cnt, sy, sx;

	sx = gs.gal_x;
	sy = gs.gal_y;
	p = encinst + EI_SYSTEM;
	cnt = EI_SYSTEM;
	i = EI_SYSTEM;
	q = &enctypes[ET_SYSTEM];
	idx = ET_SYSTEM;
	lim = ET_FIXED;
	for (; idx < lim; idx++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			enc_cur_type = idx;
			if ((p->ei_flags & EIF_ACTIVE) && p->ei_y == sy && p->ei_x == sx) {
				p->ei_flags &= ~(EIF_SUB_X | EIF_SUB_Y);
				p->ei_flags |= rand(8) << EIF_SUB_X_SHIFT;
				p->ei_flags |= rand(8) << EIF_SUB_Y_SHIFT;
			}
		}
	}
}

BYTE enc_fixed_row_orbit_match(row)
WORD row;
{
	BYTE orb;

	switch (row - (ET_FIXED - 1)) {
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
	return (gs.planet_orbit == orb) ? 1 : 0;
}

/*
 * o1_enc_b: fixed encounters at the current star.
 *
 * Original: O01.OVL (unit O1), 0x1F18..0x205C.  This file keeps its string inline in the code (no +Q).
 * Types 39..50 (ET_FIXED.., the "fixed" zone C of ENCNTRS.DAT) hold objects that sit at one orbit of one star; see o1_enc.c
 * for the instance / type tables.
 *
 *   O1:1F18  enc_check_fixed        find a fixed encounter at the current star / orbit; "Scanners Indicate Unidentified Object!"
 */
BYTE enc_check_fixed()
{
	struct enctype *q;
	struct encinst *p;
	WORD i, idx, lim, cnt, sy, sx;
	BYTE found;

	found = 0;
	if (enc_get_race() == RACE_MECHAN && gs.mechan_pacified)
		return 0;
	sx = gs.gal_x;
	sy = gs.gal_y;
	p = encinst + EI_FIXED;
	cnt = EI_FIXED;
	i = EI_FIXED;
	q = &enctypes[ET_FIXED];
	idx = ET_FIXED;
	lim = ET_END;
	for (; !found && idx < lim; idx++, q++) {
		cnt += q->et_count;
		for (; !found && i < cnt; i++, p++) {
			if (!found && (p->ei_flags & EIF_ACTIVE) && p->ei_y == sy && p->ei_x == sx
			    && enc_fixed_row_orbit_match(idx)) {
				enc_cur_inst = i;
				enc_cur_type = idx;
				found = -1;
			}
		}
	}
	if (found) {
		tw_printf("Scanners Indicate Unidentified Object!\n");
		enc_begin();
		bridge_refresh_panel_and_menu(-1);
	}
	return found;
}

/*
 * o1_enc_c: the move delay and the movement / detection of the roaming encounters.
 *
 * Original: O01.OVL (unit O1), 0x205C..0x253E.  No strings.
 * Encounter instances: struct encinst (4 bytes; bits 8..10 = sub-cell "a", bits 5..7 = sub-cell "b" of the position inside
 * a star cell, +2/+3 the cell); see enc.h and o1_enc.c.
 *
 *   O1:205C  enc_set_move_delay     byte enc_move_delay (D:5212) counts down; no encounter moves while it is non-zero
 *   O1:206A  enc_move_and_detect    move every roaming encounter one step toward the ship (ENC_MOVE_HYPER = hyperspace map cells,
 *                                   ENC_MOVE_SYSTEM = inside a star system), report "Motion detected", returns true if
 *                                   one reached
 *                                   the target position (its instance goes to enc_cur_inst); lure (the Dodecahedron in
 *                                   the hold, whose
 *                                   transmitter "attracts the attention of anyone in the area") makes them close in
 *                                   faster (two sub-cells a step
 *                                   in a system; in hyperspace four fifths of the distance instead of half, as the police do)
 */
/* data moved here from the data-only modules of the relink */
/* D:5212 1 bytes */
BYTE enc_move_delay = 0;

/* D:5213 1 bytes */
BYTE enc_move_phase = 0;

VOID enc_set_move_delay(n)
BYTE n;
{
	enc_move_delay = n;
}

BYTE enc_move_and_detect(py, px, tb, ta, mode, lure)
WORD py, px;
UWORD tb, ta, mode;
BYTE lure;
{
	struct enctype *q;
	struct encinst *p;
	UWORD a, b, x8, y8;
	WORD idx, found, i, lim, cnt, u, v, mva, mvb;

	found = -1;
	enc_cur_type = -1;
	enc_cur_inst = -1;
	switch (mode) {
	case ENC_MOVE_HYPER:
		p = encinst;
		cnt = 0;
		i = 0;
		q = enctypes;
		idx = 0;
		lim = ET_SYSTEM;
		break;
	case ENC_MOVE_SYSTEM:
		p = encinst + EI_SYSTEM;
		cnt = EI_SYSTEM;
		i = EI_SYSTEM;
		q = &enctypes[ET_SYSTEM];
		idx = ET_SYSTEM;
		lim = ET_FIXED;
		break;
	default:
		return 0;
	}
	enc_move_phase = !enc_move_phase;
	if (enc_move_delay)
		enc_move_delay--;
	for (; idx < lim; idx++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			enc_cur_type = idx;
			if (!(p->ei_flags & EIF_ACTIVE))
				continue;
			if (!enc_move_phase && mode != ENC_MOVE_SYSTEM)
				continue;
			if (enc_move_delay)
				continue;
			if (enc_get_race() == RACE_POLICE && !gs.police_alert)
				continue;
			if (mode == ENC_MOVE_SYSTEM) {
				if (p->ei_y != py)
					continue;
				if (p->ei_x != px)
					continue;
				a = (p->ei_flags & EIF_SUB_X) >> EIF_SUB_X_SHIFT;
				b = (p->ei_flags & EIF_SUB_Y) >> EIF_SUB_Y_SHIFT;
				v = b - tb;
				u = a - ta;
				if (crew_sci_skill_high())
					enc_print_motion_detected(u, -v);
				scrcopy();
				if (a < ta) {
					a++;
					if (lure && a < ta)
						a++;
				} else if (a > ta) {
					a--;
					if (lure && a > ta)
						a--;
				}
				if (b < tb) {
					b++;
					if (lure && b < tb)
						b++;
				} else if (b > tb) {
					b--;
					if (lure && b > tb)
						b--;
				}
				if ((enc_cur_inst == -1 || !rand(3)) && a == ta && b == tb) {
					enc_cur_inst = i;
					found = idx;
				}
				p->ei_flags &= ~(EIF_SUB_X | EIF_SUB_Y);
				p->ei_flags |= (a << EIF_SUB_X_SHIFT) | (b << EIF_SUB_Y_SHIFT);
			} else {
				a = (p->ei_flags & EIF_SUB_X) >> EIF_SUB_X_SHIFT;
				b = (p->ei_flags & EIF_SUB_Y) >> EIF_SUB_Y_SHIFT;
				x8 = p->ei_x << 3;
				y8 = p->ei_y << 3;
				u = x8 - (px << 3) + a - ta;
				v = y8 - (py << 3) + b - tb;
				if (abs(u) > 64 || abs(v) > 64) {
					if (!gs.police_alert)
						continue;
					if (enc_get_race() != RACE_POLICE)
						continue;
				}
				if (abs(u) <= 64 && abs(v) <= 64 && crew_sci_skill_high())
					enc_print_motion_detected(u / 8, v / 8);
				if (lure || enc_get_race() == RACE_POLICE) {
					mva = -u * 4 / 5;
					mvb = -v * 4 / 5;
				} else {
					mva = -u / 2;
					mvb = -v / 2;
				}
				if (abs(u + mva) < 8)
					mva = -u;
				if (abs(v + mvb) < 8)
					mvb = -v;
				x8 = x8 + a + mva;
				y8 = y8 + b + mvb;
				a = x8 & 7;
				b = y8 & 7;
				if ((enc_cur_inst == -1 || !rand(3)) && (px << 3) + ta == x8 && (py << 3) + tb == y8) {
					enc_cur_inst = i;
					found = idx;
				}
				x8 = x8 >> 3;
				y8 = y8 >> 3;
				p->ei_x = x8;
				p->ei_y = y8;
				p->ei_flags &= ~(EIF_SUB_X | EIF_SUB_Y);
				p->ei_flags |= (a << EIF_SUB_X_SHIFT) | (b << EIF_SUB_Y_SHIFT);
			}
		}
	}
	enc_cur_type = found;
	return (enc_cur_inst >= 0) ? 1 : 0;
}

/*
 * o1_enc_d: the ships of the current encounter: spawn them, reduce the population, and the accessors of the encounter row.
 *
 * Original: O01.OVL (unit O1), 0x253E..0x28C0.  This file keeps its string inline in the code (no +Q).
 * An encounter instance word: bit 15 active, bits 11..14 the ships of that encounter destroyed so far;
 * the type record word (enctypes[], D:BDCC): bits 0..3 race, 0x10/0x20/0x40/0x80 which vessel types come (special,
 * transports, warships, scouts: vtypes[3], [0], [2], [1]), 0x700 size class (see enc_fleet_size), 0x800 the homeworld
 * fleets.  The ship slots are aliens (D:D0AA, 24 bytes each,
 * slot 0 the player); nalien (D:D35A) is the number of alien slots in use, comm_alien_ships (D:5274) the number of alien ships.
 *
 *   O1:253E  enc_spawn_reinforcements          create alien ship slots (enc_create_ship) for the current encounter;
 *                                              true if new ships arrived
 *   O1:26A8  enc_count_losses    add n to the ships destroyed; clears the active bit when the fleet is used up (returns that)
 *   O1:2754  enc_ship_count           the number of ships present when the encounter opens
 *   O1:27B8  enc_get_race             race nibble of the current encounter type (0 if none)
 *   O1:27E0  enc_get_flags            the four kind flag bits of the current type
 *   O1:2858  enc_type_special_flag         bit 0x800 of the current type row (0 or 8)
 *   O1:2884  enc_print_motion_detected  "Motion detected at %dX, %dY."
 */
VOID enc_fleet_size();

BYTE enc_spawn_reinforcements()
{
	WORD mn, max, save, s, n;
	UWORD pop, w;
	struct vessel *tbl;
	BYTE scouts, warships, transports, special;

	if (enc_cur_inst < 0)
		return 0;
	w = encinst[enc_cur_inst].ei_flags;
	pop = (w & EIF_LOSSES) >> EIF_LOSSES_SHIFT;
	enc_fleet_size(&mn, &max);
	save = comm_alien_ships;
	comm_alien_ships = min(max, mn - pop);
	enc_get_flags(&scouts, &warships, &transports, &special);
	if (special)
		tbl = &vtypes[VT_OTHER];
	else if (warships)
		tbl = &vtypes[VT_WARSHIP];
	else if (scouts)
		tbl = &vtypes[VT_SCOUT];
	else
		tbl = &vtypes[VT_TRANSPORT];
	for (s = nalien + 1; s <= nalien + comm_alien_ships - save && s < NSHIPSLOTS; s++)
		enc_create_ship(s, tbl, -1);
	nalien += comm_alien_ships - save;
	if (s >= NSHIPSLOTS) {
		s = 1;
		n = 1;
		for (; n <= nalien - (NSHIPSLOTS - 1) && s < NSHIPSLOTS; s++) {
			if (aliens[s].al_hp <= 0) {
				enc_create_ship(s, tbl, -1);
				n++;
			}
		}
		nalien = 24;
	}
	return (comm_alien_ships > save) ? 1 : 0;
}

BYTE enc_count_losses(n)
WORD n;
{
	UWORD min, max, pop;
	struct encinst *p;
	BYTE dead;

	dead = 0;
	if (enc_cur_inst < 0)
		return 0;
	p = encinst + enc_cur_inst;
	pop = (p->ei_flags & EIF_LOSSES) >> EIF_LOSSES_SHIFT;
	enc_fleet_size(&min, &max);
	pop += n;
	comm_alien_ships -= n;
	if (pop >= min)
		dead = -1;
	else if (pop >= max && min == FLEET_ENDLESS)
		pop = 0;
	if (dead)
		p->ei_flags &= ~EIF_ACTIVE;
	else {
		p->ei_flags &= ~EIF_LOSSES;
		p->ei_flags |= pop << EIF_LOSSES_SHIFT;
	}
	return dead;
}

WORD enc_ship_count()
{
	UWORD mn, max, pop;

	if (enc_cur_type < 0)
		return -1;
	enc_fleet_size(&mn, &max);
	pop = (encinst[enc_cur_inst].ei_flags & EIF_LOSSES) >> EIF_LOSSES_SHIFT;
	if (pop < max)
		return max - pop;
	return min(max, mn - pop);
}

WORD enc_get_race()
{
	if (enc_cur_type < 0)
		return 0;
	return enctypes[enc_cur_type].et_flags & ETF_RACE;
}

VOID enc_get_flags(pscouts, pwarships, ptransports, pspecial)
BYTE *pscouts, *pwarships, *ptransports, *pspecial;
{
	if (enc_cur_type < 0)
		return;
	*pscouts = enctypes[enc_cur_type].et_flags & ETF_SCOUTS;
	*pwarships = enctypes[enc_cur_type].et_flags & ETF_WARSHIPS;
	*ptransports = enctypes[enc_cur_type].et_flags & ETF_TRANSPORTS;
	*pspecial = enctypes[enc_cur_type].et_flags & ETF_SPECIAL;
}

BYTE enc_type_special_flag()
{
	if (enc_cur_type < 0)
		return 0;
	return (enctypes[enc_cur_type].et_flags & ETF_HOMEWORLD) >> 8;
}

VOID enc_print_motion_detected(x, y)
WORD x, y;
{
	tw_reset_line_count();
	tw_printf("Motion detected at %dX, %dY.\n", x, y);
}

/*
 * o1_enc_e: ship count from the size class, filling a ship slot, and beginning an encounter.
 *
 * Original: O01.OVL (unit O1), 0x28C0..0x2CE4.  No strings.  enc_begin reaches enc_save_mode with a bsr.b, so the mode
 * accessors and enc_begin are in this file.
 *
 *   O1:28C0  enc_fleet_size  the fleet's total ships (FLEET_ENDLESS) and the most present at once, from the size class (0x700)
 *   O1:29A4  enc_create_ship       fill ship slot n from vessel type record vt; near the player (flag) or at random
 *   O1:2C38  enc_save_mode         remember the bridge sub-mode (saved_mode, D:9DEE)
 *   O1:2C46  enc_get_saved_mode
 *   O1:2C52  enc_begin             start an encounter: beeps, redraw, save the mode, set sub-mode 6, pick the number of ships,
 *                                  initialise communication and combat
 */

VOID enc_fleet_size(ptotal, patonce)
WORD *ptotal, *patonce;
{
	switch (enctypes[enc_cur_type].et_flags & ETF_SIZE) {
	case ETF_SIZE_CLASS(1):
		*ptotal = 1;
		*patonce = 1;
		break;
	case ETF_SIZE_CLASS(2):
		*ptotal = 3;
		*patonce = 3;
		break;
	case ETF_SIZE_CLASS(3):
		*ptotal = 6;
		*patonce = 3;
		break;
	case ETF_SIZE_CLASS(4):
		*ptotal = 8;
		*patonce = 6;
		break;
	case ETF_SIZE_CLASS(5):
		*ptotal = 8;
		*patonce = 8;
		break;
	case ETF_SIZE_CLASS(6):
		*ptotal = FLEET_ENDLESS;
		*patonce = 8;
		break;
	case ETF_SIZE_CLASS(7):
		*ptotal = FLEET_ENDLESS;
		*patonce = 10;
		break;
	}
}

#define SPAWN_DIST	75		/* enc_create_ship: a ring places a ship SPAWN_DIST .. 2 * SPAWN_DIST from the
					   player on each
				   axis, else it lies within +-SPAWN_DIST */

VOID enc_create_ship(slot, vt, ring)
BYTE slot;
struct vessel *vt;
BYTE ring;
{
	aliens[slot].al_type = vt->vs_type;
	aliens[slot].al_race = vt->vs_race;
	if (ring) {
		aliens[slot].al_x = aliens[0].al_x + (rand(SPAWN_DIST) + SPAWN_DIST) * (rand(2) ? 1 : -1);
		aliens[slot].al_y = aliens[0].al_y + (rand(SPAWN_DIST) + SPAWN_DIST) * (rand(2) ? 1 : -1);
	} else {
		aliens[slot].al_x = rand(2 * SPAWN_DIST) + aliens[0].al_x - SPAWN_DIST;
		aliens[slot].al_y = rand(2 * SPAWN_DIST) + aliens[0].al_y - SPAWN_DIST;
	}
	aliens[slot].al_frame = rand(8);
	aliens[slot].al_hp = vt->vs_hp;
	aliens[slot].al_shield = vt->vs_shield;
	aliens[slot].al_item[0] = vt->vs_item[0];
	aliens[slot].al_item[1] = vt->vs_item[1];
	aliens[slot].al_item[2] = vt->vs_item[2];
	aliens[slot].al_qty[0] = vt->vs_endurium;
	aliens[slot].al_qty[1] = vt->vs_qty[0];
	aliens[slot].al_qty[2] = vt->vs_qty[1];
	aliens[slot].al_qty[3] = vt->vs_qty[2];
	aliens[slot].al_time = timrd() + slot * 24 + 72;
}

VOID enc_save_mode(m)
WORD m;
{
	saved_mode = m;
}

WORD enc_get_saved_mode()
{
	return saved_mode;
}

VOID enc_begin()
{
	WORD min, max;

	bonk();
	kbtime(3);
	bonk();
	kbtime(3);
	bonk();
	scrcopy();
	setshow(0);
	mainview_fill(gs.in_nebula ? CLR_LTGREEN : CLR_BLACK);
	scrflip();
	setshow(-1);
	bridgedirty_set();
	enc_save_mode(gs.sub);
	gs.sub = BM_ENCOUNTER;
	enc_fleet_size(&min, &max);
	nalien = enc_ship_count();
	comm_alien_ships = nalien;
	aliens[0].al_x = 0;
	aliens[0].al_y = 0;
	comm_init_encounter();
	enc_init_combat();
	scrcopy();
}
