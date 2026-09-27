/*
 * o1_combat_shot.c - the shots of the encounter (combat) screen: geometry, the shot table and explosions.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x4988..0x5228 (2208 bytes).
 *
 *   4988  combat_dist_to_player  Chebyshev distance of a slot to the player (slot 0)
 *   49F6  combat_cmp_sign        1 / 0 / -1
 *   4A1C  combat_dir_frame       frame from the sign of a direction (3x3 table), or the current slot's frame
 *   4A98  combat_draw_projectiles  draw / erase-and-delete every shot
 *   4B56  combat_shot_step_vector  per-tick step of the current shot
 *   4D20  combat_shot_advance
 *   4D6C  enc_delay_next_action         next action time of the current slot
 *   4DD0  combat_spawn_projectile
 *   4F66  combat_shot_extend_target      end point = start + delta
 *   4FCE  combat_delete_projectile
 *   502C  combat_dist
 *   505E  combat_shot_explode    hit everything within 9 (full) / 15 (partial)
 *   513E  combat_shot_collide
 */
#include "enc.h"

extern BYTE dir_frame_tab[];
extern VOID memset(), drawshot(), eraseshot(), ship_burn_fuel(), combat_apply_hit();
extern WORD shipaccel();

WORD combat_dist_to_player(slot)
BYTE slot;
{
	WORD px, py, x, y;

	px = aliens[0].al_x;
	py = aliens[0].al_y;
	x = aliens[slot].al_x;
	y = aliens[slot].al_y;
	return max(abs(x - px), abs(y - py));
}

WORD combat_cmp_sign(a, b)
WORD a, b;
{
	return b > a ? 1 : b == a ? 0 : -1;
}

BYTE combat_dir_frame(dx, dy)
WORD dx, dy;
{
	WORD r;

	r = 0;
	if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
		r = dir_frame_tab[(LONG) (dx + 1) * 3 + (dy + 1)];
		if (dx == 0 && dy == 0)
			r = aliens[cur_alien].al_frame;
	}
	return r;
}

VOID combat_draw_projectiles()
{
	for (cur_shot = 0; cur_shot < 20; cur_shot++) {
		if (!shots[cur_shot].sh_class)
			continue;
		if (shot_done[cur_shot]) {
			eraseshot(shots[cur_shot].sh_x, shots[cur_shot].sh_y);
			combat_delete_projectile();
		} else
			drawshot(shots[cur_shot].sh_x, shots[cur_shot].sh_y,
			    !shots[cur_shot].sh_owner ? 2 : 6, shots[cur_shot].sh_class);
	}
}

VOID combat_shot_step_vector()
{
	WORD dx, dy, sx, sy;

	dx = shots[cur_shot].sh_tx - shots[cur_shot].sh_x;
	dy = shots[cur_shot].sh_ty - shots[cur_shot].sh_y;
	if (abs(dx) > abs(dy * 2)) {
		sx = dx / abs(dx);
		sy = 0;
	} else if (abs(dy) > abs(dx * 2)) {
		sx = 0;
		sy = dy / abs(dy);
	} else {
		sx = dx ? dx / abs(dx) : 0;
		sy = dy ? dy / abs(dy) : 0;
	}
	sx = shots[cur_shot].sh_speed * sx / 3;
	sy = shots[cur_shot].sh_speed * sy / 3;
	if (abs(dx) <= shots[cur_shot].sh_speed / 3)
		sx = dx;
	if (abs(dy) <= shots[cur_shot].sh_speed / 3)
		sy = dy;
	shots[cur_shot].sh_sx = sx;
	shots[cur_shot].sh_sy = sy;
}

VOID combat_shot_advance()
{
	combat_shot_step_vector();
	shots[cur_shot].sh_x += shots[cur_shot].sh_sx;
	shots[cur_shot].sh_y += shots[cur_shot].sh_sy;
}

VOID enc_delay_next_action()
{
	aliens[cur_alien].al_time = timrd() + vtypes[aliens[cur_alien].al_type].vs_delay * 0x24;
}

VOID combat_spawn_projectile(x, y, tx, ty, owner, class)
WORD x, y, tx, ty;
BYTE owner, class;
{
	WORD i;

	i = 0;
	while (i <= nshot && shots[i].sh_class)
		i++;
	if (i < 20) {
		if (owner == 1) {
			laser_flag = -1;
			ship_burn_fuel(5);
		} else
			enc_delay_next_action();
		shots[i].sh_owner = owner;
		shots[i].sh_class = class;
		shots[i].sh_tx = tx;
		shots[i].sh_ty = ty;
		shots[i].sh_dx = tx - x;
		shots[i].sh_dy = ty - y;
		shots[i].sh_x = x;
		shots[i].sh_y = y;
		if (owner == 1)
			shots[i].sh_speed = shipaccel() + 6;
		else
			shots[i].sh_speed = class == 6 ? 0 : vtypes[aliens[cur_alien].al_type].vs_shotspd + 6;
		shot_count[shots[i].sh_owner]++;
		if (i >= nshot)
			nshot++;
	}
}

VOID combat_shot_extend_target()
{
	shots[cur_shot].sh_tx = shots[cur_shot].sh_x + shots[cur_shot].sh_dx;
	shots[cur_shot].sh_ty = shots[cur_shot].sh_y + shots[cur_shot].sh_dy;
}

VOID combat_delete_projectile()
{
	shot_count[shots[cur_shot].sh_owner]--;
	memset(&shots[cur_shot], 20, 0);
	shot_done[cur_shot] = 0;
	if (nshot == cur_shot)
		nshot--;
}

WORD combat_dist(x1, y1, x2, y2)
WORD x1, y1, x2, y2;
{
	return max(abs(x2 - x1), abs(y2 - y1));
}

VOID combat_shot_explode()
{
	BYTE i;
	WORD d;

	for (i = 0; i <= nalien; i++)
		if (!i || (i && enc_slot_alive(i))) {
			d = combat_dist(shots[cur_shot].sh_x, shots[cur_shot].sh_y, aliens[i].al_x, aliens[i].al_y);
			if (d <= 9)
				combat_apply_hit(1, i);
			else if (d <= 15)
				combat_apply_hit(2, i);
		}
	shot_done[cur_shot] = -1;
}

BYTE combat_shot_collide()
{
	WORD i;
	BYTE hit;

	hit = 0;
	if (!shots[cur_shot].sh_owner) {
		if (combat_dist(shots[cur_shot].sh_x, shots[cur_shot].sh_y, aliens[0].al_x, aliens[0].al_y) <= 15) {
			combat_shot_explode();
			hit = -1;
		}
	} else
		for (i = 1; !hit && i <= nalien; i++)
			if (aliens[i].al_hp > 0)
				if (combat_dist(shots[cur_shot].sh_x, shots[cur_shot].sh_y, aliens[i].al_x, aliens[i].al_y) <= 6) {
					combat_shot_explode();
					hit = -1;
				}
	return hit;
}
