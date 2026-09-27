/*
 * o1_comm_load.c - set-up of the two sides of a conversation and the communications officer's skill.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7AF6..0x7E4A (852 bytes).
 *
 *   7AF6  comm_load_alien     load the alien's phrase record (comm_load_phrases), initial mood and attitude; 0 on failure
 *   7C8C  comm_init_player    the player's side: names, the crew's races, the player's phrase record (originator 0x10)
 *   7D5E  comm_fn_7d5e_o1     the alien's reply skill @D3B6 from the communications officer
 */
#include "w15_comm.h"

extern UBYTE gsdata[];
extern WORD capt_slot, crew_a41c;
extern BYTE *commmem;

extern BYTE shields_up, weapons_armed, cm_shield_warned, cm_weapon_warned;
extern BYTE comm_c367, comm_flag_9faf, comm_flag_d3fd, comm_flag_d3fe, cm_d3ff, cm_ann_a, cm_ann_b, flag;
extern WORD comm_time, cm_pct, comm_9fac, cm_d3b6, cm_bits, cm_d3a4, cm_seen_b, crew_races;
extern BYTE cm_d3d8[], cm_d3e7[], cm_d3c9[], cm_d3ba[];
extern struct commrec *comm_load_phrases();
extern WORD enc_get_race(), timer_fires(), cargo_hold_amount(), lib_isqrt_word();
extern BYTE *game_state_ptr();
extern VOID comm_set_ended(), comm_change_attitude(), comm_update_mood(), comm_select_alien_side(), cm_babble();
extern VOID Error(), strcpy();

WORD comm_load_alien()
{
	WORD x, seed, tmp;

	if (!(comm_alien = comm_load_phrases(comm_c366, &commmem))) {
		Error("can't load alien stuff");
		return 0;
	}
	alien_list = comm_alien->cr_first;
	alien_word = 14;
	comm_time = timer_fires(-1);
	comm_set_ended(0);
	comm_c364 = 0;
	comm_c362 = 0;
	cm_pct = comm_alien->cr_str;
	attitude = comm_alien->cr_attitude;
	tmp = gsdata[enc_get_race() + 0x11f1];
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
		cm_d3ff = comm_alien->cr_text ? 1 : 0;
		if (cm_d3ff) {
			seed = (WORD) comm_desc;
			cm_babble(seed, cm_d3c9, 2, 14);
			cm_babble(seed + 1, cm_d3ba, 2, 14);
		}
	} else
		comm_set_ended(-1);
	cm_ann_b = (x = mood == 8 || mood == 16) && comm_flag_d3fd;
	cm_ann_a = (x || mood == 4) && comm_c366 != 6 && comm_flag_d3fe;
	return -1;
}

WORD comm_init_player()
{
	WORD i;

	comm_9fac = 0;
	crew_races = 0;
	comm_d3a6 = 0;
	cm_bits = cm_seen_b = flag = 0;
	cm_d3a4 = 0;
	player_word = 0;
	comm_phase = 0;
	player_mood = 0;
	strcpy(cm_d3d8, game_state_ptr(capt_slot + 0x22));
	for (i = 0; i < 6; i++)
		crew_races |= 1 << gsdata[*(WORD *) &gsdata[i + i + 0x248] + 0x37];
	strcpy(cm_d3e7, game_state_ptr(0x10));
	if (!(player_rec = comm_load_phrases(0x10, &commmem))) {
		Error("initpcomm returning FALSE");
		return 0;
	}
	player_list = player_rec->cr_first;
	comm_flag_9faf = 0;
	return -1;
}

VOID comm_fn_7d5e_o1()
{
	WORD r, b;

	cm_d3b6 = gsdata[crew_a41c + 0x34];
	comm_9fac = gsdata[crew_a41c + 0x37];
	switch (comm_c366) {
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
	b = ((((1 << r) & crew_races) > 0) + (comm_9fac == r)) * 50;
	b += (comm_c366 == 6 && cargo_hold_amount(2, 4)) * 250;
	cm_d3b6 = min(250, lib_isqrt_word(b + cm_d3b6) * 167 / 10);
}
