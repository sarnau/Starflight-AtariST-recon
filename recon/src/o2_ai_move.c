/*
 * o2_ai_move.c - creature movement: choosing a step, moving the object, fleeing / approaching / wandering, damage and regen.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x965C..0x9C96 (1594 bytes, 12 functions).  No strings.
 * Map cells are (row, column) = (latitude, longitude): the creature's cell is (crr, crc), the TV's (tvr, tvc), the shot
 * target (shotr, shotc); the column wraps at 1152.  planet_dir_vector(col, row, tcol, trow, &dcol, &drow) (an entry of this
 * overlay) gives the step vector towards a cell.
 *
 *   O2:0965C  creature_pick_step        adjust the step (*pdc, *pdr) so it ends on land, with random detours
 *   O2:097F2  creature_move_to          move the current creature's object inside its box; redraw old and new cell
 *   O2:0986C  creature_step             one step towards (dir != 0) or away from (dir == 0) the TV or the shot target
 *   O2:09966  creature_approach_step    towards the TV (twice while flying, until adjacent); clears the attack flag
 *   O2:099D4  creature_flee_step        away from the TV or the shot cell (twice while flying); the moved flag is set
 *                                       and cleared again
 *   O2:09A2A  creature_wander_step      random step; flying, 70% a second step
 *   O2:09B46  creature_hp_decrease / 09B7E creature_stamina_decrease / 09BA0 creature_stamina_regen
 *   O2:09BD0  creature_attack_rounds    1..3
 *   O2:09C0C  creature_attack_hit_test  (aggression + intelligence) / 2 > rand(100)   (x10 roll if item 5 is in the hold)
 *   O2:09C6C  creature_attack_strength  (2 * hit points + aggression) / 3
 */
#include "sf.h"
#include "creature.h"
#include "cargo.h"
#include "sys.h"
#include "items.h"


VOID creature_pick_step(y, x, pa, pb)
WORD y, x;
WORD *pa, *pb;
{
	WORD d1, d2;

	if (*pa == 0) {
		if (planet_cell_is_land(y + 1, x)) {
			*pa = 1;
			*pb = 0;
		} else if (planet_cell_is_land(y - 1, x)) {
			*pa = -1;
			*pb = 0;
		} else {
			do {
				d1 = rand(3) - 1;
				d2 = rand(3) - 1;
			} while (!planet_cell_is_land(y + d1, x + d2));
		}
	} else if (*pb == 0) {
		if (planet_cell_is_land(y, x + 1)) {
			*pa = 0;
			*pb = 1;
		} else {
			*pa = 0;
			*pb = -1;
		}
	} else {
		if (planet_cell_is_land(y + *pa, x)) {
			if (planet_cell_is_land(y, x + *pb)) {
				if (rand(2))
					*pb = 0;
				else
					*pa = 0;
			} else
				*pb = 0;
		} else if (planet_cell_is_land(y, x + *pb))
			*pa = 0;
		else {
			do {
				d1 = rand(3) - 1;
				d2 = rand(3) - 1;
			} while (!planet_cell_is_land(y + d1, x + d2));
		}
	}
}

#ifdef AMIGA
/* the Amiga's older form: a creature that walks into another box takes its record along */
VOID creature_move_to(y, x)
WORD y, x;
{
	WORD box;
	BYTE rec[12];		/* the creature's record on its way to the new box */

	if (!creature_box_from_xy(y, x, &box))
		return;
	curobj->ao_x = x % BOX_W;
	curobj->ao_y = y % BOX_H;
	if (box != cur_box) {
		movmem(curobj, rec, 12);
		creature_record_delete(cur_box, curobj);
		cur_box = box;
		creature_record_add(cur_box, rec, -1);
		curobj = creature_box_first(cur_box);
	}
	planet_redraw_cell_at(crr, crc);
	crc = x;
	crr = y;
	planet_redraw_cell_at(crr, crc);
}
#else
VOID creature_move_to(y, x)
WORD y, x;
{
	WORD box;
	BYTE unused[12];	/* never used: the stack frame of the Amiga's form, whose record buffer it is */

	if (!creature_box_from_xy(y, x, &box))
		return;
	if (box != cur_box)
		return;
	curobj->ao_x = x % BOX_W;
	curobj->ao_y = y % BOX_H;
	planet_redraw_cell_at(crr, crc);
	crc = x;
	crr = y;
	planet_redraw_cell_at(crr, crc);
}
#endif

VOID creature_step(dir, tgt)
BYTE dir, tgt;
{
	WORD dc, dr, c, r;

	if (tgt)
		planet_dir_vector(crc, crr, shotc, shotr, &dc, &dr);
	else
		planet_dir_vector(crc, crr, tvc, tvr, &dc, &dr);
	if (!dir) {
		dc *= -1;
		dr *= -1;
	}
	if (cursp->sp_intelligence >= INT_SMART && !planet_cell_is_land(crr + dr, crc + dc) && creature_obj_walks())
		creature_pick_step(crr, crc, &dr, &dc);
	c = crc + dc;
	r = crr + dr;
#ifdef ATARI				/* the ST added the wrap at the planet's seam */
	if (c >= SURF_W)
		c -= SURF_W;
	else if (c < 0)
		c += SURF_W;
#endif
	creature_move_to(r, c);
}

VOID creature_approach_step()
{
	if (planet_cell_is_land(crr, crc) || !creature_obj_walks()) {
		curobj->ao_flags = curobj->ao_flags & (UBYTE) ~AOF_ATTACKING;
		creature_step(-1, 0);
		if (curobj->ao_mode == MOVE_FLY && !creature_adjacent_to_tv())
			creature_step(-1, 0);
		creature_obj_set_moved();
	} else
		creature_obj_clear_moved();
}

VOID creature_flee_step(v)
BYTE v;
{
	if (planet_cell_is_land(crr, crc) || !creature_obj_walks()) {
		creature_step(0, v);
		if (curobj->ao_mode == MOVE_FLY)
			creature_step(0, v);
		creature_obj_set_moved();
	}
	creature_obj_clear_moved();
}

VOID creature_wander_step()
{
	WORD dc, dr, c, r;

	curobj->ao_flags = (curobj->ao_flags | AOF_WANDERING) & (UBYTE) ~AOF_ATTACKING;
	if (planet_cell_is_land(crr, crc) || !creature_obj_walks()) {
		do {
			dr = rand(3) - 1;
			dc = rand(3) - 1;
		} while (dr == 0 && dc == 0);
		if (cursp->sp_intelligence >= INT_SMART && !planet_cell_is_land(crr + dr, crc + dc) && creature_obj_walks())
			creature_pick_step(crr, crc, &dr, &dc);
		c = crc + dc;
		r = crr + dr;
		creature_move_to(r, c);
		if (curobj->ao_mode == MOVE_FLY && rand(100) < 70) {
			c += dc;
			r += dr;
			creature_move_to(r, c);
		}
		creature_obj_set_moved();
	} else
		creature_obj_clear_moved();
}

VOID creature_hp_decrease()
{
	curobj->ao_hp = max(0, curobj->ao_hp - (rand(31) + 10));
}

VOID creature_stamina_decrease()
{
	curobj->ao_stamina -= rand(21) + 10;
}

VOID creature_stamina_regen()
{
	curobj->ao_stamina = min(cursp->sp_stamina, curobj->ao_stamina + 1);
}

WORD creature_attack_rounds()
{
	BYTE r;

	if (!creature_is_enraged())
		return 1;
	r = rand(100);
	if (r < 75)
		return 1;
	if (r < 98)
		return 2;
	return 3;
}

BYTE creature_attack_hit_test()
{
	WORD r;

	r = rand(100);
	cargo_select(INV_TV);
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_FLAT_DEVICE))
		r = r * 10;
	return ((WORD) (cursp->sp_aggression + cursp->sp_intelligence) >> 1) > r;
}

WORD creature_attack_strength()
{
	return (cursp->sp_hit_points * 2 + cursp->sp_aggression) / 3;
}
