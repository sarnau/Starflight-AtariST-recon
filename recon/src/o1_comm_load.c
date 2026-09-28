/*
 * o1_comm_load.c - set-up of the two sides of a conversation and the communications officer's skill.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7AF6..0x7E4A (852 bytes).
 *
 *   7AF6  comm_load_alien     load the alien's phrase record (comm_load_phrases), initial mood and attitude; 0 on failure
 *   7C8C  comm_init_player    the player's side: names, the crew's races, the player's phrase record (originator 0x10)
 *   7D5E  comm_calc_translate_skill     the alien's reply skill @D3B6 from the communications officer
 */
#include "comm.h"
#include "enc.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "cargo.h"

extern WORD comm_officer_slot;

extern WORD comm_officer_race, crew_races;
extern struct commrec *comm_load_phrases();
extern WORD lib_isqrt_word();

WORD comm_load_alien()
{
	WORD x, seed, tmp;

	if (!(comm_alien = comm_load_phrases(comm_race_id, &commmem))) {
		Error("can't load alien stuff");
		return 0;
	}
	alien_list = comm_alien->cr_first;
	alien_word = 14;
	comm_time = timer_fires(-1);
	comm_set_ended(0);
	comm_unanswered_calls = 0;
	comm_alien_lines = 0;
	comm_talk_pct = comm_alien->cr_str;
	attitude = comm_alien->cr_attitude;
	tmp = gsdata[enc_get_race() + GS_ATTITUDE];
	if (tmp & 0x80)
		tmp -= 0x100;
	comm_change_attitude(tmp);
	if (cm_shield_warned = shields_up)
		comm_change_attitude(5);
	if (cm_weapon_warned = weapons_armed)
		comm_change_attitude(10);
	comm_update_mood();
	comm_select_alien_side();
	if (comm_alien->cr_first || comm_alien->cr_text) {
		comm_alien_has_syllables = comm_alien->cr_text ? 1 : 0;
		if (comm_alien_has_syllables) {
			seed = (WORD) (LONG) comm_desc;
			cm_babble(seed, comm_alien_ship_name, 2, 14);
			cm_babble(seed + 1, comm_alien_name, 2, 14);
		}
	} else
		comm_set_ended(-1);
	comm_alien_weapons_armed = (x = mood == 8 || mood == 16) && comm_aliens_armed;
	comm_alien_shields_raised = (x || mood == 4) && comm_race_id != 6 && comm_aliens_shielded;
	return -1;
}

WORD comm_init_player()
{
	WORD i;

	comm_officer_race = 0;
	crew_races = 0;
	comm_player_spoke = 0;
	comm_subjects_closed = comm_postures_reacted = comm_player_fired = 0;
	comm_asked_topic = 0;
	player_word = 0;
	comm_phase = 0;
	player_mood = 0;
	strcpy(comm_captain_name, game_state_ptr(capt_slot[POST_CAPTAIN] + CREW_NAME));
	for (i = 0; i < 6; i++)
		crew_races |= 1 << gsdata[*(WORD *) &gsdata[i + i + GS_POSTS] + CREW_RACE];
	strcpy(comm_ship_name, game_state_ptr(GS_SHIPNAME));
	if (!(player_rec = comm_load_phrases(0x10, &commmem))) {
		Error("initpcomm returning FALSE");
		return 0;
	}
	player_list = player_rec->cr_first;
	comm_awaiting_statement = 0;
	return -1;
}

VOID comm_calc_translate_skill()
{
	WORD r, b;

	comm_translate_skill = gsdata[comm_officer_slot + CREW_COMMUNICATION];
	comm_officer_race = gsdata[comm_officer_slot + CREW_RACE];
	switch (comm_race_id) {
	case 8:
		r = 1;
		break;
	case 7:
		r = 2;
		break;
	case 1:
		r = 3;
		break;
	default:
		r = -1;
	}
	b = ((((1 << r) & crew_races) > 0) + (comm_officer_race == r)) * 50;
	b += (comm_race_id == 6 && cargo_hold_amount(2, 4)) * 250;
	comm_translate_skill = min(250, lib_isqrt_word(b + comm_translate_skill) * 167 / 10);
}
