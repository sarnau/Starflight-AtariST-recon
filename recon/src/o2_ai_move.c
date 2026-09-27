/*
 * o2_ai_move.c - creature movement: choosing a step, moving the object, fleeing / approaching / wandering, damage and regen.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x965C..0x9C96 (1594 bytes, 12 functions).  No strings.
 * Cells are (column, row); the creature's cell is (crc, crr), the TV's (tvc, tvr), the shot target (shotc, shotr).
 * ov2_023ec(row, col, trow, tcol, &drow, &dcol) (an entry of this overlay) gives the step vector towards a cell.
 *
 *   O2:0965C  creature_pick_step        adjust the step (*pdc, *pdr) so it ends on land, with random detours
 *   O2:097F2  creature_move_to          move the current creature's object inside its acre; redraw old and new cell
 *   O2:0986C  creature_step             one step towards (dir != 0) or away from (dir == 0) the TV or the shot target
 *   O2:09966  creature_flee_step        flee: clear the chase flag, step twice while the mode is 1
 *   O2:099D4  creature_approach_step    approach: step (twice in mode 1); the busy flag is set and cleared again (an original quirk)
 *   O2:09A2A  creature_wander_step      random step; in mode 1 70% a second step
 *   O2:09B46  creature_hp_decrease / 09B7E creature_stamina_decrease / 09BA0 creature_stamina_regen
 *   O2:09BD0  creature_attack_rounds    1..3
 *   O2:09C0C  creature_attack_hit_test  (aggression + intelligence) / 2 > rand(100)   (x10 roll if item 5 is in the hold)
 *   O2:09C6C  creature_attack_strength  (2 * hit points + aggression) / 3
 */
#include "sf.h"
#include "creature.h"

extern struct acreobj *curobj;
extern struct species *cursp;
extern WORD tvc, tvr, crr, crc, shotr, shotc, curacre;

BYTE planet_cell_is_land(), creature_obj_is_idle(), creature_adjacent_to_tv(), creature_mood_high();
WORD creature_box_from_xy();
WORD rand(), max(), min(), cargo_hold_amount();
VOID planet_redraw_cell_at(), planet_dir_vector(), cargo_select(), creature_obj_set_busy(), creature_obj_clear_busy();

VOID creature_pick_step(x, y, pa, pb)
WORD x, y;
WORD *pa, *pb;
{
	WORD d1, d2;

	if (*pa == 0) {
		if (planet_cell_is_land(x + 1, y)) {
			*pa = 1;
			*pb = 0;
		} else if (planet_cell_is_land(x - 1, y)) {
			*pa = -1;
			*pb = 0;
		} else {
			do {
				d1 = rand(3) - 1;
				d2 = rand(3) - 1;
			} while (!planet_cell_is_land(x + d1, y + d2));
		}
	} else if (*pb == 0) {
		if (planet_cell_is_land(x, y + 1)) {
			*pa = 0;
			*pb = 1;
		} else {
			*pa = 0;
			*pb = -1;
		}
	} else {
		if (planet_cell_is_land(x + *pa, y)) {
			if (planet_cell_is_land(x, y + *pb)) {
				if (rand(2))
					*pb = 0;
				else
					*pa = 0;
			} else
				*pb = 0;
		} else if (planet_cell_is_land(x, y + *pb))
			*pa = 0;
		else {
			do {
				d1 = rand(3) - 1;
				d2 = rand(3) - 1;
			} while (!planet_cell_is_land(x + d1, y + d2));
		}
	}
}

VOID creature_move_to(x, y)
WORD x, y;
{
	WORD acre;
	BYTE unused[12];

	if (!(BYTE) creature_box_from_xy(x, y, &acre))
		return;
	if (acre != curacre)
		return;
	curobj->ao_x = y % 0x30;
	curobj->ao_y = x % 0x60;
	planet_redraw_cell_at(crc, crr);
	crr = y;
	crc = x;
	planet_redraw_cell_at(crc, crr);
}

VOID creature_step(dir, tgt)
BYTE dir, tgt;
{
	WORD dr, dc, r, c;

	if (tgt)
		planet_dir_vector(crr, crc, shotr, shotc, &dr, &dc);
	else
		planet_dir_vector(crr, crc, tvr, tvc, &dr, &dc);
	if (!dir) {
		dr *= -1;
		dc *= -1;
	}
	if (cursp->sp_intelligence >= 0x2e && !planet_cell_is_land(crc + dc, crr + dr) && creature_obj_is_idle())
		creature_pick_step(crc, crr, &dc, &dr);
	r = crr + dr;
	c = crc + dc;
	if (r >= 0x480)
		r -= 0x480;
	else if (r < 0)
		r += 0x480;
	creature_move_to(c, r);
}

VOID creature_flee_step()
{
	if (planet_cell_is_land(crc, crr) || !creature_obj_is_idle()) {
		curobj->ao_flags = curobj->ao_flags & 0xfe;
		creature_step(-1, 0);
		if (curobj->ao_mode == 1 && !creature_adjacent_to_tv())
			creature_step(-1, 0);
		creature_obj_set_busy();
	} else
		creature_obj_clear_busy();
}

VOID creature_approach_step(v)
BYTE v;
{
	if (planet_cell_is_land(crc, crr) || !creature_obj_is_idle()) {
		creature_step(0, v);
		if (curobj->ao_mode == 1)
			creature_step(0, v);
		creature_obj_set_busy();
	}
	creature_obj_clear_busy();
}

VOID creature_wander_step()
{
	WORD dr, dc, r, c;

	curobj->ao_flags = (curobj->ao_flags | 2) & 0xfe;
	if (planet_cell_is_land(crc, crr) || !creature_obj_is_idle()) {
		do {
			dc = rand(3) - 1;
			dr = rand(3) - 1;
		} while (dc == 0 && dr == 0);
		if (cursp->sp_intelligence >= 0x2e && !planet_cell_is_land(crc + dc, crr + dr) && creature_obj_is_idle())
			creature_pick_step(crc, crr, &dc, &dr);
		r = crr + dr;
		c = crc + dc;
		creature_move_to(c, r);
		if (curobj->ao_mode == 1 && rand(100) < 70) {
			r += dr;
			c += dc;
			creature_move_to(c, r);
		}
		creature_obj_set_busy();
	} else
		creature_obj_clear_busy();
}

VOID creature_hp_decrease()
{
	curobj->ao_hp = max(0, curobj->ao_hp - (rand(0x1f) + 10));
}

VOID creature_stamina_decrease()
{
	curobj->ao_stamina -= rand(0x15) + 10;
}

VOID creature_stamina_regen()
{
	curobj->ao_stamina = min(cursp->sp_stamina, curobj->ao_stamina + 1);
}

WORD creature_attack_rounds()
{
	BYTE r;

	if (!creature_mood_high())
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
	cargo_select(2);
	if (cargo_hold_amount(2, 5))
		r = r * 10;
	return ((WORD) (cursp->sp_aggression + cursp->sp_intelligence) >> 1) > r;
}

WORD creature_attack_strength()
{
	return (cursp->sp_hit_points * 2 + cursp->sp_aggression) / 3;
}
