/*
 * o1_enc_move.c - what an alien ship does in one action: fire a missile or a laser, approach, retreat, wander.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x6232..0x677C (1354 bytes).  cur_alien (D:D36D) is the slot being worked on,
 * slot 0 is the player.
 *
 *   6232  combat_alien_fire_missile  shot from the alien to the player with aim jitter (larger when the player is cloaked)
 *   6324  combat_alien_fire_laser    laser: instant hit on the player unless the cloak fools it
 *   639C  enc_alien_approach         one step towards the player
 *   6504  enc_alien_retreat          one step away from the player
 *   6656  enc_alien_wander           random heading change and a step
 */
#include "enc.h"

extern WORD rand();
extern VOID combat_apply_hit();

VOID combat_alien_fire_missile()
{
	BYTE cls, jx, jy;

	jx = ship_cloak ? (rand(7) - 3) * 15 : (rand(3) - 1) * 15;
	jy = ship_cloak ? (rand(7) - 3) * 15 : (rand(3) - 1) * 15;
	cls = vtypes[aliens[cur_alien].al_type].vs_missile_class;
	combat_spawn_projectile(aliens[cur_alien].al_x, aliens[cur_alien].al_y,
	    jx + aliens[0].al_x, jy + aliens[0].al_y, 0, cls);
	fire_flag = -1;
	fire_time = timer_fires(-1);
}

VOID combat_alien_fire_laser()
{
	if (ship_cloak && rand(4))
		al_state[cur_alien] = 1;
	else
		al_state[cur_alien] = 2;
	if (al_state[cur_alien] == 2)
		combat_apply_hit(0, 0);
	enc_delay_next_action();
	fire_flag = -1;
	fire_time = timer_fires(-1);
}

VOID enc_alien_approach()
{
	WORD sx, sy, ox, oy;

	if (aliens[cur_alien].al_x == aliens[0].al_x && aliens[cur_alien].al_y == aliens[0].al_y) {
		sx = rand(3);
		sy = rand(3);
	} else {
		sx = combat_cmp_sign(aliens[0].al_x, aliens[cur_alien].al_x);
		sy = combat_cmp_sign(aliens[0].al_y, aliens[cur_alien].al_y);
	}
	ox = aliens[cur_alien].al_x;
	oy = aliens[cur_alien].al_y;
	aliens[cur_alien].al_x += vtypes[aliens[cur_alien].al_type].vs_shotspd * sx;
	aliens[cur_alien].al_y += vtypes[aliens[cur_alien].al_type].vs_shotspd * sy;
	enc_alien_face_player(ox, oy);
}

VOID enc_alien_retreat()
{
	WORD ax, ay, sx, sy, adx, ady;

	ax = aliens[cur_alien].al_x;
	ay = aliens[cur_alien].al_y;
	adx = max(1, abs(aliens[0].al_x - ax));
	ady = max(1, abs(aliens[0].al_y - ay));
	sx = combat_cmp_sign(aliens[0].al_x, ax);
	sy = combat_cmp_sign(aliens[0].al_y, ay);
	if (adx * 3 <= ady)
		sx = 0;
	if (ady * 3 <= adx)
		sy = 0;
	aliens[cur_alien].al_x -= vtypes[aliens[cur_alien].al_type].vs_shotspd * sx;
	aliens[cur_alien].al_y -= vtypes[aliens[cur_alien].al_type].vs_shotspd * sy;
	enc_alien_face_player(ax, ay);
}

VOID enc_alien_wander()
{
	BYTE h;

	if (!enc_slot_alive(cur_alien))
		return;
	aliens[cur_alien].al_frame += rand(3) - 1;
	aliens[cur_alien].al_frame = aliens[cur_alien].al_frame & 7;
	h = aliens[cur_alien].al_frame;
	if (h >= 0 && h <= 2)
		aliens[cur_alien].al_x++;
	if (h >= 4 && h <= 6)
		aliens[cur_alien].al_x--;
	if (h >= 2 && h <= 4)
		aliens[cur_alien].al_y++;
	if (h == 6 || h == 7 || h == 0)
		aliens[cur_alien].al_y--;
}
