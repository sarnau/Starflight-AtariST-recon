/*
 * o1_enc_ai.c - the alien AI: choose an action for every live alien; target acquisition of the player.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x677C..0x6AFA (894 bytes).
 *
 *   677C  enc_alien_ai_step      decide for cur_alien: 0 fire missile, 1 laser, 2 approach, 3 retreat, else wander
 *   69E8  enc_alien_ai_all       run it for every live alien slot
 *   6A9A  combat_acquire_target  target_slot = nearest alien in the firing arc
 *   6AB0  combat_aim_error_fine      random signed aim error scaled by the navigator's skill
 */
#include "enc.h"
#include "comm.h"

extern BYTE comm_alien_weapons_armed, comm_player_fired;
extern UBYTE gsdata[];
extern WORD crew_nav;
extern WORD enc_get_race(), nearest();
extern BYTE comm_get_ended();
extern VOID combat_alien_fire_missile(), combat_alien_fire_laser(), enc_alien_approach(), enc_alien_retreat(), enc_alien_wander();

VOID enc_alien_ai_step()
{
	BYTE b1, b2, b3, b4, b5, b6, b7, b8;
	WORD action;

	action = -1;
	fire_flag = (comm_player_fired || fire_flag) && mood >= 8;
	b1 = comm_alien_weapons_armed && vtypes[aliens[cur_alien].al_type].vs_missile_class;
	b2 = comm_alien_weapons_armed && vtypes[aliens[cur_alien].al_type].vs_laser;
	b3 = 0;
	b4 = shot_count[0] < 10 && aliens[cur_alien].al_time <= timrd();
	b5 = aliens[cur_alien].al_time <= timrd();
	b8 = combat_dist_to_player(cur_alien) <= 30 && !b2;
	b6 = combat_dist_to_player(cur_alien) < 60;
	b7 = combat_dist_to_player(cur_alien) < 90;
	if (fire_flag || mood == 16 || (b3 && mood == 8)) {
		if (b2 && b5 && b6)
			action = 1;
		else if (b1 && b4 && b7)
			action = 0;
	}
	if (mood >= 8 && ((b1 && !b7) || (b2 && !b6)))
		action = 3;
	if (b8 || (mood == 1 && !comm_alien->cr_flag) || (comm_get_ended() && mood == 2) ||
	    (timer_fires(-1) > fire_time + 200 && enc_get_race() != 15))
		action = 2;
	switch (action) {
	case 0:
		combat_alien_fire_missile();
		break;
	case 1:
		combat_alien_fire_laser();
		break;
	case 2:
		enc_alien_approach();
		break;
	case 3:
		enc_alien_retreat();
		break;
	default:
		enc_alien_wander();
	}
}

VOID enc_alien_ai_all()
{
	for (cur_alien = 1; cur_alien <= nalien && !end_code; cur_alien++)
		if (enc_slot_alive(cur_alien)) {
			enc_alien_ai_step();
			if (aliens[cur_alien].al_shield < vtypes[aliens[cur_alien].al_type].vs_shield)
				vtypes[aliens[cur_alien].al_type].vs_shield += 5;
		}
	cur_alien = -1;
}

VOID combat_acquire_target()
{
	target_slot = nearest(-1);
}

WORD combat_aim_error_fine()
{
	return rand(250 - gsdata[crew_nav + 0x32]) / 50 * (rand(2) ? -1 : 1);
}
